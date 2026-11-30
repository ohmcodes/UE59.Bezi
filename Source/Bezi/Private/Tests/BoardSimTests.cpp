#include "Misc/AutomationTest.h"
#include "BoardSim.h"
#include "LevelLibrary.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBeziLevelsSolvableTest, "Bezi.Levels.Solvable",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FBeziLevelsSolvableTest::RunTest(const FString& Parameters)
{
	const TArray<FLevelDef>& Levels = LevelLibrary::GetLevels();
	TestTrue(TEXT("has levels"), Levels.Num() >= 12);

	for (const FLevelDef& Level : Levels)
	{
		TArray<ETile> Tiles;
		FIntPoint Start, Walk;
		TArray<FPlacedPart> Locked;
		FString Error;
		if (!TestTrue(FString::Printf(TEXT("%s parses (%s)"), *Level.Id, *Error), FBoardSim::ParseLevel(Level, Tiles, Start, Walk, Locked, &Error)))
		{
			continue;
		}

		// The reference solution must be legal: empty cells only and within the tray.
		const TArray<FPlacedPart> Solution = FBoardSim::ParseSolution(Level);
		TArray<int32> Used;
		Used.Init(0, (int32)EPart::Count);
		for (const FPlacedPart& P : Solution)
		{
			Used[(int32)P.Type]++;
			const ETile T = Tiles[P.Cell.Y * Level.Width() + P.Cell.X];
			TestTrue(FString::Printf(TEXT("%s: solution part at (%d,%d) is on an empty cell"), *Level.Id, P.Cell.X, P.Cell.Y),
				T == ETile::Empty && P.Cell != Start);
		}
		for (int32 i = 1; i < (int32)EPart::Count; ++i)
		{
			TestTrue(FString::Printf(TEXT("%s: solution uses %d of part %d, tray has %d"), *Level.Id, Used[i], i, Level.TrayCount((EPart)i)),
				Used[i] <= Level.TrayCount((EPart)i));
		}

		FBoardSim Sim;
		TestTrue(TEXT("init"), Sim.Init(Level, Solution, &Error));
		if (Level.bPastSelf)
		{
			// Record the past run, then prove the final machine only wins with that ghost beside it.
			FLevelDef Past = Level;
			Past.Solution = Level.PastSolution;
			FBoardSim PastSim;
			PastSim.Init(Level, FBoardSim::ParseSolution(Past));
			PastSim.RunToEnd();
			FBoardSim Alone;
			Alone.Init(Level, Solution);
			TestNotEqual(FString::Printf(TEXT("%s needs its past self"), *Level.Id), (int32)Alone.RunToEnd(), (int32)ESimResult::Won);
			Sim.SetGhost(PastSim.GetRecordedTrail());
		}
		const ESimResult Result = Sim.RunToEnd();
		TestEqual(FString::Printf(TEXT("%s '%s' reference solution wins (%s, %d steps)"), *Level.Id, *Level.Name, *Sim.GetFailReason(), Sim.GetStepCount()),
			(int32)Result, (int32)ESimResult::Won);

		// Every level after the first must actually need parts.
		if (Level.Id != TEXT("01"))
		{
			FBoardSim Empty;
			Empty.Init(Level, {});
			TestNotEqual(FString::Printf(TEXT("%s is not solvable without parts"), *Level.Id), (int32)Empty.RunToEnd(), (int32)ESimResult::Won);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBeziSimRulesTest, "Bezi.Sim.Rules",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FBeziSimRulesTest::RunTest(const FString& Parameters)
{
	auto MakeLevel = [](std::initializer_list<const TCHAR*> Rows)
	{
		FLevelDef L;
		L.Id = TEXT("t");
		for (const TCHAR* R : Rows) L.Rows.Add(R);
		L.Tray.Init(9, (int32)EPart::Count);
		return L;
	};

	// Spikes kill.
	{
		FBoardSim Sim;
		Sim.Init(MakeLevel({ TEXT("#####"), TEXT("#S^E#"), TEXT("#####") }), {});
		TestEqual(TEXT("spikes kill"), (int32)Sim.RunToEnd(), (int32)ESimResult::Failed);
	}
	// Endless loop is detected long before MaxSteps.
	{
		FBoardSim Sim;
		Sim.Init(MakeLevel({ TEXT("#######"), TEXT("#S..#E#"), TEXT("#######") }), {});
		TestEqual(TEXT("loop fails"), (int32)Sim.RunToEnd(), (int32)ESimResult::Failed);
		TestTrue(TEXT("loop detected early"), Sim.GetStepCount() < 20);
	}
	// Gravity arrow sideways: walk direction becomes "away from old floor".
	{
		FBoardSim Sim;
		FPlacedPart Arrow;
		Arrow.Type = EPart::Arrow;
		Arrow.Cell = FIntPoint(2, 1);
		Arrow.Dir = BoardDirs::Right;
		Sim.Init(MakeLevel({ TEXT("#####"), TEXT("#...#"), TEXT("#S..#"), TEXT("#####E") }), {}); // invalid widths are rejected
		FString Err;
		TestFalse(TEXT("ragged level rejected"), Sim.Init(MakeLevel({ TEXT("#####"), TEXT("#S.E##") }), {}, &Err));
		Sim.Init(MakeLevel({ TEXT("#####"), TEXT("#...#"), TEXT("#S.E#"), TEXT("#####") }), { Arrow });
		Sim.Step(); // move to (2,1) and get the arrow
		TestEqual(TEXT("gravity right"), Sim.GetBots()[0].Gravity, BoardDirs::Right);
		TestEqual(TEXT("walk up"), Sim.GetBots()[0].Walk, BoardDirs::Up);
	}
	// Crumbling floor: holds the courier, breaks after it steps off, and the way back is gone.
	{
		FBoardSim Sim;
		Sim.Init(MakeLevel({ TEXT("#######"), TEXT("#S...E#"), TEXT("##~####"), TEXT("##^####") }), {});
		Sim.Step(); // onto the crumbling floor's cell
		TestFalse(TEXT("crumble holds while standing"), Sim.IsBroken(FIntPoint(2, 1)));
		Sim.Step(); // steps off
		TestTrue(TEXT("crumble breaks after stepping off"), Sim.IsBroken(FIntPoint(2, 1)));
		TestEqual(TEXT("crossing once still reaches the exit"), (int32)Sim.RunToEnd(), (int32)ESimResult::Won);
	}
	return true;
}

#endif
