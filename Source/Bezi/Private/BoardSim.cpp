#include "BoardSim.h"
#include "Misc/ScopeExit.h"

#define LOCTEXT_NAMESPACE "BoardSim"

// ---------------------------------------------------------------------------------------------------------------------
// PartInfo

FText PartInfo::DisplayName(EPart P)
{
	switch (P)
	{
	case EPart::Arrow:  return LOCTEXT("Arrow", "Gravity Arrow");
	case EPart::Phase:  return LOCTEXT("Phase", "Phase Gate");
	case EPart::Portal: return LOCTEXT("Portal", "Portal");
	case EPart::Shrink: return LOCTEXT("Shrink", "Shrink Pad");
	case EPart::Echo:   return LOCTEXT("Echo", "Echo Splitter");
	default:            return FText::GetEmpty();
	}
}

FText PartInfo::Description(EPart P)
{
	switch (P)
	{
	case EPart::Arrow:  return LOCTEXT("ArrowD", "Down is now wherever the arrow points. Right-click or R to rotate.");
	case EPart::Phase:  return LOCTEXT("PhaseD", "Charges the courier: the next wall it bumps, it walks straight through.");
	case EPart::Portal: return LOCTEXT("PortalD", "Place two. Step into one, step out of the other.");
	case EPart::Shrink: return LOCTEXT("ShrinkD", "Toggles tiny mode. Tiny couriers fit through vents.");
	case EPart::Echo:   return LOCTEXT("EchoD", "Splits the courier in two. The echo walks the other way. One use.");
	default:            return FText::GetEmpty();
	}
}

FLinearColor PartInfo::Color(EPart P)
{
	switch (P)
	{
	case EPart::Arrow:  return FLinearColor(1.0f, 0.62f, 0.1f);
	case EPart::Phase:  return FLinearColor(0.75f, 0.35f, 1.0f);
	case EPart::Portal: return FLinearColor(0.1f, 0.95f, 0.75f);
	case EPart::Shrink: return FLinearColor(1.0f, 0.3f, 0.55f);
	case EPart::Echo:   return FLinearColor(0.35f, 0.75f, 1.0f);
	default:            return FLinearColor::White;
	}
}

TCHAR PartInfo::ToChar(EPart P, const FIntPoint& Dir)
{
	switch (P)
	{
	case EPart::Arrow:
		if (Dir == BoardDirs::Up) return TEXT('u');
		if (Dir == BoardDirs::Down) return TEXT('d');
		if (Dir == BoardDirs::Left) return TEXT('l');
		return TEXT('r');
	case EPart::Phase:  return TEXT('p');
	case EPart::Portal: return TEXT('o');
	case EPart::Shrink: return TEXT('z');
	case EPart::Echo:   return TEXT('e');
	default:            return TEXT('.');
	}
}

bool PartInfo::FromChar(TCHAR C, EPart& OutPart, FIntPoint& OutDir)
{
	OutDir = BoardDirs::Up;
	switch (C)
	{
	case TEXT('u'): OutPart = EPart::Arrow; OutDir = BoardDirs::Up; return true;
	case TEXT('d'): OutPart = EPart::Arrow; OutDir = BoardDirs::Down; return true;
	case TEXT('l'): OutPart = EPart::Arrow; OutDir = BoardDirs::Left; return true;
	case TEXT('r'): OutPart = EPart::Arrow; OutDir = BoardDirs::Right; return true;
	case TEXT('p'): OutPart = EPart::Phase; return true;
	case TEXT('o'): OutPart = EPart::Portal; return true;
	case TEXT('z'): OutPart = EPart::Shrink; return true;
	case TEXT('e'): OutPart = EPart::Echo; return true;
	default: return false;
	}
}

// ---------------------------------------------------------------------------------------------------------------------
// Parsing

static FIntPoint RowColToCell(int32 Row, int32 Col, int32 Height) { return FIntPoint(Col, Height - 1 - Row); }

