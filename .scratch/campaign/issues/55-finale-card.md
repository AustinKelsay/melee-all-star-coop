# Give players a one-page guide to finales and sky rewards

Status: resolved

Blocked by: 54

## Acceptance checks

Use the verified guest room and Trophy Room captures. Show Elite, Encore and Boss Duo stocks, both sky unlocks, Solo and native play. Label the simulated career and assisted footage clearly. Ensure the recording is usable outside the PDF, check its embedded copy and inspect a rendered proof. Keep the guide and captures private.

## Comments

- Started with no finale card. `.local/guide/venv/bin/python tools/finale_guide.py` now checks all three seeded endings before building `dist/Classic-Finales.pdf`. Uses the actual Windows guest's last room from ticket 54 and a disposable Solo profile from ticket 53. The 47-second silent clip is the separate assisted Hard Run from ticket 51, including two lost attempts.
- Rendered and inspected the page with pdftoppm, verified page count, both images, launch and control text, and extracted the attachment with PyMuPDF. The video matched the standalone file byte for byte. `qpdf --check` passed. Card, test profiles and recordings stay ignored.
