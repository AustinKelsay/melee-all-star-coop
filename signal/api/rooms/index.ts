import type { VercelRequest, VercelResponse } from '@vercel/node';
import { createRoomRecord, generateCode, generateToken, isValidBuild, type RoomRecord } from '../../lib/store.js';

export default async function handler(req: VercelRequest, res: VercelResponse) {
  if (req.method !== 'POST') {
    return res.status(405).json({ error: 'Method not allowed' });
  }
  const body = (req.body && typeof req.body === 'object' ? req.body : {}) as Record<string, unknown>;
  if (!isValidBuild(body.build)) {
    return res.status(400).json({ error: 'Expected a valid 24-hex build stamp' });
  }
  const lan = Boolean(body.lan);

  try {
    for (let attempt = 0; attempt < 8; attempt++) {
      const code = generateCode();
      const record: RoomRecord = {
        code,
        build: body.build,
        lan,
        hostToken: generateToken(),
        guestToken: null,
        stage: 'waiting',
        offer: null,
        answer: null,
        createdAt: Date.now(),
      };
      if (await createRoomRecord(record, 300)) {
        return res.status(201).json({
          code,
          displayCode: `HEART-${code}`,
          hostToken: record.hostToken,
          expiresIn: 300,
        });
      }
    }
    return res.status(503).json({ error: 'Could not allocate room code, retry shortly' });
  } catch (err) {
    return res.status(500).json({ error: err instanceof Error ? err.message : 'Signaling store error' });
  }
}
