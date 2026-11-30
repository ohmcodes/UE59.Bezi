# itch.io page copy (paste-ready)

**Title:** Paradox Workshop
**Short description / tagline:** Reality has rules. You have parts.
**Genre:** Puzzle
**Tags:** puzzle, gravity, portals, physics, logic, unreal-engine, short, singleplayer, bezi-jam, 2d
**Kind of project:** HTML (upload `ParadoxWorkshop-Web.zip`, tick "This file will be played in the browser").
Web only for the jam: do not upload the Win64 zip (it is an older build).

**Embed options:**
- Viewport 1280 x 720
- **SharedArrayBuffer support: ON** (required)
- Fullscreen button: ON
- Mobile friendly: OFF
- Automatically start on page load: OFF (players click the embed, which also unlocks sound)

## Images and theme (all in `docs/media/itch/`)

| itch field | File | Notes |
|---|---|---|
| Cover image | `cover_630x500.gif` | Animated. `cover_630x500.png` is a still fallback. |
| Screenshots | `gif_1.gif` to `gif_5.gif` | 640x360 animated: gravity, Past Self, portals, crumbling bridge, prototype lab |
| Gameplay video / trailer | `trailer.mp4` | 28 s. itch only takes a YouTube or Vimeo link, so upload it there first. |
| Theme > Banner | `banner_960x240.png` | |
| Theme > Background | `background_tile.png` | Set to **Repeat**, colour `#05133D` |
| Theme > Embed background | `embed_bg_1280x720.png` | Shown behind the game before it starts |
| Theme colours | bg `#05133D`, text `#E8F6FF`, links `#FF7A1A`, buttons `#FF7A1A` | Match the game |

---

## Page body

**A courier bot walks on its own. It falls when nothing holds it up, walks until it hits a wall, and never listens to you.**

So don't steer it. **Build the impossible machine it walks through.**

Place reality-breaking parts on a blueprint grid, press **RUN**, and watch. Your courier falls *up*, walks *through* walls, folds space, shrinks to fit a vent, or splits in two so one copy can hold a door open for the other.

### Parts
- **Gravity Arrow:** down is wherever you point it. Walls become floors and ceilings become roads.
- **Phase Gate:** the next wall your courier bumps, it walks straight through.
- **Portal:** two holes in space. In one, out the other.
- **Shrink Pad:** tiny couriers fit through vents.
- **Echo Splitter:** one courier becomes two.

### Past Self
In the final work orders, **every run you make is recorded**. Your next run is joined by a translucent ghost of the last one. Your past self can stand on a plate and hold a door open for you, so the winning plan starts with a run that fails on purpose.

### Hazards
Spikes, sealed doors with hold plates, vents, and **crumbling floors** that carry your courier once and then fall away.

### Content
- **17 work orders**, from a gentle start to timing puzzles and two-run Past Self puzzles. Every one is proven solvable by an automated test.
- A rating on each solve: can you match or beat the designer's part count?
- **Bonus: Prototype Lab.** 10 small experiments, each breaking a different rule of reality:
  - rain that falls up
  - shadows you can stand on
  - a gear that spins both ways at once
  - dominoes that fall upward
  - frozen moments
  - heavy light
  - negative space
  - cold fire
  - gravity that pushes
  - gravity you paint

### Controls
**Mouse only, or with keys:**

| Input | Action |
|---|---|
| Left-click | Place a part. Click a placed part to pick it up, or drag it to move it. |
| Right-click | Remove a part, or rotate an arrow |
| 1-5 | Pick a part |
| R | Rotate the arrow |
| Space / Enter | Run / stop, then next level |
| F | Speed x1 / x2 / x4 |
| Backspace | Clear your machine |
| M / Esc | Level menu |

### Browser support
Desktop **Chrome or Edge** recommended. The game needs WebGPU. Firefox 141+ on Windows also works but loads more slowly. If your browser can't run it, try the latest Chrome or Edge on a desktop. The first load is about 50 MB; later visits load from cache.

### Jam themes
- **UNREAL:** every part breaks a rule of reality: gravity, solidity, distance, size, identity.
- **BLUEPRINT:** you never control the courier. You build the machine on blueprint paper, and *that* makes the impossible happen.

### Built with
- Unreal Engine 5.9 (WebAssembly + WebGPU preview), C++, Slate.
- Claude Code (AI coding assistant) for code, tooling and level verification.
- No Bezi used. The courier is Bezi's mascot, modelled in Blender and recoloured orange as a nod to the jam host.
- All sounds and music were synthesized in code. The visuals are built from engine primitives. Font: Roboto (Apache 2.0).

Made for **Bezi Jam 15**.
