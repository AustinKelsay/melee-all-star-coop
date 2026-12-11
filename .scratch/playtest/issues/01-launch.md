# Launch and confirm both seats

Status: resolved

Blocked by: first-run/05

## Acceptance checks

Start from an app entry. Identify both input sources, show live input and ready state, preserve keyboard fallback and avoid handing off a disconnected pad.

## Comments

2026-12-11 — `make test-pads` passed with two virtual controllers. `make shortcut` installed and validated the desktop entry. Running its Exec target under Xvfb opened the lobby. P1 readied independently and closing the window stopped both clients. Physical controllers and app menu discovery need a human check.
