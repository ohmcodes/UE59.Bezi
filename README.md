# Paradox Workshop

> Reality has rules. You have parts.

A puzzle game for **Bezi Jam 15**, built in **Unreal Engine 5.9** and playable in the browser (WebAssembly + WebGPU).

A courier bot walks on its own: it falls, walks forward and turns at walls. You can't steer it. You **build the machine it walks through** from reality-breaking parts, then press **RUN** and watch it do the impossible.

PLAYABLE DEMO: https://ohmcodes.itch.io/paradox-workshop

| Part | Breaks the rule of... |
|---|---|
| **Gravity Arrow** | gravity: down is wherever the arrow points (walls, ceilings, mid-air) |
| **Phase Gate** | solidity: the next wall the courier bumps, it walks through |
| **Portal** | distance: step into one, step out of its twin |
| **Shrink Pad** | size: tiny couriers fit through vents |
| **Echo Splitter** | identity: one courier becomes two |

Hazards: spikes, doors with hold plates, vents, and crumbling floors that carry the courier only once.

**Past Self** (levels 16-17): every run is replayed beside your next one as a ghost. Fail on purpose so your past self can hold a door open for you.

### Jam themes
- **UNREAL**: every part breaks a law of physics.
- **BLUEPRINT**: the player builds the impossible. Placing parts on a blueprint-paper grid *is* the game.

## Prototype Lab
The title screen also has a **PROTOTYPE LAB**: 10 small standalone games, each breaking a different rule of reality, from rain that falls up to shadows you can walk on. Each one is a sample of what a jam entry for these themes could be. See [docs/PROTOTYPES.md](docs/PROTOTYPES.md).

## Play
- Web (Chrome or Edge, desktop): the itch.io page.
- Windows: download the Win64 zip and run `Bezi.exe`.

**Controls:**
- Left-click: place or pick up a part.
- Right-click: remove a part, or rotate an arrow.
- `1`-`5`: select a part. `R`: rotate. `Space`: run/stop. `F`: speed. `Backspace`: clear. `M` / `Esc`: levels.

## Build from source
Requires UE 5.9 at `D:\UE5 Engines\UE_5.9` (edit `Tools\Env.ps1` for another path) and emscripten 6.0.10 for the web build.

```powershell
powershell -File Tools\BuildEditor.ps1                              # compile
powershell -File Tools\RunPython.ps1 Tools\Python\make_assets.py    # (re)create materials, art set, map
powershell -File Tools\RunTests.ps1                                 # sim + level + prototype solvability tests
powershell -File Tools\Shots.ps1 -Proto                             # play all 10 prototype solutions, screenshots to Saved\Shots
powershell -File Tools\PackageWeb.ps1                               # Build\Web\Wasm
powershell -File Tools\PackageWin.ps1                               # Build\Win64
powershell -File Tools\MakeItchMedia.ps1                            # itch cover + screenshots -> docs\media\itch
powershell -File Tools\ZipForItch.ps1                               # Build\Itch\*.zip
```

See [docs/DEV_GUIDE.md](docs/DEV_GUIDE.md) for how the code fits together. See [FEATURES.md](FEATURES.md), [CHANGELOG.md](CHANGELOG.md) and [CREDITS.md](CREDITS.md) for the rest.
