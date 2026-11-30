#pragma once

#include "CoreMinimal.h"
#include "BoardTypes.h"

/** Something that happened during a sim step; the board actor turns these into sound and effects. */
enum class ESimEvent : uint8
{
	Move,
	Fall,
	Turn,
	GravityShift,
	Charged,
	Phased,
	Teleported,
	Shrunk,
	Grew,
	Cloned,
	Docked,
	DoorsOpened,
	Exited,
	Died,
	Crumbled,
	DoorsClosed,
};

struct FSimEventRecord
{
	ESimEvent Type;
	int32 BotIndex = INDEX_NONE;
	FIntPoint Cell = FIntPoint::ZeroValue;
};

struct FBotState
{
	FIntPoint Pos = FIntPoint::ZeroValue;
	FIntPoint Gravity = BoardDirs::Down;
	FIntPoint Walk = BoardDirs::Right;
	bool bSmall = false;
	bool bCharged = false;
	bool bDocked = false;
	bool bDead = false;
	bool bExited = false;
	bool bIsClone = false;

	bool IsActive() const { return !bDocked && !bDead && !bExited; }
};

enum class ESimResult : uint8 { Running, Won, Failed };

/**
 * Deterministic, actor-free puzzle simulation. One Step() advances every bot by one grid move.
 * Grid coordinates: X to the right, Y up, (0,0) bottom-left.
 *
 * Per bot, per step:
 *   1. If the cell in the gravity direction is open, fall into it.
 *   2. Else if the cell ahead (Walk) is open, walk into it.
 *   3. Else if charged and the blocker is a phaseable wall with open space behind it, pass through.
 *   4. Else turn around.
 * Entering a cell applies its tile (spikes, exit, plate) and its part (arrow, phase, portal, shrink, echo).
 * Leaving the grid destroys the bot. A crumbling floor breaks at the end of the step in which a bot stepped off it,
 * so a courier and an echo spawned on the same cell both get to leave it.
 */
class BEZI_API FBoardSim
{
public:
	static constexpr int32 MaxSteps = 400;

	bool Init(const FLevelDef& Level, const TArray<FPlacedPart>& Parts, FString* OutError = nullptr);
	void Step();
	/** Runs until the result is decided. Returns the result. */
	ESimResult RunToEnd();

	ESimResult GetResult() const { return Result; }
	const FString& GetFailReason() const { return FailReason; }
	const TArray<FBotState>& GetBots() const { return Bots; }
	const TArray<FSimEventRecord>& GetStepEvents() const { return StepEvents; }
	int32 GetStepCount() const { return StepCount; }
	bool AreDoorsOpen() const { return bDoorsOpen; }
	bool IsBroken(const FIntPoint& C) const { return Broken.Contains(C); }

	// --- Past Self: the previous run's courier replayed as a ghost.
	/** Call after Init. Trail[k] is where the ghost stands after step k (Trail[0] = start). */
	void SetGhost(const TArray<FIntPoint>& Trail);
	bool IsGhostActive() const { return bGhostActive; }
	FIntPoint GetGhostPos() const { return GhostPos; }
	/** Where the first courier stood after each step of this run (index 0 = start): the next run's ghost. */
	const TArray<FIntPoint>& GetRecordedTrail() const { return Recorded; }
	bool IsEchoUsed(int32 PartIndex) const { return UsedEchoes.Contains(PartIndex); }

	int32 GetWidth() const { return Width; }
	int32 GetHeight() const { return Height; }
	ETile GetTile(const FIntPoint& C) const;
	int32 FindPartAt(const FIntPoint& C) const;
	const TArray<FPlacedPart>& GetParts() const { return Parts; }

	/** Parses Level.Rows into tiles and start/locked parts (shared with the board actor). */
	static bool ParseLevel(const FLevelDef& Level, TArray<ETile>& OutTiles, FIntPoint& OutStart, FIntPoint& OutStartWalk,
		TArray<FPlacedPart>& OutLockedParts, FString* OutError = nullptr);
	/** Parses a solution overlay into parts (portals pair in reading order). */
	static TArray<FPlacedPart> ParseSolution(const FLevelDef& Level);

	/** Twin index of a portal part (portals pair in list order: 1st with 2nd, 3rd with 4th). INDEX_NONE if unpaired. */
	int32 FindPortalTwin(int32 PartIndex) const;

private:
	bool InBounds(const FIntPoint& C) const { return C.X >= 0 && C.Y >= 0 && C.X < Width && C.Y < Height; }
	bool IsSolidFor(const FIntPoint& C, const FBotState& Bot) const;
	void EnterCell(int32 BotIndex, bool bFromTeleport);
	void Emit(ESimEvent Type, int32 BotIndex, const FIntPoint& Cell) { StepEvents.Add({ Type, BotIndex, Cell }); }
	void UpdateDoors();
	void Decide();

	int32 Width = 0;
	int32 Height = 0;
	TArray<ETile> Tiles;
	TArray<FPlacedPart> Parts;
	TArray<FBotState> Bots;
	TArray<FBotState> PendingClones;
	TSet<int32> UsedEchoes;
	TSet<FIntPoint> OccupiedPlates;
	/** Crumbling floors that already broke this run. */
	TSet<FIntPoint> Broken;
	TArray<FIntPoint> Ghost;
	TArray<FIntPoint> Recorded;
	FIntPoint GhostPos = FIntPoint(INDEX_NONE, INDEX_NONE);
	bool bGhostActive = false;
	void AdvanceGhost();
	TSet<FString> SeenStates;
	TArray<FSimEventRecord> StepEvents;
	bool bDoorsOpen = false;
	int32 StepCount = 0;
	ESimResult Result = ESimResult::Running;
	FString FailReason;
};