bool FBoardSim::ParseLevel(const FLevelDef& Level, TArray<ETile>& OutTiles, FIntPoint& OutStart, FIntPoint& OutStartWalk,
	TArray<FPlacedPart>& OutLockedParts, FString* OutError)
{
	const int32 W = Level.Width();
	const int32 H = Level.Height();
	if (W == 0 || H == 0)
	{
		if (OutError) *OutError = TEXT("empty level");
		return false;
	}
	OutTiles.Init(ETile::Empty, W * H);
	OutLockedParts.Reset();
	bool bFoundStart = false;
	bool bFoundExit = false;
	for (int32 Row = 0; Row < H; ++Row)
	{
		const FString& Line = Level.Rows[Row];
		if (Line.Len() != W)
		{
			if (OutError) *OutError = FString::Printf(TEXT("%s: row %d has width %d, expected %d"), *Level.Id, Row, Line.Len(), W);
			return false;
		}
		for (int32 Col = 0; Col < W; ++Col)
		{
			const FIntPoint Cell = RowColToCell(Row, Col, H);
			ETile& T = OutTiles[Cell.Y * W + Cell.X];
			const TCHAR C = Line[Col];
			EPart Part;
			FIntPoint Dir;
			switch (C)
			{
			case TEXT('.'): break;
			case TEXT('#'): T = ETile::Wall; break;
			case TEXT('X'): T = ETile::Bedrock; break;
			case TEXT('%'): T = ETile::Vent; break;
			case TEXT('^'): T = ETile::Spikes; break;
			case TEXT('E'): T = ETile::Exit; bFoundExit = true; break;
			case TEXT('H'): T = ETile::Plate; break;
			case TEXT('D'): T = ETile::Door; break;
			case TEXT('~'): T = ETile::Crumble; break;
			case TEXT('S'): OutStart = Cell; OutStartWalk = BoardDirs::Right; bFoundStart = true; break;
			case TEXT('s'): OutStart = Cell; OutStartWalk = BoardDirs::Left; bFoundStart = true; break;
			default:
				if (PartInfo::FromChar(C, Part, Dir))
				{
					FPlacedPart P;
					P.Type = Part;
					P.Cell = Cell;
					P.Dir = Dir;
					P.bLocked = true;
					OutLockedParts.Add(P);
				}
				else
				{
					if (OutError) *OutError = FString::Printf(TEXT("%s: unknown char '%c' at row %d col %d"), *Level.Id, C, Row, Col);
					return false;
				}
			}
		}
	}
	if (!bFoundStart || !bFoundExit)
	{
		if (OutError) *OutError = FString::Printf(TEXT("%s: missing start or exit"), *Level.Id);
		return false;
	}
	return true;
}

TArray<FPlacedPart> FBoardSim::ParseSolution(const FLevelDef& Level)
{
	TArray<FPlacedPart> Out;
	const int32 H = Level.Solution.Num();
	for (int32 Row = 0; Row < H; ++Row)
	{
		const FString& Line = Level.Solution[Row];
		for (int32 Col = 0; Col < Line.Len(); ++Col)
		{
			EPart Part;
			FIntPoint Dir;
			const bool bLockedInLevel = Level.Rows.IsValidIndex(Row) && Level.Rows[Row].IsValidIndex(Col) && Level.Rows[Row][Col] == Line[Col];
			if (!bLockedInLevel && PartInfo::FromChar(Line[Col], Part, Dir))
			{
				FPlacedPart P;
				P.Type = Part;
				P.Cell = RowColToCell(Row, Col, H);
				P.Dir = Dir;
				Out.Add(P);
			}
		}
	}
	return Out;
}

// ---------------------------------------------------------------------------------------------------------------------
// Simulation

