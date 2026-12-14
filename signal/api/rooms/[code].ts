import type { VercelRequest, VercelResponse } from '@vercel/node';
import {
  deleteRoomRecord,
  generateToken,
  getRoom,
  isValidBuild,
  isValidSdp,
  normalizeCode,
  safeEqual,
  saveRoomRecord,
} from '../../lib/store.js';

function readToken(req: VercelRequest): string {
  const value = req.headers['x-room-token'];
  return Array.isArray(value) ? value[0] || '' : value || '';
}

export default async function handler(req: VercelRequest, res: VercelResponse) {
  const rawCode = Array.isArray(req.query.code) ? req.query.code[0] : req.query.code || '';
  const code = normalizeCode(rawCode);
  if (!code) {
    return res.status(400).json({ error: 'Invalid room code' });
  }

  try {
    const room = await getRoom(code);
    if (!room) {
      return res.status(404).json({ error: 'Room not found or expired' });
    }

    if (req.method === 'GET') {
      const token = readToken(req);
      const isHost = safeEqual(token, room.hostToken);
      const isGuest = safeEqual(token, room.guestToken);
      if (!isHost && !isGuest) {
        return res.status(403).json({ error: 'Unauthorized room token' });
      }
      return res.status(200).json({
        code: room.code,
        displayCode: `HEART-${room.code}`,
        stage: room.stage,
        build: room.build,
        lan: room.lan,
        guestJoined: Boolean(room.guestToken),
        offer: isGuest ? room.offer : Boolean(room.offer),
        answer: isHost ? room.answer : Boolean(room.answer),
      });
    }

    if (req.method === 'POST') {
      const body = (req.body && typeof req.body === 'object' ? req.body : {}) as Record<string, unknown>;
      const action = typeof body.action === 'string' ? body.action : '';

      if (action === 'join') {
        if (!isValidBuild(body.build)) {
          return res.status(400).json({ error: 'Expected a valid 24-hex build stamp' });
        }
        if (room.build !== body.build) {
          return res.status(409).json({ error: 'Campaign builds differ. Update both players to the same version.' });
        }
        if (room.guestToken) {
          return res.status(409).json({ error: 'This room already has two players.' });
        }
        room.guestToken = generateToken();
        room.stage = 'joined';
        await saveRoomRecord(room, 180);
        return res.status(200).json({
          code: room.code,
          displayCode: `HEART-${room.code}`,
          guestToken: room.guestToken,
          build: room.build,
          lan: room.lan,
        });
      }

      if (action === 'offer' || action === 'answer') {
        const token = readToken(req);
        if (!isValidSdp(body.sdp)) {
          return res.status(400).json({ error: 'Expected a data-only WebRTC session description' });
        }
        if (action === 'offer') {
          if (!safeEqual(token, room.hostToken)) {
            return res.status(403).json({ error: 'Only the host can publish an offer' });
          }
          if (!room.guestToken) {
            return res.status(409).json({ error: 'Wait for guest to join before publishing an offer' });
          }
          room.offer = body.sdp;
          room.stage = 'offered';
          await saveRoomRecord(room, 120);
          return res.status(200).json({ ok: true, stage: room.stage });
        }
        if (!safeEqual(token, room.guestToken)) {
          return res.status(403).json({ error: 'Only the guest can publish an answer' });
        }
        if (!room.offer) {
          return res.status(409).json({ error: 'Wait for host offer before publishing an answer' });
        }
        room.answer = body.sdp;
        room.stage = 'answered';
        await saveRoomRecord(room, 120);
        return res.status(200).json({ ok: true, stage: room.stage });
      }

      return res.status(400).json({ error: 'Unknown action (expected join, offer, or answer)' });
    }

    if (req.method === 'DELETE') {
      const token = readToken(req);
      if (!safeEqual(token, room.hostToken) && !safeEqual(token, room.guestToken)) {
        return res.status(403).json({ error: 'Unauthorized room token' });
      }
      await deleteRoomRecord(code);
      return res.status(200).json({ ok: true });
    }

    return res.status(405).json({ error: 'Method not allowed' });
  } catch (err) {
    return res.status(500).json({ error: err instanceof Error ? err.message : 'Signaling store error' });
  }
}
