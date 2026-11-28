# Features

## Gameplay
- [x] Auto-walking courier: falls, walks, turns at walls
- [x] Build mode: place, pick up, remove and rotate parts on a grid; limited tray per level
- [x] Run mode: deterministic simulation with smooth playback; stop and tweak at any time
- [x] Speed x1 / x2 / x4
- [x] Parts: Gravity Arrow, Phase Gate, Portal pair, Shrink Pad, Echo Splitter
- [x] Tiles: wall, bedrock, vent, spikes, exit, hold plate, door
- [x] Fail reasons: destroyed, parked on plate, endless loop (detected instantly)
- [x] "Elegance" rating: parts used compared with the designer's solution
- [x] 12 levels, all unlocked, progress saved

## Presentation
- [x] Blueprint-paper visual style (runtime-built from primitives)
- [x] Effects for gravity shifts, phasing, portals, shrink, echo, docking, exit, death
- [x] Synthesized SFX and music loop
- [x] UI that scales with canvas size (itch.io embed to full screen)

## Tech
- [x] Web build (UE 5.9 Wasm + WebGPU) and Windows build
- [x] Automation tests prove every level is solvable and needs parts

## Ideas (post-jam)
- [ ] Level editor and shareable level codes
- [ ] Rewind plate (time loop part)
- [ ] Gamepad / touch support
