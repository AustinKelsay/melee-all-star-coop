# Fill the screen when the launcher goes fullscreen

Status: resolved
Blocked by: 78

## Acceptance checks

Center and scale all content with an edge-to-edge background. Preserve click targets in windowed, fullscreen and 4:3 sizes. Confirm the live 2560×1440 menu.

## Comments

The desktop playtest showed a 960×580 menu at the upper left of a black fullscreen surface.

The menu now rasterizes at the current SDL surface size. Text and the icon share a centered uniform scale. Mouse events use the inverse transform in window coordinates.

- A private Xvfb test first reproduced black edges at 2560×1440. After the change it passed 960×580 → 2560×1440 → 1024×768 → 960×580 → 2560×1440 with painted corners and centered selection. Three clicks returned `classic first doubles`.
- `make -s -j2 test test-desktop-pads` passed including 87 Python tests, coordinate checks and a virtual controller launch.
- Reopened only the launcher. Verified the actual 2560×1440 Wayland menu fills the surface. Controller input remains a separate check. The launcher reported that the USB adapter was busy.
