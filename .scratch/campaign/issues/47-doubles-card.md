# Show the Doubles goals and trophy in one page

Status: resolved

Blocked by: 46

## Acceptance checks

Show all four confirmed goal names, their actual conditions, the seeded opening fights, Double Act, and an easy way to try the same draw. Include a real Sanctuary screenshot and attach the actual Split KOs sequence. Verify the attachment and document Practice combat and the host-only career. Preserve the older cards and keep all media private.

## Comments

- Started with the missing artifact. `make build/rehearse` and `.local/guide/venv/bin/python tools/teamwork_guide.py --doubles` built one page after the initial width check caught a long attachment label. The generator checks the four names, rule text and exact fight numbers against the real seeded preview. The screenshot and 33-second silent clip are from shared-screen Practice on 55af19ea861f97616e6989c7, with 300% opponent starts.
- Inspected the proof from `pdftoppm`, confirmed the headings and both setup directions with `pdftotext`, and ran `qpdf --check`. Extracted the only attachment with `pdfdetach`, compared it byte for byte and decoded it with ffmpeg. The older Teamwork generator also passed in a temporary output folder. Original Teamwork and Classic PDF checksums stayed identical. All media, private fonts and PDFs stay ignored and local.
