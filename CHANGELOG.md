# Changelog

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