bool FBoardSim::Init(const FLevelDef& Level, const TArray<FPlacedPart>& InParts, FString* OutError)
{
	FIntPoint Start, StartWalk;
	TArray<FPlacedPart> Locked;
	if (!ParseLevel(Level, Tiles, Start, StartWalk, Locked, OutError))
	{
		return false;
	}
	Width = Level.Width();
	Height = Level.Height();

	// Locked parts first, then the player's parts (portal pairing is by order within the whole list).
	Parts = Locked;
	for (const FPlacedPart& P : InParts)
	{
		if (!P.bLocked)
		{
			Parts.Add(P);
		}
	}

	Bots.Reset();
	FBotState Bot;
	Bot.Pos = Start;
	Bot.Walk = StartWalk;
	Bots.Add(Bot);

	PendingClones.Reset();
	UsedEchoes.Reset();
	OccupiedPlates.Reset();
	Broken.Reset();
	Ghost.Reset();
	bGhostActive = false;
	GhostPos = FIntPoint(INDEX_NONE, INDEX_NONE);
	Recorded.Reset();
	Recorded.Add(Start);
	SeenStates.Reset();
	StepEvents.Reset();
	bDoorsOpen = false;
	StepCount = 0;
	Result = ESimResult::Running;
	FailReason.Reset();
	return true;
}

ETile FBoardSim::GetTile(const FIntPoint& C) const
{
	return InBounds(C) ? Tiles[C.Y * Width + C.X] : ETile::Empty;
}

int32 FBoardSim::FindPartAt(const FIntPoint& C) const
{
	return Parts.IndexOfByPredicate([&C](const FPlacedPart& P) { return P.Cell == C; });
}

int32 FBoardSim::FindPortalTwin(int32 PartIndex) const
{
	if (!Parts.IsValidIndex(PartIndex) || Parts[PartIndex].Type != EPart::Portal)
	{
		return INDEX_NONE;
	}
	int32 Ordinal = 0;
	int32 MyOrdinal = INDEX_NONE;
	TArray<int32> PortalIndices;
	for (int32 i = 0; i < Parts.Num(); ++i)
	{
		if (Parts[i].Type == EPart::Portal)
		{
			if (i == PartIndex) MyOrdinal = Ordinal;
			PortalIndices.Add(i);
			++Ordinal;
		}
	}
	const int32 TwinOrdinal = (MyOrdinal % 2 == 0) ? MyOrdinal + 1 : MyOrdinal - 1;
	return PortalIndices.IsValidIndex(TwinOrdinal) ? PortalIndices[TwinOrdinal] : INDEX_NONE;
}

bool FBoardSim::IsSolidFor(const FIntPoint& C, const FBotState& Bot) const
{
	switch (GetTile(C))
	{
	case ETile::Wall:
	case ETile::Bedrock: return true;
	case ETile::Vent:    return !Bot.bSmall;
	case ETile::Door:    return !bDoorsOpen;
	case ETile::Crumble: return !Broken.Contains(C);
	default:             return false;
	}
}

