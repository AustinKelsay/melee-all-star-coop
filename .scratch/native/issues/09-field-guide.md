# Simplify the playtest guide in the style of the WAW guide

Status: resolved

Blocked by: 08

## Acceptance checks

- Match the WAW guide’s wide format, clear hierarchy and artwork while keeping this campaign’s identity.
- Shorten the copy and retain setup, gameplay, recovery and all three clips.
- Render and check both editions, page links and media before replacing the private guide.

## Comments

- Used the WaW Zombies Mods v0.15.0 guide and illustrated edition as references. The new eight-page 960 × 540 pt layout uses the guide’s stencil cover type, Barlow headings, brass rules and charcoal background. The cover is new concept art. Screenshots and silent rehearsal clips come from the previous playtest guide.
- The PDF text count from `pdftotext` and `wc -w` fell from 1,275 to 694 including labels. Setup is on page 3, live controls on page 6, recovery on page 7 and clips on page 8.
- Ran `bash check-field.sh` from the private local guide directory. Both editions passed qpdf, page bounds, expected commands, eight bookmarks and 20 link checks. Checked all rendered pages. Extracted the three MP4s, matched them byte for byte and decoded them with FFmpeg. The companion ZIP passed integrity and content checks.
- Archived the previous edition in ignored `.local/guide/previous`. Verified the new copies in dist. No changes to the game builds. PDF attachment support varies by viewer.
