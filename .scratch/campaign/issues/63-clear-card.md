# Give players a one-page Sanctuary and finale reference

Status: resolved

Blocked by: 61, 62

## Acceptance checks

Use the actual portal and victory footage. Show controller and keyboard shortcuts, healing, P1's exit and the result decision. Label the two different rehearsals and assist. Include a local recording, check the page and extracted clip, and preserve previous guides and both builds.

## Comments

- `.local/guide/venv/bin/python tools/clear_guide.py` generates the one-page reference with or without the 114.3s Solo Practice clip. The first screenshot is the paired heal from 62. The second is the actual fourth attempt from 61. Includes the keyboard and controller prompts and identifies the assist.
- Both previously missing PDFs passed `qpdf --check`. Inspected the 960px render with pdftoppm. PyMuPDF verified one page, text bounds, both images and a byte-identical attachment in the full version. The smaller version names the video and contains no attachments. ffmpeg decoded the standalone video end to end. The files, fonts, recording and underlying game captures stay private and ignored.
