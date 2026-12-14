import crypto from 'node:crypto';
import { del as blobDel, get as blobGet, put as blobPut } from '@vercel/blob';

export interface RoomRecord {
  code: string;
  build: string;
  lan: boolean;
  hostToken: string;
  guestToken: string | null;
  stage: 'waiting' | 'joined' | 'offered' | 'answered';
  offer: string | null;
  answer: string | null;
  createdAt: number;
  expiresAt?: number;
}

const ALPHABET = 'ABCDEFGHJKLMNPQRSTUVWXYZ23456789';
const PREFIX = 'lh:room:';
const BLOB_PREFIX = 'lh-rooms/';
const MAX_SDP_BYTES = 16384;

function redisConfig(): { url: string; token: string } | null {
  const url = process.env.UPSTASH_REDIS_REST_URL || process.env.KV_REST_API_URL || '';
  const token = process.env.UPSTASH_REDIS_REST_TOKEN || process.env.KV_REST_API_TOKEN || '';
  if (!url || !token) return null;
  return { url: url.replace(/\/+$/, ''), token };
}

function useBlob(): boolean {
  return Boolean(process.env.BLOB_STORE_ID || process.env.BLOB_READ_WRITE_TOKEN);
}

async function redisCommand(command: (string | number)[]): Promise<unknown> {
  const cfg = redisConfig();
  if (!cfg) {
    throw new Error('No signaling storage configured (expected Vercel Blob or Upstash Redis).');
  }
  const res = await fetch(cfg.url, {
    method: 'POST',
    headers: {
      Authorization: `Bearer ${cfg.token}`,
      'Content-Type': 'application/json',
    },
    body: JSON.stringify(command),
  });
  if (!res.ok) {
    throw new Error(`Redis error (${res.status})`);
  }
  const data = (await res.json()) as { result?: unknown; error?: string };
  if (data.error) {
    throw new Error(data.error);
  }
  return data.result;
}

function blobPath(code: string): string {
  return `${BLOB_PREFIX}${code}.json`;
}

export function normalizeCode(raw: string): string | null {
  const cleaned = raw.trim().toUpperCase().replace(/^HEART-/, '').replace(/[^A-Z0-9]/g, '');
  if (cleaned.length !== 4) return null;
  for (const ch of cleaned) {
    if (!ALPHABET.includes(ch)) return null;
  }
  return cleaned;
}

export function generateCode(): string {
  const bytes = crypto.randomBytes(4);
  let out = '';
  for (let i = 0; i < 4; i++) {
    out += ALPHABET[bytes[i] % ALPHABET.length];
  }
  return out;
}

export function generateToken(): string {
  return crypto.randomBytes(16).toString('hex');
}

export function isValidBuild(build: unknown): build is string {
  return typeof build === 'string' && /^[0-9a-f]{24}$/.test(build);
}

export function isValidSdp(sdp: unknown): sdp is string {
  if (typeof sdp !== 'string' || sdp.length === 0 || sdp.length > MAX_SDP_BYTES) {
    return false;
  }
  if (!sdp.startsWith('v=0\r\n')) return false;
  const media = sdp
    .split(/\r?\n/)
    .filter((line) => line.startsWith('m='))
    .map((line) => line.split(' ')[0]);
  return media.length === 1 && media[0] === 'm=application';
}

export function safeEqual(a: string | null | undefined, b: string | null | undefined): boolean {
  if (!a || !b || a.length !== b.length) return false;
  return crypto.timingSafeEqual(new TextEncoder().encode(a), new TextEncoder().encode(b));
}

export async function getRoom(code: string): Promise<RoomRecord | null> {
  if (redisConfig()) {
    const raw = await redisCommand(['GET', PREFIX + code]);
    if (typeof raw !== 'string') return null;
    try {
      return JSON.parse(raw) as RoomRecord;
    } catch {
      return null;
    }
  }
  if (useBlob()) {
    const res = await blobGet(blobPath(code), { access: 'private', useCache: false });
    if (!res || res.statusCode !== 200 || !res.stream) return null;
    const text = await new Response(res.stream).text();
    try {
      const parsed = JSON.parse(text) as RoomRecord;
      if (parsed.expiresAt && parsed.expiresAt <= Date.now()) {
        await blobDel(blobPath(code)).catch(() => {});
        return null;
      }
      return parsed;
    } catch {
      return null;
    }
  }
  throw new Error('Missing signaling store (configure Vercel Blob or Upstash Redis).');
}

export async function createRoomRecord(record: RoomRecord, ttlSeconds = 300): Promise<boolean> {
  const stamped: RoomRecord = { ...record, expiresAt: Date.now() + ttlSeconds * 1000 };
  if (redisConfig()) {
    const res = await redisCommand(['SET', PREFIX + record.code, JSON.stringify(stamped), 'EX', ttlSeconds, 'NX']);
    return res === 'OK';
  }
  if (useBlob()) {
    const existing = await getRoom(record.code);
    if (existing) return false;
    await blobPut(blobPath(record.code), JSON.stringify(stamped), {
      access: 'private',
      addRandomSuffix: false,
      allowOverwrite: true,
      contentType: 'application/json',
    });
    return true;
  }
  throw new Error('Missing signaling store (configure Vercel Blob or Upstash Redis).');
}

export async function saveRoomRecord(record: RoomRecord, ttlSeconds = 180): Promise<void> {
  const stamped: RoomRecord = { ...record, expiresAt: Date.now() + ttlSeconds * 1000 };
  if (redisConfig()) {
    await redisCommand(['SET', PREFIX + record.code, JSON.stringify(stamped), 'EX', ttlSeconds]);
    return;
  }
  if (useBlob()) {
    await blobPut(blobPath(record.code), JSON.stringify(stamped), {
      access: 'private',
      addRandomSuffix: false,
      allowOverwrite: true,
      contentType: 'application/json',
    });
    return;
  }
  throw new Error('Missing signaling store (configure Vercel Blob or Upstash Redis).');
}

export async function deleteRoomRecord(code: string): Promise<void> {
  if (redisConfig()) {
    await redisCommand(['DEL', PREFIX + code]);
    return;
  }
  if (useBlob()) {
    await blobDel(blobPath(code)).catch(() => {});
    return;
  }
}
