# Last Heart Signaling Service (Vercel + Upstash Redis)

Tiny stateless rendezvous API for **The Last Heart** room codes (`HEART-XXXX`).

- **Zero gameplay traffic:** only exchanges the 2-second WebRTC offer/answer handshake.
- **Ephemeral:** rooms auto-expire in 5 minutes (and are deleted immediately once peers connect).
- **Zero SDP logging:** only validates `m=application` data-only WebRTC descriptions.

## Deploy to Vercel (2 minutes)

1. Import or deploy the `signal/` folder on Vercel:
   ```bash
   cd signal
   vercel --prod
   ```
2. In your Vercel project dashboard, go to **Storage → Create Database → Upstash Redis** (or connect an existing Upstash Redis store). Vercel automatically sets `UPSTASH_REDIS_REST_URL` and `UPSTASH_REDIS_REST_TOKEN` (or `KV_REST_API_URL` / `KV_REST_API_TOKEN`).
3. Redeploy once so the environment variables take effect, then verify:
   ```bash
   curl https://<your-project>.vercel.app/api/health
   ```
4. Paste `https://<your-project>.vercel.app` into **Signaling Server** inside The Last Heart launcher (or set `LAST_HEART_SIGNAL_URL`).