void FBoardSim::Step()
{
	if (Result != ESimResult::Running)
	{
		return;
	}
	StepEvents.Reset();
	++StepCount;

	TArray<FIntPoint> PendingBreaks;
	for (int32 i = 0; i < Bots.Num(); ++i)
	{
		FBotState& Bot = Bots[i];
		if (!Bot.IsActive())
		{
			continue;
		}
		// Whatever happens below, if the bot ends up somewhere else, the crumbling floor it stood on gives way.
		const FIntPoint OldPos = Bot.Pos;
		const FIntPoint OldFloor = Bot.Pos + Bot.Gravity;
		ON_SCOPE_EXIT
		{
			if (Bots[i].Pos != OldPos && GetTile(OldFloor) == ETile::Crumble && !Broken.Contains(OldFloor))
			{
				PendingBreaks.AddUnique(OldFloor);
			}
		};

		const FIntPoint Below = Bot.Pos + Bot.Gravity;
		if (!IsSolidFor(Below, Bot))
		{
			Bot.Pos = Below;
			Emit(ESimEvent::Fall, i, Bot.Pos);
			EnterCell(i, false);
			continue;
		}

		const FIntPoint Ahead = Bot.Pos + Bot.Walk;
		if (!IsSolidFor(Ahead, Bot))
		{
			Bot.Pos = Ahead;
			Emit(ESimEvent::Move, i, Bot.Pos);
			EnterCell(i, false);
			continue;
		}

		const FIntPoint Beyond = Ahead + Bot.Walk;
		if (Bot.bCharged && GetTile(Ahead) == ETile::Wall && InBounds(Beyond) && !IsSolidFor(Beyond, Bot))
		{
			Bot.bCharged = false;
			Bot.Pos = Beyond;
			Emit(ESimEvent::Phased, i, Ahead);
			EnterCell(i, false);
			continue;
		}

		Bot.Walk = BoardDirs::Neg(Bot.Walk);
		Emit(ESimEvent::Turn, i, Bot.Pos);
	}

	for (const FIntPoint& C : PendingBreaks)
	{
		Broken.Add(C);
		Emit(ESimEvent::Crumbled, INDEX_NONE, C);
	}

	// Clones join after everyone moved so they start fresh next step.
	if (PendingClones.Num())
	{
		Bots.Append(PendingClones);
		PendingClones.Reset();
	}

	AdvanceGhost();
	Recorded.Add(Bots.Num() ? Bots[0].Pos : FIntPoint::ZeroValue);
	UpdateDoors();
	Decide();
}

void FBoardSim::SetGhost(const TArray<FIntPoint>& Trail)
{
	Ghost = Trail;
	bGhostActive = Ghost.Num() > 0;
	GhostPos = bGhostActive ? Ghost[0] : FIntPoint(INDEX_NONE, INDEX_NONE);
	UpdateDoors();
}

void FBoardSim::AdvanceGhost()
{
	if (!bGhostActive) return;
	if (StepCount < Ghost.Num())
	{
		GhostPos = Ghost[StepCount];
	}
	else if (GetTile(Ghost.Last()) != ETile::Plate)
	{
		// The past run is over. A past self that parked on a plate keeps holding it; any other fades away.
		bGhostActive = false;
	}
}

void FBoardSim::EnterCell(int32 BotIndex, bool bFromTeleport)
{
	FBotState& Bot = Bots[BotIndex];
	if (!InBounds(Bot.Pos))
	{
		Bot.bDead = true;
		Emit(ESimEvent::Died, BotIndex, Bot.Pos);
		return;
	}

	switch (GetTile(Bot.Pos))
	{
	case ETile::Spikes:
		Bot.bDead = true;
		Emit(ESimEvent::Died, BotIndex, Bot.Pos);
		return;
	case ETile::Exit:
		Bot.bExited = true;
		Emit(ESimEvent::Exited, BotIndex, Bot.Pos);
		return;
	case ETile::Plate:
		if (!OccupiedPlates.Contains(Bot.Pos))
		{
			OccupiedPlates.Add(Bot.Pos);
			Bot.bDocked = true;
			Emit(ESimEvent::Docked, BotIndex, Bot.Pos);
			return;
		}
		break;
	default:
		break;
	}

	if (bFromTeleport)
	{
		return; // arriving at a portal twin does not trigger the twin's part
	}

	const int32 PartIndex = FindPartAt(Bot.Pos);
	if (PartIndex == INDEX_NONE)
	{
		return;
	}
	const FPlacedPart& Part = Parts[PartIndex];
	switch (Part.Type)
	{
	case EPart::Arrow:
		if (Part.Dir != Bot.Gravity)
		{
			const FIntPoint OldGravity = Bot.Gravity;
			Bot.Gravity = Part.Dir;
			// Keep walking the same way if that still runs along the new floor; otherwise walk away from the old floor.
			if (Bot.Walk == Part.Dir || Bot.Walk == BoardDirs::Neg(Part.Dir))
			{
				Bot.Walk = BoardDirs::Neg(OldGravity);
			}
			Emit(ESimEvent::GravityShift, BotIndex, Bot.Pos);
		}
		break;
	case EPart::Phase:
		if (!Bot.bCharged)
		{
			Bot.bCharged = true;
			Emit(ESimEvent::Charged, BotIndex, Bot.Pos);
		}
		break;
	case EPart::Portal:
	{
		const int32 Twin = FindPortalTwin(PartIndex);
		if (Twin != INDEX_NONE)
		{
			Bot.Pos = Parts[Twin].Cell;
			Emit(ESimEvent::Teleported, BotIndex, Bot.Pos);
			EnterCell(BotIndex, true);
		}
		break;
	}
	case EPart::Shrink:
		Bot.bSmall = !Bot.bSmall;
		Emit(Bot.bSmall ? ESimEvent::Shrunk : ESimEvent::Grew, BotIndex, Bot.Pos);
		break;
	case EPart::Echo:
		if (!UsedEchoes.Contains(PartIndex))
		{
			UsedEchoes.Add(PartIndex);
			FBotState Clone = Bot;
			Clone.Walk = BoardDirs::Neg(Bot.Walk);
			Clone.bCharged = false;
			Clone.bIsClone = true;
			PendingClones.Add(Clone);
			Emit(ESimEvent::Cloned, BotIndex, Bot.Pos);
		}
		break;
	default:
		break;
	}
}

