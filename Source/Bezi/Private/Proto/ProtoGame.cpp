#include "Proto/ProtoGame.h"

#define LOCTEXT_NAMESPACE "ProtoGame"

// ---------------------------------------------------------------------------------------------------------------------
// Grid

void FProtoGrid::Parse(std::initializer_list<const TCHAR*> Rows)
{
	H = (int32)Rows.size();
	W = H > 0 ? FCString::Strlen(*Rows.begin()) : 0;
	Cells.Init(TEXT('.'), W * H);
	int32 Row = 0;
	for (const TCHAR* R : Rows)
	{
		const int32 Y = H - 1 - Row;
		for (int32 X = 0; X < W && R[X]; ++X)
		{
			Cells[Y * W + X] = R[X];
		}
		++Row;
	}
}

FIntPoint FProtoGrid::Find(TCHAR Ch) const
{
	for (int32 i = 0; i < Cells.Num(); ++i)
	{
		if (Cells[i] == Ch) return FIntPoint(i % W, i / W);
	}
	return FIntPoint(INDEX_NONE, INDEX_NONE);
}

TArray<FIntPoint> FProtoGrid::FindAll(TCHAR Ch) const
{
	TArray<FIntPoint> Out;
	for (int32 i = 0; i < Cells.Num(); ++i)
	{
		if (Cells[i] == Ch) Out.Add(FIntPoint(i % W, i / W));
	}
	return Out;
}

// ---------------------------------------------------------------------------------------------------------------------
// Walker

bool FProtoWalker::Step(TFunctionRef<bool(const FIntPoint&)> IsSolid, int32 Width, int32 Height)
{
	const FIntPoint Below = Pos + FIntPoint(0, -1);
	if (Below.Y < 0)
	{
		Pos = Below;
		return false;
	}
	if (!IsSolid(Below))
	{
		Pos = Below;
		return true;
	}
	const FIntPoint Ahead = Pos + FIntPoint(Dir, 0);
	const bool bBlocked = Ahead.X < 0 || Ahead.X >= Width || IsSolid(Ahead);
	if (!bBlocked)
	{
		Pos = Ahead;
	}
	else
	{
		Dir = -Dir;
	}
	return true;
}

// ---------------------------------------------------------------------------------------------------------------------
// Game base

bool FProtoGame::Click(const FIntPoint& Cell, bool bRight)
{
	if (State != EProtoState::Build || !InBounds(Cell)) return false;
	if (Placed.Contains(Cell))
	{
		Placed.Remove(Cell);
		Sounds.Add(TEXT("click"));
		return true;
	}
	if (bRight || !Tools.IsValidIndex(SelectedTool)) return false;
	if (Remaining(SelectedTool) <= 0 || !CanPlace(Cell, SelectedTool)) return false;
	Placed.Add(Cell, SelectedTool);
	Sounds.Add(TEXT("place"));
	return true;
}

int32 FProtoGame::CountUsed(int32 Tool) const
{
	int32 N = 0;
	for (const TPair<FIntPoint, int32>& It : Placed)
	{
		if (It.Value == Tool) ++N;
	}
	return N;
}

void FProtoGame::Run()
{
	State = EProtoState::Running;
	Steps = 0;
	Message = FText::GetEmpty();
	OnRun();
	Sounds.Add(TEXT("run"));
}

void FProtoGame::Stop()
{
	State = EProtoState::Build;
	Steps = 0;
	Message = FText::GetEmpty();
	OnRun(); // resets the dynamic state so the build view shows the start
	State = EProtoState::Build;
}

void FProtoGame::Tick()
{
	if (State != EProtoState::Running) return;
	++Steps;
	OnStep();
	if (State == EProtoState::Running && Steps >= MaxSteps)
	{
		Fail(LOCTEXT("Timeout", "Nothing more happens. Rebuild and try again."));
	}
}

EProtoState FProtoGame::RunToEnd()
{
	Run();
	while (State == EProtoState::Running)
	{
		Tick();
	}
	return State;
}

void FProtoGame::Win(const FText& Why)
{
	if (State != EProtoState::Running) return;
	State = EProtoState::Won;
	Message = Why;
	Sounds.Add(TEXT("win"));
}

void FProtoGame::Fail(const FText& Why)
{
	if (State != EProtoState::Running) return;
	State = EProtoState::Failed;
	Message = Why;
	Sounds.Add(TEXT("fail"));
}

