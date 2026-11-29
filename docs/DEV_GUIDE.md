# Developer guide

This guide explains how Paradox Workshop is put together and why. Read it before changing the code.

## The one big idea: the sim is separate from the visuals

```
LevelLibrary (ASCII levels) ──► FBoardSim (pure C++, deterministic) ──► ALevelBoard (actors, interpolation, FX)
                                        ▲                                       │
                                        └──── tests (Bezi.Levels.Solvable) ◄────┘ events (Fall, Teleported, ...)
```

- **`FBoardSim`** (`BoardSim.h/.cpp`) is plain C++ with no actors, no world and no time. `Step()` moves every courier exactly one cell.
  - Because it is deterministic, an automation test can play each level's reference solution headless and prove the level is solvable.
  - The same property detects endless loops: a repeated state means the courier will never get anywhere, so the run fails at once.
- **`ALevelBoard`** (`LevelBoard.h/.cpp`) only *shows* the sim.
  - Each step it records `From`/`To` poses per courier and lerps between them over `StepSeconds`.
  - It turns `FSimEventRecord`s into effects and sounds.
  - It never decides gameplay. If you change a rule, change `FBoardSim` and add a test.

## Rules of a step (per courier)
1. If the cell in the gravity direction is open, fall into it.
2. Else, if the cell ahead is open, walk into it.
3. Else, if charged (Phase Gate) and the blocker is a `#` wall with open space behind it, pass through.
4. Else, turn around.

Entering a cell applies its tile first (spikes, exit, plate), then its part.
- **Arrow:** gravity = arrow. If the walk direction is now parallel to gravity, the courier walks *away from its old floor*.
- **Portal:** jump to the twin. Arriving doesn't trigger the twin, which prevents ping-pong.
- **Echo:** queues a clone walking the other way. Clones join after the step. Each splitter works once per run.

## Levels
Levels are ASCII in `LevelLibrary.cpp`. The legend is at the top of that file.
- Each level has `Rows` and a `Solution` overlay: the same grid with the designer's parts drawn in.
- The designer's part count is the "par" for the elegance rating.
- To add a level, copy a `Make(...)` block, draw it, then run `Tools\RunTests.ps1`. The test fails if:
  - the solution doesn't win,
  - it uses parts the tray doesn't have, or
  - the level can be won with no parts.

## Why C++ and Slate instead of Blueprints and UMG assets
The game was built unattended in a 4-day jam. Code can be written, diffed and compiled without opening the editor; binary Blueprint/WBP assets can't.
- The HUD is Slate (`WorkshopHUD.cpp`). Each screen is a function that returns a widget tree. `Rebuild()` swaps it when the screen or mode changes. Live values (tray counts, speed, status) bind to lambdas, so they update without a rebuild.
- Art is engine primitives plus three materials made by `Tools/Python/make_assets.py`. Each material takes a `Color` and a `Glow` parameter, driven per component by dynamic material instances.

## The web build (and why the cook needs DA_Art)
- UE 5.9 Wasm runs the mobile renderer on WebGPU. Lumen, Nanite, VSM and ray tracing are off project-wide, so both builds look the same.
- The cooker only packages assets something references. The game loads everything from code, so `/Game/Art/DA_Art` (`UBeziArtSet`) hard-references every mesh, material, font and sound. `/Game/Art` is in *Directories to always cook*.
  - **When you add an asset that code loads, add it to `UBeziArtSet` and `make_assets.py`.**
- Don't enable the MCP `AllToolsets` plugin. It breaks the Wasm cook.
- Browsers block audio until a click. `StartMode=Click` puts a click-to-start cover on the page.

## The Prototype Lab
The 10 prototypes reuse the main game's big idea, but push it further:
- Each prototype is a pure C++ class (`FProtoGame`) with no actors at all. It owns its grid, its placements and its simulation.
- It describes what to draw as a plain list of shapes (cube, sphere, cylinder or cone; solid, glow or ghost; position; colour).
- `AProtoBoard` turns that list into mesh components from a pool every frame.

That split keeps each prototype at 100-200 lines and makes every one of them testable without a world. `Bezi.Proto.Solvable` proves two things for each level:
- building nothing fails;
- the stored solution wins.

Anti-Mass is continuous physics, so its "stored solution" is a brute-force search over node placements. The search runs in milliseconds.

Details and how to add a prototype: `docs/PROTOTYPES.md`.

## Where to change what
| Want to... | Edit |
|---|---|
| Add or adjust a rule | `FBoardSim::Step` / `EnterCell` + `Tests/BoardSimTests.cpp` |
| Add a part | `EPart`, `PartInfo::*`, `FBoardSim::EnterCell`, `ALevelBoard::MakePartVisual`, tray parse in `LevelLibrary.cpp` |
| Add a tile | `ETile`, `ParseLevel`, `IsSolidFor`, `ALevelBoard::BuildStaticVisuals` |
| Change look | `BoardStyle` colors in `LevelBoard.cpp`, `HudStyle` in `WorkshopHUD.cpp` |
| Change sounds | `Tools/Python/synth_sounds.py`, then `import_sounds.py` |
