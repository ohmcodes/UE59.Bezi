#include "LevelLibrary.h"

/*
 * LEVEL LEGEND (rows are written top to bottom; every row in a level must have the same width)
 *
 *   .  empty                 #  wall (phaseable)        X  bedrock (not phaseable)
 *   %  vent (tiny only)      ^  spikes                  E  exit
 *   H  hold plate            D  door (opens while a courier is docked on any plate)
 *   S  start, walking right  s  start, walking left       ~  crumbling floor (breaks once a courier steps off it)
 *
 * Lowercase part letters in Rows are LOCKED parts the player cannot move:
 *   u d l r  gravity arrow (up/down/left/right)   p phase gate   o portal   z shrink pad   e echo splitter
 *
 * Solution is the same grid with the reference solution's parts drawn in. It is checked by the automation test
 * Bezi.Levels.Solvable, so every level is proven solvable. Tray syntax: "a2 p1 o2 z1 e1" (arrow, phase, portal,
 * shrink, echo).
 */

namespace
{
	TArray<int32> ParseTray(const TCHAR* Spec)
	{
		TArray<int32> Tray;
		Tray.Init(0, (int32)EPart::Count);
		TArray<FString> Tokens;
		FString(Spec).ParseIntoArrayWS(Tokens);
		for (const FString& Tok : Tokens)
		{
			if (Tok.Len() < 2) continue;
			const int32 N = FCString::Atoi(*Tok.Mid(1));
			switch (Tok[0])
			{
			case TEXT('a'): Tray[(int32)EPart::Arrow] = N; break;
			case TEXT('p'): Tray[(int32)EPart::Phase] = N; break;
			case TEXT('o'): Tray[(int32)EPart::Portal] = N; break;
			case TEXT('z'): Tray[(int32)EPart::Shrink] = N; break;
			case TEXT('e'): Tray[(int32)EPart::Echo] = N; break;
			default: break;
			}
		}
		return Tray;
	}

	FLevelDef Make(const TCHAR* Id, const TCHAR* Name, const TCHAR* Hint, const TCHAR* Tray,
		std::initializer_list<const TCHAR*> Rows, std::initializer_list<const TCHAR*> Solution,
		std::initializer_list<const TCHAR*> PastSolution = {})
	{
		FLevelDef L;
		L.Id = Id;
		L.Name = Name;
		L.Hint = Hint;
		L.Tray = ParseTray(Tray);
		for (const TCHAR* R : Rows) L.Rows.Add(R);
		for (const TCHAR* R : Solution) L.Solution.Add(R);
		// "T" in the tray spec marks a Past Self level (time: the last run comes back as a ghost).
		L.bPastSelf = FString(Tray).Contains(TEXT("T"), ESearchCase::CaseSensitive);
		for (const TCHAR* R : PastSolution) L.PastSolution.Add(R);
		return L;
	}

