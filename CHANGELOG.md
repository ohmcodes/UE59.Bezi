# Changelog

## [0.6.0] - 2026-11-30
### Added
- Drag parts from the tray onto the board. Clicking a tray part and then a cell still works, so players can do either.
- Tray parts show an icon matching how each part looks on the board (`Tools/MakeIcons.ps1` -> `RawAssets/Icons`).
- The Work Orders screen shows a picture of every level (`Tools/MakeThumbs.ps1` renders them with the `-BeziThumbs` mode) in a 6-column grid.
- `Tools/Python/import_ui_textures.py` imports both sets into `/Game/Art/UI` and lists them in DA_Art.

### Fixed
- Input self test: the CLEAR click and the board click now happen on separate frames (the test was flaky).

## [0.5.0] - 2026-11-30
### Added
- **Past Self**: in levels 16-17 each run is recorded and replayed beside the next one as a translucent ghost. A ghost standing on a hold plate keeps the doors open, and doors close again when it steps off. CLEAR forgets the recording.
- Level 16 *Yesterday's Help* and level 17 *Scaffolding* (17 levels in total). The solvability test records the past run and checks that the final machine only wins with its past self.
- The courier is now the Bezi mascot model (`RawAssets/bezi_mascot.fbx`). It is smooth-shaded by `Tools/Blender/smooth_mascot.py`, faces the camera, and has eye slits and a glowing antenna.
- Drag and drop: press on a placed part and release on another cell to move it.
- Web: the browser context menu is blocked over the game, so right-click rotates and removes parts (`Build/Wasm/Template/shell/nocontext.js`).

### Changed
- The self tests and captures ignore the player's save and never write one.
- The itch GIFs, cover and trailer were re-recorded with the new courier and a Past Self clip.

## [0.4.0] - 2026-11-30
### Added
- Crumbling floor hazard (`~`): it holds a courier once and breaks at the end of the step the courier leaves it.
- 3 new levels built around it: 13 Burnt Bridges, 14 Return Ticket, 15 Bridge for One (15 levels in total).
- The Bezi mascot, recoloured orange, on the title screen, the web loading cover and as the favicon (`Branding/`).
- Web page branding: splash image, favicon, orange theme colour, key hint. The game now starts as soon as it has loaded (`StartMode=Auto`).
- `Tools/Capture.ps1`: fixed-15-fps frame capture of a level or prototype being built and solved.
- `Tools/MakeItchGifs.ps1`, `MakeItchTheme.ps1` and `MakeTrailer.ps1`: animated cover, 5 GIF screenshots, banner, background tile, embed background and a 28-second trailer, all in `docs/media/itch/`.

## [0.3.1] - 2026-11-30
### Added
- Level 2 shows a pulsing cell where the first part goes until the player places one.
- itch.io page images in `docs/media/itch/`: cover (630x500 and 1260x1000) and five 1280x720 screenshots, made by `Tools/MakeItchMedia.ps1`.

### Changed
- The title button reads "BONUS: PROTOTYPE LAB".
- `ZipForItch.ps1` skips `.zip` files inside the web stage, so an old archive left there can't double the upload size.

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
