# Last Heart Signaling Service (Vercel + Private Vercel Blob / Upstash Redis)

Tiny stateless rendezvous API for **The Last Heart** room codes (`HEART-XXXX`).

- **Live production URL:** `https://last-heart-signal.vercel.app` (baked in as the launcher default)
- **Zero gameplay traffic:** only exchanges the 2-second WebRTC offer/answer handshake.
- **Ephemeral:** rooms auto-expire in 5 minutes and are deleted immediately once peers connect.
- **Zero SDP logging:** only validates `m=application` data-only WebRTC descriptions.
- **Storage:** uses first-party private **Vercel Blob** (`BLOB_STORE_ID` / OIDC, included on Pro) or **Upstash Redis** (`UPSTASH_REDIS_REST_URL` / `UPSTASH_REDIS_REST_TOKEN`) automatically.

## Deploy / Redeploy to Vercel

```bash
cd signal
npx vercel --prod --yes
curl https://last-heart-signal.vercel.app/api/health
```
