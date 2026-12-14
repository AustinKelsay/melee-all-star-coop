import crypto from 'node:crypto';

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
}

const ALPHABET = 'ABCDEFGHJKLMNPQRSTUVWXYZ23456789';
const PREFIX = 'lh:room:';
const MAX_SDP_BYTES = 16384;

function redisConfig(): { url: string; token: string } {
  const url = process.env.UPSTASH_REDIS_REST_URL || process.env.KV_REST_API_URL || '';
  const token = process.env.UPSTASH_REDIS_REST_TOKEN || process.env.KV_REST_API_TOKEN || '';
  if (!url || !token) {
    throw new Error('Missing UPSTASH_REDIS_REST_URL / UPSTASH_REDIS_REST_TOKEN (or Vercel KV equivalents).');
  }
  return { url: url.replace(/\/+$/, ''), token };
}

async function redisCommand(command: (string | number)[]): Promise<unknown> {
  const { url, token } = redisConfig();
  const res = await fetch(url, {
    method: 'POST',
    headers: {
      Authorization: `Bearer ${token}`,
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
  return crypto.timingSafeEqual(Buffer.from(a), Buffer.from(b));
}

export async function getRoom(code: string): Promise<RoomRecord | null> {
  const raw = await redisCommand(['GET', PREFIX + code]);
  if (typeof raw !== 'string') return null;
  try {
    return JSON.parse(raw) as RoomRecord;
  } catch {
    return null;
  }
}

export async function createRoomRecord(record: RoomRecord, ttlSeconds = 300): Promise<boolean> {
  const res = await redisCommand(['SET', PREFIX + record.code, JSON.stringify(record), 'EX', ttlSeconds, 'NX']);
  return res === 'OK';
}

export async function saveRoomRecord(record: RoomRecord, ttlSeconds = 180): Promise<void> {
  await redisCommand(['SET', PREFIX + record.code, JSON.stringify(record), 'EX', ttlSeconds]);
}

export async function deleteRoomRecord(code: string): Promise<void> {
  await redisCommand(['DEL', PREFIX + code]);
}
