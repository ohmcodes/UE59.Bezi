#pragma once

#include "CoreMinimal.h"
#include "BoardTypes.generated.h"

/** Static terrain of a cell. Parsed from the level ASCII (see LevelLibrary.cpp for the legend). */
UENUM()
enum class ETile : uint8
{
	Empty,
	Wall,     // '#'  solid; a phase-charged bot can pass through one wall tile
	Bedrock,  // 'X'  solid; cannot be phased
	Vent,     // '%'  solid unless the bot is small
	Spikes,   // '^'  destroys the bot
	Exit,     // 'E'  goal
	Plate,    // 'H'  hold plate: the first bot that enters docks here for good and opens all doors
	Door,     // 'D'  solid until any plate holds a docked bot
	Crumble,  // '~'  solid floor that breaks once a courier steps off it
};

/** Player-placeable reality-breaking parts. */
UENUM()
enum class EPart : uint8
{
	None,
	Arrow,   // sets the bot's gravity to the arrow's direction
	Phase,   // charges the bot: the next wall it bumps into, it walks straight through
	Portal,  // placed in pairs; entering one moves the bot to its twin
	Shrink,  // toggles the bot between big and small (small fits through vents)
	Echo,    // splits the bot: a clone walks off the other way (single use per run)
	Count UMETA(Hidden)
};

struct FPlacedPart
{
	EPart Type = EPart::None;
	FIntPoint Cell = FIntPoint::ZeroValue;
	/** Arrow direction (unit grid vector, +Y is up). Ignored for other parts. */
	FIntPoint Dir = FIntPoint(0, 1);
	/** Pre-placed by the level; the player cannot move it. */
	bool bLocked = false;

	bool operator==(const FPlacedPart& O) const { return Type == O.Type && Cell == O.Cell && Dir == O.Dir && bLocked == O.bLocked; }
};

struct FLevelDef
{
	FString Id;
	FString Name;
	FString Hint;
	/** Rows top to bottom, all the same width. */
	TArray<FString> Rows;
	/** How many of each part the tray holds. Index = (int32)EPart. */
	TArray<int32> Tray;
	/** Reference solution overlay (same size as Rows, part letters on empty cells). Used by tests and "par". */
	TArray<FString> Solution;
	/** Past Self level: each run is replayed as a ghost during the next one (the ghost holds plates while it stands on them). */
	bool bPastSelf = false;
	/** Past Self levels: the machine of the run to record first (empty: no parts). The test replays it as the ghost. */
	TArray<FString> PastSolution;

	int32 Width() const { return Rows.Num() ? Rows[0].Len() : 0; }
	int32 Height() const { return Rows.Num(); }
	int32 TrayCount(EPart P) const { return Tray.IsValidIndex((int32)P) ? Tray[(int32)P] : 0; }
};

namespace BoardDirs
{
	inline const FIntPoint Up(0, 1);
	inline const FIntPoint Down(0, -1);
	inline const FIntPoint Left(-1, 0);
	inline const FIntPoint Right(1, 0);

	inline FIntPoint Neg(const FIntPoint& D) { return FIntPoint(-D.X, -D.Y); }

	/** Rotate 90 degrees clockwise (screen space, +Y up). */
	inline FIntPoint RotateCW(const FIntPoint& D) { return FIntPoint(D.Y, -D.X); }
}

namespace PartInfo
{
	FText DisplayName(EPart P);
	FText Description(EPart P);
	FLinearColor Color(EPart P);
	/** Char used in level ASCII for a part (arrows use u/d/l/r). */
	TCHAR ToChar(EPart P, const FIntPoint& Dir);
	/** Parses a part char. Returns false if C is not a part. */
	bool FromChar(TCHAR C, EPart& OutPart, FIntPoint& OutDir);
}
