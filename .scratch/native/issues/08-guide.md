# Walk two friends through the private playtest

Status: resolved

Blocked by: 07

## Acceptance checks

- Each player can follow their own launch steps, connect, try practice, play live and recover from a failed session using one offline PDF.
- Show the current game and include playable captures from an isolated rehearsal. Exclude personal details, connection codes, disc data and private logs.
- Check page layout, embedded media and standalone playback. Keep the tested game builds unchanged.

## Comments

- Captured the host window on a private virtual display using the current build and an instrumented copy of the existing window test. Both `bash .local/guide/record.sh native` and `bash .local/guide/record.sh native-live` passed. The practice recording shows the 5% / 8% split vote, agreed P1 heal, confirmed 0% / 8% start, defeat and retry. The live recording uses separate scripted movement on each client.
- These are silent recordings of two local Linux clients with software rendering and simulated delay. Loading pauses are shortened. Separate computers, native Windows hardware, real adapters and Internet play remain for 04.
- Rendered and inspected all nine pages. From `.local/guide`, `bash verify.sh` built both PDFs, checked all 77 navigation links per edition, validated the page bounds and bookmarks and passed qpdf checks. Extracted all three MP4 files with pdfdetach, compared them byte for byte and decoded each through its last frame with FFmpeg. Confirmed the companion archive contains the lightweight PDF and three videos only. The Windows playtest ZIP hash still matches ticket 07.
- The private guide, clips and captures stay local in ignored dist and .local directories. The guide covers the prepared Linux host and portable Windows guest. Desktop readers vary in attachment support.
