# Paradox Workshop: Bezi Jam 15 (UE 5.9 → Wasm/web)

## Jam facts (https://itch.io/jam/bezi-jam-15)
- **Deadline: Nov 30, 2026, 11:59pm PST** (Dec 1, 07:59 UTC). No late entries and no edits after submitting.
- The game must use **both themes**:
  - **UNREAL**: break a rule of reality.
  - **BLUEPRINT**: the *player builds* the impossible thing.
- Judging categories: Gameplay & Core Idea, Creativity & Theme, Polish & Presentation, Technical Execution, Scope & Completion.
- Web build is recommended. Credit every third-party asset in `CREDITS.md`. State the engine and tools on the submission.
- For the devlog, post in Bezi Discord #bezi-showcase (draft: `docs/DEVLOG.md`).
- **The user submits** (itch upload, Discord post). Claude never publishes; it only prepares `docs/SUBMIT_CHECKLIST.md`.

## The game
A 2.5D side-view puzzle. An auto-walking courier bot heads for the exit. In **BUILD** mode the player places reality-breaking parts from a limited tray. Then they press **RUN** and watch the bot do the impossible. **RESET** returns to BUILD with the parts still placed.
- Parts: Gravity Arrow, Phase Gate, Portal pair, Shrink/Grow pad, Echo (clone).
- Levels are ASCII strings in `Source/Bezi/Private/LevelLibrary.cpp`. The legend is at the top of that file.
- Everything is spawned from C++ at runtime. The single map `/Game/Maps/Workshop` is empty.

## Engine and paths
- Engine: `D:\UE5 Engines\UE_5.9` (installed 5.9 with the Wasm platform). `.uproject` EngineAssociation is `5.9`.
- Emscripten **6.0.10** is required. `WASM_EMSDK_ROOT=D:\REPO\ClonedREPO\emsdk`. Leave `EMSDK` unset.
- Wasm docs: `D:\UE5 Engines\UE_5.9\Engine\Platforms\Wasm\Docs\` (README, GettingStarted, Deploy, Troubleshooting). Wasm skill: `...\Wasm\Skills\web-deploy\SKILL.md`.

## Commands (PowerShell, from the project root)
| Task | Command |
|---|---|
| Compile C++ (editor) | `powershell -File Tools\BuildEditor.ps1` |
| Rebuild assets/map | `powershell -File Tools\RunPython.ps1 Tools\Python\make_assets.py` |
| Automation tests | `powershell -File Tools\RunTests.ps1` |
| Web package → `Build\Web\Wasm` | `powershell -File Tools\PackageWeb.ps1` (`-Config Development` while iterating) |
| Windows package → `Build\Win64` | `powershell -File Tools\PackageWin.ps1` |
| Serve web build locally | `powershell -File Tools\ServeWeb.ps1` (http://127.0.0.1:8900) |
| itch.io zip | `powershell -File Tools\ZipForItch.ps1` |
| Visual smoke test (screenshots → `Saved\Shots`) | `powershell -File Tools\Shots.ps1 [-Levels "2+12"] [-ResX 1280 -ResY 720] [-Out dir]` |
| Prototype Lab screenshot tour (all 10 solved) | `powershell -File Tools\Shots.ps1 -Proto` |
| End-to-end input test (PASS/FAIL) | `powershell -File Tools\InputTest.ps1` |

Gotchas found while building this:
- `Start-Sleep` returns instantly in Claude's sandbox. Wait for background tasks to report instead of polling in loops.
- Kill `Tools\ServeWeb.ps1` (serve.py) before repackaging the web build. It holds files in `Build\Web\Wasm`.
- The built-in browser pane doesn't tick the game while it's hidden (rAF paused). Use `InputTest.ps1` or `Shots.ps1` for unattended checks.
- Brotli quality 11 on the ~138 MB `.wasm` takes 30+ minutes. `BrotliQualityRelease=9` is set for iteration. Switch it to 11 for the final upload.

Close the editor before `BuildEditor.ps1` (no Live Coding in the headless flow).

## Rules for this project
- **C++ first (overrides the global "Blueprint first" rule for this jam).** Claude works unattended here and can't hand-author Blueprints or WBPs. All gameplay and UI is C++. UI uses UMG widgets built in code (`WidgetTree`) or Slate. Assets come only from `Tools/Python/*.py` scripts.
- **Web limits:** mobile renderer (ES3_1 on WebGPU), forward tier only (`bTargetMobileDeferredTier=False`). No Nanite, Lumen, VSM, ray tracing, Vorbis, HTTP or threads assumptions. Keep draw calls low: basic shapes plus 3 materials (`M_Solid`, `M_Glow`, `M_Ghost`) driven by dynamic material instances.
- **Every asset spawned from code must be hard-referenced by `/Game/Art/DA_Art`** (`UBeziArtSet`). Otherwise it won't be cooked for the web.
- **Do not enable `AllToolsets` / MCP toolset plugins** in the `.uproject`: they break the Wasm cook (GameFeatureData error). To use Unreal MCP in a later editor session, enable `ModelContextProtocol` + `AllToolsets` temporarily and turn them off before packaging.
- Mouse-only controls, plus optional keys. Sound starts only after the first click (`StartMode=Click`).
- Keep these files current as features land: `README.md`, `CHANGELOG.md`, `FEATURES.md`, `CREDITS.md`, `docs/DEV_GUIDE.md`.

## Source layout
- `Source/Bezi/Public|Private`, the one runtime module:
  - `WorkshopGameMode`: owns the state machine.
  - `LevelBoard`: grid, tiles, simulation tick.
  - `GridBot`: walker.
  - `BoardTypes`: enums, structs, part rules.
  - `LevelLibrary`: ASCII levels.
  - `WorkshopPawn`: camera and mouse.
  - `WorkshopHUDWidget`: UMG in code.
  - `BeziArtSet`: cook manifest.
  - `Proto/`: Prototype Lab. `FProtoGame` holds 10 standalone sample games in `ProtoGamesA/B.cpp`, and `AProtoBoard` renders them. See `docs/PROTOTYPES.md`.
  - `Tests/`: automation tests.
- `Tools/`: PowerShell build scripts and editor Python.
- `docs/`: dev guide, itch page copy, devlog, submit checklist.

## Git
- Local repo with LFS for binary assets (`.gitattributes`). Commit after each working milestone.
- Author: `ohmcodes <ohmcodes@gmail.com>`. Add the trailer `Co-authored-by: Mark-Oasan <markoasan@gmail.com>`. Do not add Claude as co-author.
- There is no remote yet, so don't push.