void FProtoGame::StepDrops(TArray<FProtoDrop>& Drops, const FIntPoint& Gravity, TFunctionRef<bool(const FIntPoint&)> IsSolid,
	int32 Width, int32 Height, bool& bOutMoved)
{
	bOutMoved = false;
	auto Inside = [Width, Height](const FIntPoint& C) { return C.X >= 0 && C.Y >= 0 && C.X < Width && C.Y < Height; };
	TSet<FIntPoint> Occupied;
	for (const FProtoDrop& D : Drops) Occupied.Add(D.Pos);

	// Drops furthest along gravity move first so columns flow instead of jamming.
	Drops.Sort([&Gravity](const FProtoDrop& A, const FProtoDrop& B)
	{
		return (A.Pos.X * Gravity.X + A.Pos.Y * Gravity.Y) > (B.Pos.X * Gravity.X + B.Pos.Y * Gravity.Y);
	});

	for (int32 i = 0; i < Drops.Num(); ++i)
	{
		FProtoDrop& D = Drops[i];
		if (D.bFrozen) continue;
		const FIntPoint Fall = D.Pos + Gravity;
		if (!Inside(Fall))
		{
			if (IsSolid(Fall)) continue; // a closed border holds the drop
			Occupied.Remove(D.Pos);
			D.Pos = FIntPoint(INDEX_NONE, INDEX_NONE); // lost; removed below
			bOutMoved = true;
			continue;
		}
		if (!IsSolid(Fall) && !Occupied.Contains(Fall))
		{
			Occupied.Remove(D.Pos);
			D.Pos = Fall;
			Occupied.Add(Fall);
			D.Dir = D.Dir == 0 ? 1 : D.Dir; // a falling drop may spread again
			D.Flips = 0;
			bOutMoved = true;
			continue;
		}
		if (D.Dir == 0) continue; // settled
		const FIntPoint Side(Gravity.Y != 0 ? 1 : 0, Gravity.X != 0 ? 1 : 0);
		bool bMovedSide = false;
		for (int32 Try = 0; Try < 2 && !bMovedSide; ++Try)
		{
			const FIntPoint To = D.Pos + Side * D.Dir;
			if (Inside(To) && !IsSolid(To) && !Occupied.Contains(To))
			{
				Occupied.Remove(D.Pos);
				D.Pos = To;
				Occupied.Add(To);
				bMovedSide = true;
				bOutMoved = true;
			}
			else
			{
				D.Dir = -D.Dir;
				if (Try == 1 || ++D.Flips >= 3) { D.Dir = 0; break; } // boxed in, or sloshed enough: settle
			}
		}
	}
	Drops.RemoveAll([](const FProtoDrop& D) { return D.Pos.X == INDEX_NONE; });
}

// ---------------------------------------------------------------------------------------------------------------------
// Draw helpers

void FProtoGame::Box(TArray<FProtoShape>& Out, const FVector2D& P, const FLinearColor& Col, float Glow, float Size, EProtoMat Mat, float Depth)
{
	FProtoShape S;
	S.Mesh = EProtoMesh::Cube;
	S.Mat = Mat;
	S.Loc = FVector(P.X, Depth, P.Y);
	S.Scale = FVector(Size);
	S.Color = Col;
	S.Glow = Glow;
	Out.Add(S);
}

void FProtoGame::Ball(TArray<FProtoShape>& Out, const FVector2D& P, const FLinearColor& Col, float Glow, float Size, EProtoMat Mat, float Depth)
{
	FProtoShape S;
	S.Mesh = EProtoMesh::Sphere;
	S.Mat = Mat;
	S.Loc = FVector(P.X, Depth, P.Y);
	S.Scale = FVector(Size);
	S.Color = Col;
	S.Glow = Glow;
	Out.Add(S);
}

