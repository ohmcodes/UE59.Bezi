#pragma once

#include "CoreMinimal.h"

/**
 * Prototype lab: 10 small standalone games, each breaking one rule of reality (UNREAL) with something the player builds
 * (BLUEPRINT). Every prototype is a pure C++ grid game (no actors) so automation tests can prove it is solvable.
 * AProtoBoard renders whatever a game's Draw() returns and forwards clicks; the player controller and HUD drive it.
 *
 * Grid coordinates: X right, Y up, (0,0) bottom-left. Levels are ASCII rows written top to bottom.
 */

enum class EProtoMesh : uint8 { Cube, Sphere, Cylinder, Cone };
enum class EProtoMat : uint8 { Solid, Glow, Ghost };
enum class EProtoState : uint8 { Build, Running, Won, Failed };

/** One primitive to draw. Loc is in cell units: X = cell x, Z = cell y, Y = depth (+ toward the camera). */
struct FProtoShape
{
	EProtoMesh Mesh = EProtoMesh::Cube;
	EProtoMat Mat = EProtoMat::Solid;
	FVector Loc = FVector::ZeroVector;
	FRotator Rot = FRotator::ZeroRotator;
	FVector Scale = FVector(0.92f);
	FLinearColor Color = FLinearColor::White;
	/** Emissive strength for Solid/Glow, opacity for Ghost. */
	float Glow = 0.f;
};

struct FProtoTool
{
	FText Name;
	FLinearColor Color = FLinearColor::White;
	int32 Limit = 0;
};

/** ASCII grid with Y-up access. Out-of-bounds reads return OutsideChar. */
struct FProtoGrid
{
	int32 W = 0;
	int32 H = 0;
	TArray<TCHAR> Cells;
	TCHAR OutsideChar = TEXT('#');

	void Parse(std::initializer_list<const TCHAR*> Rows);
	bool InBounds(const FIntPoint& C) const { return C.X >= 0 && C.Y >= 0 && C.X < W && C.Y < H; }
	TCHAR Get(const FIntPoint& C) const { return InBounds(C) ? Cells[C.Y * W + C.X] : OutsideChar; }
	void Set(const FIntPoint& C, TCHAR V) { if (InBounds(C)) Cells[C.Y * W + C.X] = V; }
	/** First cell holding Ch (INDEX_NONE point if none). */
	FIntPoint Find(TCHAR Ch) const;
	TArray<FIntPoint> FindAll(TCHAR Ch) const;
};

/** Auto-walking courier shared by several prototypes: fall, else walk, else turn around. */
struct FProtoWalker
{
	FIntPoint Pos = FIntPoint::ZeroValue;
	int32 Dir = 1;
	bool bDead = false;
	bool bDone = false;
	/** Advances one move. IsSolid decides what blocks. Returns false if the walker fell off the board. */
	bool Step(TFunctionRef<bool(const FIntPoint&)> IsSolid, int32 Width, int32 Height);
};

/** A water drop for the falling-liquid prototypes. */
struct FProtoDrop
{
	FIntPoint Pos = FIntPoint::ZeroValue;
	int32 Dir = -1;
	int32 Flips = 0;
	bool bFrozen = false;
};

class BEZI_API FProtoGame
{
public:
	virtual ~FProtoGame() = default;

	virtual FText GetName() const = 0;
	/** The rule of reality this prototype breaks (one line). */
	virtual FText GetRule() const = 0;
	/** What to build (one or two lines). */
	virtual FText GetHint() const = 0;

	/** Builds the level. Called once after construction. */
	virtual void Setup() = 0;

	// --- Build mode (default: each tool places one item on a cell; click a placed item to remove it)
	virtual bool Click(const FIntPoint& Cell, bool bRight);
	virtual bool CanPlace(const FIntPoint& Cell, int32 Tool) const = 0;
	int32 CountUsed(int32 Tool) const;
	int32 Remaining(int32 Tool) const { return Tools.IsValidIndex(Tool) ? Tools[Tool].Limit - CountUsed(Tool) : 0; }
	void ClearBuild() { if (State == EProtoState::Build) Placed.Reset(); }
	/** Places an item without checks (demo capture replays a solution one part at a time). */
	void PlaceForDemo(const FIntPoint& Cell, int32 Tool) { Placed.Add(Cell, Tool); Sounds.Add(TEXT("place")); }
	const TMap<FIntPoint, int32>& GetPlaced() const { return Placed; }
	/** Places the reference solution (used by the automation test and the screenshot tour). */
	virtual void ApplySolution() = 0;