	TArray<FLevelDef> BuildLevels()
	{
		TArray<FLevelDef> Out;

		Out.Add(Make(TEXT("01"), TEXT("First Shift"),
			TEXT("Your courier walks by itself. Press RUN and watch it deliver."),
			TEXT(""),
			{
				TEXT("##########"),
				TEXT("#........#"),
				TEXT("#S......E#"),
				TEXT("##########"),
			},
			{
				TEXT("##########"),
				TEXT("#........#"),
				TEXT("#S......E#"),
				TEXT("##########"),
			}));

		Out.Add(Make(TEXT("02"), TEXT("Up Is Optional"),
			TEXT("Spikes ahead. Place a Gravity Arrow pointing UP and the ceiling becomes the floor. Another one brings it back down. Start on the glowing cell."),
			TEXT("a2"),
			{
				TEXT("############"),
				TEXT("#..........#"),
				TEXT("#..........#"),
				TEXT("#S...^^^..E#"),
				TEXT("############"),
			},
			{
				TEXT("############"),
				TEXT("#........d.#"),
				TEXT("#..........#"),
				TEXT("#S.u.^^^..E#"),
				TEXT("############"),
			}));

		Out.Add(Make(TEXT("03"), TEXT("Wall Walker"),
			TEXT("Gravity can point sideways too. When down changes, the courier walks away from its old floor."),
			TEXT("a1"),
			{
				TEXT("##########"),
				TEXT("#.......E#"),
				TEXT("#.....####"),
				TEXT("#.....#..#"),
				TEXT("#.....#..#"),
				TEXT("#S....#..#"),
				TEXT("##########"),
			},
			{
				TEXT("##########"),
				TEXT("#.......E#"),
				TEXT("#.....####"),
				TEXT("#.....#..#"),
				TEXT("#.....#..#"),
				TEXT("#S...r#..#"),
				TEXT("##########"),
			}));

		Out.Add(Make(TEXT("04"), TEXT("Spike Garden"),
			TEXT("Arrows work in mid-air too. You have three. You only need two."),
			TEXT("a3"),
			{
				TEXT("##############"),
				TEXT("#.....^^.....#"),
				TEXT("#............#"),
				TEXT("#S..^^...^^.E#"),
				TEXT("##############"),
			},
			{
				TEXT("##############"),
				TEXT("#.....^^.....#"),
				TEXT("#..r.........#"),
				TEXT("#S.u^^...^^.E#"),
				TEXT("##############"),
			}));

		Out.Add(Make(TEXT("05"), TEXT("Walk Through It"),
			TEXT("A Phase Gate charges the courier. The next wall it bumps into, it walks straight through."),
			TEXT("p1"),
			{
				TEXT("##########"),
				TEXT("#........#"),
				TEXT("#S..#...E#"),
				TEXT("##########"),
			},
			{
				TEXT("##########"),
				TEXT("#........#"),
				TEXT("#Sp.#...E#"),
				TEXT("##########"),
			}));

		Out.Add(Make(TEXT("06"), TEXT("Ceiling Ghost"),
			TEXT("Fall up, then phase. Parts stack into machines."),
			TEXT("a1 p1"),
			{
				TEXT("############"),
				TEXT("#....#....E#"),
				TEXT("#....#######"),
				TEXT("#S.........#"),
				TEXT("############"),
			},
			{
				TEXT("############"),
				TEXT("#...p#....E#"),
				TEXT("#....#######"),
				TEXT("#S.u.......#"),
				TEXT("############"),
			}));

		Out.Add(Make(TEXT("07"), TEXT("Fold Here"),
			TEXT("Portals come in pairs. Step into one, step out of the other. Space is just paper."),
			TEXT("o2"),
			{
				TEXT("############"),
				TEXT("#S.........#"),
				TEXT("#########..#"),
				TEXT("#.......#..#"),
				TEXT("#.E.....#..#"),
				TEXT("############"),
			},
			{
				TEXT("############"),
				TEXT("#S.........#"),
				TEXT("#########..#"),
				TEXT("#.......#..#"),
				TEXT("#.E...o.#o.#"),
				TEXT("############"),
			}));

		Out.Add(Make(TEXT("08"), TEXT("Sealed Delivery"),
			TEXT("The exit is walled in on every side. Walls only matter if you go around them."),
			TEXT("a1 o2"),
			{
				TEXT("##############"),
				TEXT("#...........E#"),
				TEXT("##############"),
				TEXT("#............#"),
				TEXT("#S.^^^^^^^^^.#"),
				TEXT("##############"),
			},
			{
				TEXT("##############"),
				TEXT("#.o.........E#"),
				TEXT("##############"),
				TEXT("#............#"),
				TEXT("#So^^^^^^^^^.#"),
				TEXT("##############"),
			}));

		Out.Add(Make(TEXT("09"), TEXT("Small Talk"),
			TEXT("A Shrink Pad makes the courier tiny. Tiny couriers fit through vents. Stepping on it again makes it big."),
			TEXT("z1"),
			{
				TEXT("##########"),
				TEXT("#........#"),
				TEXT("#S..%...E#"),
				TEXT("##########"),
			},
			{
				TEXT("##########"),
				TEXT("#........#"),
				TEXT("#Sz.%...E#"),
				TEXT("##########"),
			}));

		Out.Add(Make(TEXT("10"), TEXT("Down the Drain"),
			TEXT("Vents in the floor work too. Mind where you shrink: the pad toggles each time it's crossed."),
			TEXT("z1"),
			{
				TEXT("############"),
				TEXT("#S.........#"),
				TEXT("#%##########"),
				TEXT("#..........#"),
				TEXT("#.........E#"),
				TEXT("############"),
			},
			{
				TEXT("############"),
				TEXT("#S........z#"),
				TEXT("#%##########"),
				TEXT("#..........#"),
				TEXT("#.........E#"),
				TEXT("############"),
			}));

		Out.Add(Make(TEXT("11"), TEXT("Two of Me"),
			TEXT("A courier on a Hold Plate stays there and keeps every door open. The Echo Splitter makes a second courier."),
			TEXT("e1"),
			{
				TEXT("############"),
				TEXT("#..........#"),
				TEXT("#H...S..D.E#"),
				TEXT("############"),
			},
			{
				TEXT("############"),
				TEXT("#..........#"),
				TEXT("#H...Se.D.E#"),
				TEXT("############"),
			}));

		Out.Add(Make(TEXT("12"), TEXT("Paradox Engine"),
			TEXT("Everything you've learned, in one machine. One of you holds the door. The other does the impossible."),
			TEXT("a1 p1 o2 z1 e1"),
			{
				TEXT("##############"),
				TEXT("#E%D.........#"),
				TEXT("#####........#"),
				TEXT("#H.....s.....#"),
				TEXT("##############"),
			},
			{
				TEXT("##############"),
				TEXT("#E%D.z.......#"),
				TEXT("#####........#"),
				TEXT("#H....e...u..#"),
				TEXT("##############"),
			}));

		// --- Bonus work orders: crumbling floors.

		Out.Add(Make(TEXT("13"), TEXT("Burnt Bridges"),
			TEXT("Orange floor crumbles once you step off it. You can cross it once. Find another way back."),
			TEXT("a2"),
			{
				TEXT("############"),
				TEXT("#..........#"),
				TEXT("#E.S.......#"),
				TEXT("####~~~~####"),
				TEXT("####^^^^####"),
			},
			{
				TEXT("############"),
				TEXT("#.d........#"),
				TEXT("#E.S.....u.#"),
				TEXT("####~~~~####"),
				TEXT("####^^^^####"),
			}));

		Out.Add(Make(TEXT("14"), TEXT("Return Ticket"),
			TEXT("The exit is sealed behind you and the bridge won't survive a second crossing. Fold space instead."),
			TEXT("o2"),
			{
				TEXT("############"),
				TEXT("#..........#"),
				TEXT("#E#S.......#"),
				TEXT("####~~~~####"),
				TEXT("####^^^^####"),
			},
			{
				TEXT("############"),
				TEXT("#o.........#"),
				TEXT("#E#S.....o.#"),
				TEXT("####~~~~####"),
				TEXT("####^^^^####"),
			}));

		Out.Add(Make(TEXT("15"), TEXT("Bridge for One"),
			TEXT("Someone has to hold the plate before you reach the door, and the floor only takes one trip. Timing is everything."),
			TEXT("e1"),
			{
				TEXT("#############"),
				TEXT("#...........#"),
				TEXT("#E.D...sH...#"),
				TEXT("#####~~######"),
				TEXT("#####^^######"),
			},
			{
				TEXT("#############"),
				TEXT("#...........#"),
				TEXT("#E.D..esH...#"),
				TEXT("#####~~######"),
				TEXT("#####^^######"),
			}));

		// --- Past Self: your previous run comes back as a ghost and helps.

		Out.Add(Make(TEXT("16"), TEXT("Yesterday's Help"),
			TEXT("PAST SELF: each run replays your previous run as a ghost, and a ghost on a plate holds the doors open. Let this run fail on the plate, then build a new route for the next one."),
			TEXT("a2 T"),
			{
				TEXT("############"),
				TEXT("#.......####"),
				TEXT("#H....S.D.E#"),
				TEXT("############"),
			},
			{
				TEXT("############"),
				TEXT("#......d####"),
				TEXT("#H...uS.D.E#"),
				TEXT("############"),
			},
			{
				TEXT("############"),
				TEXT("#.......####"),
				TEXT("#H....S.D.E#"),
				TEXT("############"),
			}));

		Out.Add(Make(TEXT("17"), TEXT("Scaffolding"),
			TEXT("PAST SELF: the plate is on the ceiling. Your past self needs a way up; you don't. Build it for one run, then take it away."),
			TEXT("a1 T"),
			{
				TEXT("############"),
				TEXT("#H.........#"),
				TEXT("#.....S.D.E#"),
				TEXT("############"),
			},
			{
				TEXT("############"),
				TEXT("#H.........#"),
				TEXT("#.....S.D.E#"),
				TEXT("############"),
			},
			{
				TEXT("############"),
				TEXT("#H.........#"),
				TEXT("#...u.S.D.E#"),
				TEXT("############"),
			}));

		return Out;
	}
}

const TArray<FLevelDef>& LevelLibrary::GetLevels()
{
	static const TArray<FLevelDef> Levels = BuildLevels();
	return Levels;
}
