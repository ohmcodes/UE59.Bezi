# Prototype Lab: 10 samples for the Bezi Jam 15 themes

Each prototype is a small standalone game that breaks one rule of reality (**UNREAL**). In each one, the player builds the impossible thing (**BLUEPRINT**): they place the parts, press RUN and watch.

**Where:** Title screen > **PROTOTYPE LAB**. All 10 use the same controls as the main game:
- **Left-click** places the selected tool. Click a placed item again to remove it. **Right-click** also removes.
- **1-4** pick a tool. **Space** runs or stops. **F** changes speed. **Backspace** clears. **M** or **Esc** returns to the lab.

Each prototype has one level, and every level is proven solvable:
- The automation test `Bezi.Proto.Solvable` checks two things for each level: building nothing does not win, and the reference solution does win.
- `Tools\Shots.ps1 -Proto` plays every reference solution in the running game and saves screenshots. Copies are in `docs/media/proto/`.

| # | Name | Broken rule | What you build | Reference solution |
|---|---|---|---|---|
| 1 | Gravity Painter | Gravity is a paint | Gravity arrows painted on cells. The ball falls whichever way its last painted cell says. | RIGHT where the ball lands, UP under the far shaft |
| 2 | Rising Rain | Rain falls up | Walls that trap upward-falling water in a ceiling basin before it escapes through the roof | One wall capping the roof hole above the spring |
| 3 | Solid Shadows | Shadows are solid | A lamp. Whatever it lights casts a solid shadow up to 5 cells long. | Lamp left of the pillar: its shadow bridges the spike pit |
| 4 | Paradox Gears | A gear spins both ways at once | A gear train from motor to output. On a grid, normal gears can never turn the output the required way, so you need the Paradox Gear. | 8 gears plus 1 paradox gear in the chain |
| 5 | Falling Up | Dominoes fall any way, even up | A domino chain that climbs a shaft to ring a bell | 2 RIGHT, 2 UP, 3 LEFT |
| 6 | Frozen Moments | Time stops inside a bubble | Time bubbles that freeze falling rocks in mid-air as a bridge | Bubbles in both pit cells |
| 7 | Heavy Light | Light has weight | Glass ledges for a falling, rolling beam of light, steering it into a solar panel | 2 ledges extending the shelf |
| 8 | Negative Space | Matter and nothing trade places | Inversions: walls become air, air becomes floor | Invert the blocking wall and both pit cells |
| 9 | Cold Fire | Fire freezes things | Cold fires that turn touching water into ice on the target cells | Plug the drain, plus one fire on each side |
| 10 | Anti-Mass | Gravity pushes | Anti-mass nodes that repel a launched ball into a ring | Found by search at test time (fewest nodes first) |

## Picking one for the jam

Any prototype can be grown into a full game. To do that, give it more levels (each is one `FProtoGrid` with its own solution) and its own art.
- The strongest theme fits are the ones where the player's construction is itself the impossible object: **Paradox Gears**, **Solid Shadows** and **Negative Space**.
- Rising Rain and Cold Fire look best in motion.
- Anti-Mass is the only continuous-physics prototype. It is the hardest to level-design by hand, which is why its solution is found by search.

## Code

- `Source/Bezi/Public/Proto/ProtoGame.h`:
  - `FProtoGame` base class: tools, placement, run/step/win/fail, and draw helpers.
  - Shared helpers `FProtoGrid` (ASCII grid), `FProtoWalker` (courier) and `StepDrops` (falling liquid).
- `Source/Bezi/Private/Proto/ProtoGamesA.cpp`: prototypes 1-5.
- `Source/Bezi/Private/Proto/ProtoGamesB.cpp`: prototypes 6-10.
- `Source/Bezi/Public/Proto/ProtoBoard.h`: the actor.
  - It renders a game's `Draw()` shape list through a pool of mesh components.
  - It also forwards clicks and steps the simulation.
- The HUD screens `Prototypes` and `ProtoPlaying` are in `WorkshopHUD.cpp`. Input is handled in `WorkshopPlayerController.cpp` (`HandleProtoInput`).

To add an 11th prototype:
1. Subclass `FProtoGame`. In `Setup()` parse the grid and define tools, then implement `CanPlace`, `ApplySolution`, `OnRun`, `OnStep` and `Draw`.
2. Add a factory function and register it in `ProtoLibrary::Create`.
3. Bump `ProtoLibrary::Num()` and the count in the test.
