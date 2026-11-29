# Changelog

## [0.3.0] - 2026-11-29
### Added
- Prototype Lab (title screen > PROTOTYPE LAB): 10 standalone sample games for the jam themes. Each breaks one rule of reality, and the player builds the impossible thing. See `docs/PROTOTYPES.md`.
- `AProtoBoard`: renders any prototype's shape list through a pool of mesh components.
- `Bezi.Proto.Solvable` automation test.
- `Tools\Shots.ps1 -Proto` plays every prototype solution and takes screenshots (`docs/media/proto/`).

## [0.2.0] - 2026-11-28
### Added
- `-BeziShots` visual smoke test and `-BeziInputTest` end-to-end input test (`Tools/Shots.ps1`, `Tools/InputTest.ps1`).
- `M` key opens the level menu (Esc is taken by fullscreen on the web).
- "Portals work in pairs" hint after placing a single portal.
- itch.io screenshots in `docs/media/`.

### Fixed
- Instanced tiles rendered with the default material (missing ISM usage flag).
- The camera mirrored the X axis (arrows pointed the wrong way).
- The HUD collapsed to the centre (SScaleBox replaced by SDPIScaler).
- Clicks on HUD panels placed parts on the board underneath.
- Runs kept going behind menus.
- The courier popped off its floor after portals and when it died.
- Picked-up arrows lost their direction. The fail sound played twice.

## [0.1.0] - 2026-11-28
### Added
- Project scaffold: UE 5.9 C++ project (TP_Blank), web-first settings (mobile forward tier, no Lumen/Nanite/VSM/RT), git + LFS.
- Deterministic board simulation (`FBoardSim`): gravity, walking, turning, phasing, portals, shrinking, echo clones, hold plates and doors, spikes, loop detection.
- 12 handcrafted levels as ASCII, each with a reference solution checked by an automation test.
- Board actor: blueprint-paper look, part visuals, interpolated courier animation, hit effects.
- Slate HUD built in code: title, level select, how-to, credits, tray, run controls, result banner.
- Progress save (completed levels, fewest parts per level).
- Synthesized SFX and music, imported by script.
- Build, test, package, serve and zip scripts in `Tools/`.