void FBoardSim::UpdateDoors()
{
	const bool bGhostOnPlate = bGhostActive && GetTile(GhostPos) == ETile::Plate;
	const bool bOpen = OccupiedPlates.Num() > 0 || bGhostOnPlate;
	if (bOpen && !bDoorsOpen)
	{
		Emit(ESimEvent::DoorsOpened, INDEX_NONE, FIntPoint::ZeroValue);
	}
	else if (!bOpen && bDoorsOpen)
	{
		Emit(ESimEvent::DoorsClosed, INDEX_NONE, FIntPoint::ZeroValue);
	}
	bDoorsOpen = bOpen;
}

void FBoardSim::Decide()
{
	bool bAnyActive = false;
	bool bAnyDocked = false;
	for (const FBotState& Bot : Bots)
	{
		if (Bot.bExited)
		{
			Result = ESimResult::Won;
			return;
		}
		bAnyActive |= Bot.IsActive();
		bAnyDocked |= Bot.bDocked;
	}
	if (!bAnyActive)
	{
		Result = ESimResult::Failed;
		FailReason = bAnyDocked ? TEXT("Your courier parked on the plate. Somebody else has to reach the exit.")
		                        : TEXT("Courier destroyed. Reality fought back.");
		return;
	}
	// The sim is deterministic, so a repeated state means an endless loop: fail right away instead of at MaxSteps.
	// While the ghost is still replaying, the world changes with time, so the step index is part of the state.
	const int32 GhostClock = (bGhostActive && StepCount < Ghost.Num()) ? StepCount : -1;
	FString Key = FString::Printf(TEXT("%d|%d|%d|%d|"), bDoorsOpen ? 1 : 0, UsedEchoes.Num(), Broken.Num(), GhostClock);
	for (const FBotState& Bot : Bots)
	{
		Key += FString::Printf(TEXT("%d,%d,%d,%d,%d,%d,%d%d%d%d;"), Bot.Pos.X, Bot.Pos.Y, Bot.Gravity.X, Bot.Gravity.Y,
			Bot.Walk.X, Bot.Walk.Y, Bot.bSmall, Bot.bCharged, Bot.bDocked, Bot.bDead);
	}
	bool bSeen = false;
	SeenStates.Add(Key, &bSeen);
	if (bSeen || StepCount >= MaxSteps)
	{
		Result = ESimResult::Failed;
		FailReason = TEXT("The courier is walking in circles.");
	}
}

ESimResult FBoardSim::RunToEnd()
{
	while (Result == ESimResult::Running)
	{
		Step();
	}
	return Result;
}

#undef LOCTEXT_NAMESPACE
