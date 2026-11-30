# Features

## Gameplay
- [x] Auto-walking courier: falls, walks, turns at walls
- [x] Build mode: place, pick up, remove and rotate parts on a grid; limited tray per level
- [x] Run mode: deterministic simulation with smooth playback; stop and tweak at any time
- [x] Speed x1 / x2 / x4
- [x] Parts: Gravity Arrow, Phase Gate, Portal pair, Shrink Pad, Echo Splitter
- [x] Tiles: wall, bedrock, vent, spikes, exit, hold plate, door, crumbling floor
- [x] Fail reasons: destroyed, parked on plate, endless loop (detected instantly)
- [x] First-click hint on level 2 for new players
- [x] "Elegance" rating: parts used compared with the designer's solution
- [x] 17 levels, all unlocked, progress saved
- [x] Past Self: the previous run replays as a ghost that can hold plates (levels 16-17)
- [x] Drag and drop to move placed parts, or drag new parts straight from the tray
- [x] Part icons in the tray and level pictures on the Work Orders screen

## Prototype Lab (10 samples for the themes)
- [x] Gravity Painter, Rising Rain, Solid Shadows, Paradox Gears, Falling Up
- [x] Frozen Moments, Heavy Light, Negative Space, Cold Fire, Anti-Mass
- [x] Shared framework: one actor renders any prototype from a list of shapes
- [x] Every prototype proven solvable (and not solvable by building nothing) by `Bezi.Proto.Solvable`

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
