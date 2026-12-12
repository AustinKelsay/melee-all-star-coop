# Make the Teamwork playtest easy to follow

Status: resolved

Blocked by: 42

## Acceptance checks

One legible page with the four Teamwork goals, shared reward, which damage counts, optional Clean Sweep, a real in-game view and working host and guest steps. Match the existing Classic field card. Use the local media only. Check PDF layout, the opener against the campaign and the attachment against the captured MP4. Keep the original guide intact.

## Comments

- The card check initially failed on the missing PDF. The new generator checks the four rules against the actual campaign preview. `make -n native-classic SEED=33811 GOALS=teamwork` confirmed the Normal route and walking room. The screenshot is the Windows guest on 554da1676ba789cd195eb972. The earlier silent Practice footage includes assisted 300% CPU openings.
- Ran `make build/rehearse` and `.local/guide/venv/bin/python tools/teamwork_guide.py`. Fixed the initial title overflow, then inspected the final one-page render with `pdftoppm`. Checked all goal headings and both setup instructions with `pdftotext`. `qpdf --check` passed. Extracted the only attachment with `pdfdetach`, compared it byte for byte with Teamwork-Highlights.mp4 and decoded it end to end with ffmpeg.
- The original guide remains intact. Both the new PDF and all game media are ignored, on this machine only. Regeneration needs the private local fonts, capture, clip, PyMuPDF and ReportLab. The standalone MP4 works for viewers without attachment support.