void FProtoGame::Arrow(TArray<FProtoShape>& Out, const FVector2D& P, const FIntPoint& Dir, const FLinearColor& Col, float Glow, float Depth)
{
	const FVector D(Dir.X, 0.f, Dir.Y);
	const FRotator Rot = FRotationMatrix::MakeFromZ(D).Rotator();
	FProtoShape Shaft;
	Shaft.Mesh = EProtoMesh::Cylinder;
	Shaft.Mat = EProtoMat::Glow;
	Shaft.Loc = FVector(P.X, Depth, P.Y) - D * 0.1f;
	Shaft.Rot = Rot;
	Shaft.Scale = FVector(0.14f, 0.14f, 0.45f);
	Shaft.Color = Col;
	Shaft.Glow = Glow;
	Out.Add(Shaft);
	FProtoShape Head = Shaft;
	Head.Mesh = EProtoMesh::Cone;
	Head.Loc = FVector(P.X, Depth, P.Y) + D * 0.22f;
	Head.Scale = FVector(0.42f, 0.42f, 0.32f);
	Out.Add(Head);
}

void FProtoGame::Walker(TArray<FProtoShape>& Out, const FProtoWalker& W, const FLinearColor& Col)
{
	if (W.bDead) return;
	Box(Out, V(W.Pos) + FVector2D(0.f, -0.12f), Col, 0.3f, 0.62f, EProtoMat::Solid, 0.1f);
	Box(Out, V(W.Pos) + FVector2D(0.18f * W.Dir, 0.f), FLinearColor(0.6f, 1.f, 1.f), 3.f, 0.16f, EProtoMat::Glow, 0.45f);
}

void FProtoGame::DrawTerrain(TArray<FProtoShape>& Out, const FProtoGrid& G)
{
	for (int32 Y = 0; Y < G.H; ++Y)
	{
		for (int32 X = 0; X < G.W; ++X)
		{
			const FIntPoint C(X, Y);
			switch (G.Get(C))
			{
			case TEXT('#'): Box(Out, V(C), ProtoColors::Wall, 0.04f, 0.96f); break;
			case TEXT('X'): Box(Out, V(C), ProtoColors::Rock, 0.05f, 0.96f); break;
			case TEXT('^'):
			{
				for (int32 k = -1; k <= 1; ++k)
				{
					FProtoShape S;
					S.Mesh = EProtoMesh::Cone;
					S.Loc = FVector(X + k * 0.3f, 0.f, Y - 0.25f);
					S.Scale = FVector(0.28f, 0.28f, 0.5f);
					S.Color = ProtoColors::Spike;
					S.Glow = 1.5f;
					Out.Add(S);
				}
				break;
			}
			case TEXT('E'):
				Box(Out, V(C), ProtoColors::Exit, 1.5f, 0.9f, EProtoMat::Ghost, -0.3f);
				Ball(Out, V(C), ProtoColors::Exit, 3.f, 0.35f);
				break;
			default:
				break;
			}
		}
	}
}

// ---------------------------------------------------------------------------------------------------------------------
// Library

TUniquePtr<FProtoGame> MakeProtoGravityPainter();
TUniquePtr<FProtoGame> MakeProtoRisingRain();
TUniquePtr<FProtoGame> MakeProtoSolidShadows();
TUniquePtr<FProtoGame> MakeProtoParadoxGears();
TUniquePtr<FProtoGame> MakeProtoFallingUp();
TUniquePtr<FProtoGame> MakeProtoFrozenMoments();
TUniquePtr<FProtoGame> MakeProtoHeavyLight();
TUniquePtr<FProtoGame> MakeProtoNegativeSpace();
TUniquePtr<FProtoGame> MakeProtoColdFire();
TUniquePtr<FProtoGame> MakeProtoAntiMass();

int32 ProtoLibrary::Num()
{
	return 10;
}

TUniquePtr<FProtoGame> ProtoLibrary::Create(int32 Index)
{
	TUniquePtr<FProtoGame> G;
	switch (Index)
	{
	case 0: G = MakeProtoGravityPainter(); break;
	case 1: G = MakeProtoRisingRain(); break;
	case 2: G = MakeProtoSolidShadows(); break;
	case 3: G = MakeProtoParadoxGears(); break;
	case 4: G = MakeProtoFallingUp(); break;
	case 5: G = MakeProtoFrozenMoments(); break;
	case 6: G = MakeProtoHeavyLight(); break;
	case 7: G = MakeProtoNegativeSpace(); break;
	case 8: G = MakeProtoColdFire(); break;
	case 9: G = MakeProtoAntiMass(); break;
	default: return nullptr;
	}
	G->Setup();
	G->Stop(); // initialise the dynamic state for the build view
	return G;
}

#undef LOCTEXT_NAMESPACE
