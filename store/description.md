# No Transparent Characters

**Important: This Requires wxl-modern-m2**

Allows you to zoom in on your character without the close-camera transparency fade.

On ABI 1.1 this extension listens for `OnM2BatchDraw` (raised by the M2 draw path after each native batch). In a loaded world, when a live-unit batch is still armed with normal src-alpha blending (the close-camera fade), it re-issues the same draw opaque so the silhouette stays solid. Login and character-select (no map loaded) and map doodads are left alone so those scenes keep real transparency.
