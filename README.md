# wxl-no-transparent-characters

**Zoom in on your character without the close-camera fade.**

A WarcraftXL extension for ABI 1.1. It listens for `OnM2BatchDraw` and re-issues src-alpha character-style batches as opaque draws so close camera range does not fade the model out.

See [store/description.md](store/description.md) for the store write-up.

## Requirements

- WarcraftXL core on ABI **1.1** (client build 12340)
- The M2 draw path that publishes `OnM2BatchDraw` (hub module `wxl-modern-m2`)

## Building

This extension builds against [wxl-core](https://github.com/WarcraftXL/wxl-core) branch `v1.1`, which auto-discovers any folder dropped into its `extensions/` directory. No project file of its own is needed here. See [`.github/workflows/release.yml`](.github/workflows/release.yml) for the exact steps; every push to `main` builds `wxl-no-transparent-characters.dll` and publishes it as a release.

Locally (with a `v1.1` core checkout):

```powershell
# from a wxl-core v1.1 tree
Copy-Item -Recurse path\to\wxl-no-transparent-characters extensions\wxl-no-transparent-characters
cmake -S . -B build -A Win32
cmake --build build --config Release --target wxl-no-transparent-characters
```

## Project layout

```
src/
├── Module.cpp                      WXL_Query / WXL_Load
├── NoTransparentCharacters.hpp     install entry
└── NoTransparentCharacters.cpp     OnM2BatchDraw subscriber
store/                              hub listing assets
wxl.json                            store manifest
```