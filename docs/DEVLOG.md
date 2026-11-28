# Devlog: Paradox Workshop (Bezi Jam 15)

**Paradox Workshop:** reality has rules; you have parts. Build impossible machines for a courier who won't take orders.
**Play it:** <itch.io link here>

*(attach 3-4 screenshots or a short GIF: a gravity flip, a portal jump, the echo split on level 12)*

## About the game
You never control the courier. It walks on its own: it falls, walks forward and turns at walls. Your job is to place parts on a blueprint grid so that its walk ends at the exit. Every part breaks one rule of reality:
- **Gravity Arrows** make walls and ceilings into floors.
- **Phase Gates** let it walk through one wall.
- **Portals** fold space.
- **Shrink Pads** make it fit through vents.
- **Echo Splitters** split it into two couriers, so one can hold a door while the other walks through.

That's how we read the two themes:
- **UNREAL:** physics is a suggestion.
- **BLUEPRINT:** the player builds the impossible. They never get a superpower button.

## Built with
- Unreal Engine 5.9 and its new **WebAssembly + WebGPU** platform (Preview), C++ and Slate.
- Claude Code as an AI pair programmer for gameplay code, build scripts and level verification.
- All audio is synthesized from a Python script. All visuals are engine primitives plus three code-generated materials. There are zero textures.
- We did not use Bezi for this entry.

## How we made it
1. **De-risk the web build first.** Before any gameplay, we packaged an empty C++ project for Wasm. The first engine build for the web took about 16 minutes; later builds are incremental. With the pipeline proven on day one, the risky part was done.
2. **Sim first, visuals second.** The whole puzzle is a deterministic grid simulation in plain C++ (`FBoardSim`), with no actors and no time. The visual board only interpolates between sim steps. This gave us two superpowers of our own:
   - **Every level is unit-tested.** Each level stores the designer's solution as an ASCII overlay, and an automation test plays it headless. A level can't ship broken, and it can't be solvable with zero parts.
   - **Instant loop detection.** If the sim ever repeats a state, the courier is walking in circles, so the run fails right away with a friendly message.
3. **Everything in code.** The UI is Slate built in C++, and assets are made by editor Python scripts. The project can be rebuilt end to end from text, which made it easy to iterate fast and review every change as a diff.
4. **Web-friendly look.** WebGPU in UE 5.9 runs the mobile renderer. Instead of fighting that, we went with a glowing blueprint-paper style: unlit lines, a few lit cubes, bloom. It's cheap to render and on-theme.

## What we'd do next
A level editor with shareable codes, a Rewind part (time loops!) and touch controls.