	// --- Run
	void Run();
	void Stop();
	/** One simulation step. */
	void Tick();
	/** Run() then Tick() until decided. Returns the final state. */
	EProtoState RunToEnd();

	EProtoState GetState() const { return State; }
	const FText& GetMessage() const { return Message; }
	int32 GetSteps() const { return Steps; }

	virtual void Draw(TArray<FProtoShape>& Out, float Time) const = 0;

	int32 Width = 10;
	int32 Height = 6;
	TArray<FProtoTool> Tools;
	int32 SelectedTool = 0;
	float StepSeconds = 0.18f;
	int32 MaxSteps = 200;
	/** Sound keys requested since the board last looked ("place", "flip", ...). */
	TArray<FName> Sounds;

	bool InBounds(const FIntPoint& C) const { return C.X >= 0 && C.Y >= 0 && C.X < Width && C.Y < Height; }

protected:
	virtual void OnRun() = 0;
	virtual void OnStep() = 0;
	void Win(const FText& Why);
	void Fail(const FText& Why);
	void Place(const FIntPoint& Cell, int32 Tool) { Placed.Add(Cell, Tool); }
	int32 ToolAt(const FIntPoint& Cell) const { const int32* T = Placed.Find(Cell); return T ? *T : INDEX_NONE; }

	/** Moves drops one cell along Gravity, else sideways (keeping their direction), freezing nothing. Lost drops are removed. */
	static void StepDrops(TArray<FProtoDrop>& Drops, const FIntPoint& Gravity, TFunctionRef<bool(const FIntPoint&)> IsSolid,
		int32 Width, int32 Height, bool& bOutMoved);

	// Draw helpers.
	static void Box(TArray<FProtoShape>& Out, const FVector2D& P, const FLinearColor& Col, float Glow = 0.f, float Size = 0.92f,
		EProtoMat Mat = EProtoMat::Solid, float Depth = 0.f);
	static void Ball(TArray<FProtoShape>& Out, const FVector2D& P, const FLinearColor& Col, float Glow = 1.f, float Size = 0.6f,
		EProtoMat Mat = EProtoMat::Glow, float Depth = 0.1f);
	static void Arrow(TArray<FProtoShape>& Out, const FVector2D& P, const FIntPoint& Dir, const FLinearColor& Col, float Glow = 2.f, float Depth = 0.15f);
	/** Courier figure, same palette as the main game. */
	static void Walker(TArray<FProtoShape>& Out, const FProtoWalker& W, const FLinearColor& Col);
	/** Draws every '#' as a wall block, 'X' as bedrock, '^' as spikes and 'E' as an exit. */
	static void DrawTerrain(TArray<FProtoShape>& Out, const FProtoGrid& G);
	static FVector2D V(const FIntPoint& C) { return FVector2D(C.X, C.Y); }

	EProtoState State = EProtoState::Build;
	FText Message;
	int32 Steps = 0;
	TMap<FIntPoint, int32> Placed;
};

namespace ProtoDirs
{
	inline const FIntPoint DirUp(0, 1);
	inline const FIntPoint DirDown(0, -1);
	inline const FIntPoint DirLeft(-1, 0);
	inline const FIntPoint DirRight(1, 0);
	inline const FIntPoint Neighbours[4] = { FIntPoint(0, 1), FIntPoint(0, -1), FIntPoint(-1, 0), FIntPoint(1, 0) };

	inline FProtoTool MakeTool(const FText& Name, const FLinearColor& Color, int32 Limit)
	{
		FProtoTool T;
		T.Name = Name;
		T.Color = Color;
		T.Limit = Limit;
		return T;
	}
}

namespace ProtoColors
{
	inline const FLinearColor Wall(0.42f, 0.55f, 0.85f);
	inline const FLinearColor Rock(0.08f, 0.1f, 0.2f);
	inline const FLinearColor Spike(1.0f, 0.12f, 0.08f);
	inline const FLinearColor Exit(0.2f, 1.0f, 0.35f);
	inline const FLinearColor Bot(1.0f, 0.4f, 0.04f);
	inline const FLinearColor Water(0.2f, 0.55f, 1.0f);
	inline const FLinearColor Ice(0.75f, 0.95f, 1.0f);
	inline const FLinearColor Gold(1.0f, 0.82f, 0.15f);
	inline const FLinearColor Target(0.3f, 1.0f, 0.6f);
}

namespace ProtoLibrary
{
	int32 Num();
	TUniquePtr<FProtoGame> Create(int32 Index);
}
