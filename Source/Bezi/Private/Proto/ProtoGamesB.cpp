// Prototypes 6-10: Frozen Moments, Heavy Light, Negative Space, Cold Fire, Anti-Mass.
#include "Proto/ProtoGame.h"

#define LOCTEXT_NAMESPACE "ProtoGamesB"

using namespace ProtoDirs;

// =====================================================================================================================
// 6. Frozen Moments: time stops inside a bubble. Freeze falling rocks in mid-air and walk on them.

class FProtoFrozenMoments : public FProtoGame
{
	struct FRock { FIntPoint Pos; bool bFrozen = false; };
	FProtoGrid G;
	FProtoWalker W;
	TArray<FRock> Rocks;
	TSet<FIntVector> Seen;
	static constexpr int32 WalkerDelay = 6;

	bool RockAt(const FIntPoint& C) const { return Rocks.ContainsByPredicate([&](const FRock& R) { return R.Pos == C; }); }

public:
	virtual FText GetName() const override { return LOCTEXT("FM_Name", "Frozen Moments"); }
	virtual FText GetRule() const override { return LOCTEXT("FM_Rule", "Time stops inside a bubble."); }
	virtual FText GetHint() const override { return LOCTEXT("FM_Hint", "Two rocks drop when you press RUN. Place time bubbles: anything entering one freezes in that moment, forever. The courier sets off a moment later."); }

	virtual void Setup() override
	{
		G.Parse({
			TEXT("............"),
			TEXT(".....vv....."),
			TEXT("............"),
			TEXT("............"),
			TEXT(".S.......E.."),
			TEXT("#####..#####"),
			TEXT("#####..#####"),
		});
		Width = G.W; Height = G.H;
		Tools = { MakeTool(LOCTEXT("FM_Bubble", "Time Bubble"), FLinearColor(0.4f, 0.95f, 1.f), 2) };
		StepSeconds = 0.22f;
		MaxSteps = 80;
	}

	virtual bool CanPlace(const FIntPoint& C, int32) const override { return G.Get(C) == TEXT('.'); }

	virtual void ApplySolution() override
	{
		Placed.Reset();
		Place(FIntPoint(5, 1), 0);
		Place(FIntPoint(6, 1), 0);
	}

	virtual void OnRun() override
	{
		W = FProtoWalker();
		W.Pos = G.Find(TEXT('S'));
		Rocks.Reset();
		for (const FIntPoint& D : G.FindAll(TEXT('v')))
		{
			FRock R;
			R.Pos = D;
			Rocks.Add(R);
		}
		Seen.Reset();
	}

	virtual void OnStep() override
	{
		// Rocks fall unless frozen in a bubble.
		Rocks.Sort([](const FRock& A, const FRock& B) { return A.Pos.Y < B.Pos.Y; });
		for (int32 i = Rocks.Num() - 1; i >= 0; --i)
		{
			FRock& R = Rocks[i];
			if (R.bFrozen) continue;
			const FIntPoint Below = R.Pos + DirDown;
			if (Below.Y < 0) { Rocks.RemoveAt(i); continue; }
			if (!W.bDead && Below == W.Pos)
			{
				W.bDead = true;
				Fail(LOCTEXT("FM_Crush", "A rock landed on the courier."));
				return;
			}
			if (G.Get(Below) == TEXT('#') || RockAt(Below)) continue;
			R.Pos = Below;
			if (Placed.Contains(R.Pos))
			{
				R.bFrozen = true;
				Sounds.Add(TEXT("phase"));
			}
		}

		if (Steps <= WalkerDelay) return;
		if (!W.Step([&](const FIntPoint& C) { return G.Get(C) == TEXT('#') || RockAt(C); }, Width, Height))
		{
			W.bDead = true;
			Fail(LOCTEXT("FM_Fell", "The courier fell into the pit."));
			return;
		}
		if (G.Get(W.Pos) == TEXT('E')) { Win(LOCTEXT("FM_Win", "Delivered across two frozen seconds.")); return; }
		bool bAgain = false;
		Seen.Add(FIntVector(W.Pos.X, W.Pos.Y, W.Dir), &bAgain);
		if (bAgain) Fail(LOCTEXT("FM_Loop", "The courier is walking in circles."));
	}

	virtual void Draw(TArray<FProtoShape>& Out, float Time) const override
	{
		DrawTerrain(Out, G);
		for (const FIntPoint& D : G.FindAll(TEXT('v')))
		{
			FProtoShape S;
			S.Mesh = EProtoMesh::Cone;
			S.Loc = FVector(D.X, -0.2f, D.Y + 0.35f);
			S.Rot = FRotator(180.f, 0.f, 0.f);
			S.Scale = FVector(0.5f, 0.5f, 0.35f);
			S.Color = FLinearColor(0.5f, 0.5f, 0.55f);
			Out.Add(S);
		}
		for (const TPair<FIntPoint, int32>& It : Placed)
		{
			Ball(Out, V(It.Key), Tools[0].Color, 0.35f + 0.05f * FMath::Sin(Time * 3.f), 1.0f, EProtoMat::Ghost, 0.f);
		}
		for (const FRock& R : Rocks)
		{
			Ball(Out, V(R.Pos), R.bFrozen ? FLinearColor(0.55f, 0.85f, 1.f) : FLinearColor(0.45f, 0.42f, 0.4f), R.bFrozen ? 0.8f : 0.f, 0.85f, EProtoMat::Solid, 0.f);
		}
		Walker(Out, W, ProtoColors::Bot);
	}
};

// =====================================================================================================================
// 7. Heavy Light: light has weight. It arcs, falls and rolls along ledges like a marble.

class FProtoHeavyLight : public FProtoGame
{
	FProtoGrid G;
	FIntPoint Head;
	TArray<FIntPoint> Beam;

	bool IsSolid(const FIntPoint& C) const { return G.Get(C) == TEXT('#') || Placed.Contains(C); }

public:
	virtual FText GetName() const override { return LOCTEXT("HL_Name", "Heavy Light"); }
	virtual FText GetRule() const override { return LOCTEXT("HL_Rule", "Light has weight. It falls."); }
	virtual FText GetHint() const override { return LOCTEXT("HL_Hint", "The beam drops as it travels and rolls along anything under it. Place glass ledges so it lands in the solar panel."); }

	virtual void Setup() override
	{
		G.Parse({
			TEXT("############"),
			TEXT("#>.........#"),
			TEXT("#..........#"),
			TEXT("#..........#"),
			TEXT("#.....###.P#"),
			TEXT("#..........#"),
			TEXT("############"),
		});
		Width = G.W; Height = G.H;
		Tools = { MakeTool(LOCTEXT("HL_Glass", "Glass Ledge"), FLinearColor(0.6f, 0.95f, 1.f), 2) };
		StepSeconds = 0.12f;
		MaxSteps = 80;
	}

	virtual bool CanPlace(const FIntPoint& C, int32) const override { return G.Get(C) == TEXT('.'); }

	virtual void ApplySolution() override
	{
		Placed.Reset();
		Place(FIntPoint(4, 2), 0);
		Place(FIntPoint(5, 2), 0);
	}

	virtual void OnRun() override
	{
		Head = G.Find(TEXT('>'));
		Beam = { Head };
	}

	virtual void OnStep() override
	{
		const FIntPoint Below = Head + DirDown;
		const FIntPoint Ahead = Head + DirRight;
		const FIntPoint Diag = Ahead + DirDown;
		FIntPoint Next = Head;
		if (!IsSolid(Below))
		{
			Next = !IsSolid(Diag) ? Diag : (!IsSolid(Ahead) ? Ahead : Below);
		}
		else if (!IsSolid(Ahead))
		{
			Next = Ahead;
		}
		else
		{
			Fail(LOCTEXT("HL_Out", "The light rolled into a wall and went out."));
			return;
		}
		Head = Next;
		Beam.Add(Head);
		if (G.Get(Head) == TEXT('P'))
		{
			Win(LOCTEXT("HL_Win", "Power on. Delivered by falling light."));
		}
	}

	virtual void Draw(TArray<FProtoShape>& Out, float Time) const override
	{
		DrawTerrain(Out, G);
		const FIntPoint Emitter = G.Find(TEXT('>'));
		Arrow(Out, V(Emitter), DirRight, ProtoColors::Gold, 2.f, 0.f);
		const FIntPoint Panel = G.Find(TEXT('P'));
		Box(Out, V(Panel), FLinearColor(0.1f, 0.2f, 0.6f), State == EProtoState::Won ? 3.f : 0.4f, 0.8f);
		Box(Out, V(Panel) + FVector2D(0.f, 0.f), ProtoColors::Target, 1.f, 0.95f, EProtoMat::Ghost, -0.3f);
		for (const TPair<FIntPoint, int32>& It : Placed) Box(Out, V(It.Key), Tools[0].Color, 0.4f, 0.92f, EProtoMat::Ghost, 0.f);
		if (State != EProtoState::Build)
		{
			for (int32 i = 1; i < Beam.Num(); ++i)
			{
				// Two dots per segment so the beam reads as a line.
				Ball(Out, V(Beam[i]), FLinearColor(1.f, 0.95f, 0.5f), 3.f, 0.3f);
				Ball(Out, (V(Beam[i]) + V(Beam[i - 1])) * 0.5f, FLinearColor(1.f, 0.95f, 0.5f), 3.f, 0.22f);
			}
			Ball(Out, V(Head), FLinearColor::White, 6.f, 0.45f + 0.05f * FMath::Sin(Time * 20.f));
		}
	}
};

// =====================================================================================================================
// 8. Negative Space: swap matter and void. Walls become air, air becomes floor.

class FProtoNegativeSpace : public FProtoGame
{
	FProtoGrid G;
	FProtoWalker W;
	TSet<FIntVector> Seen;

	bool IsSolid(const FIntPoint& C) const { return (G.Get(C) == TEXT('#')) != Placed.Contains(C); }

public:
	virtual FText GetName() const override { return LOCTEXT("NS_Name", "Negative Space"); }
	virtual FText GetRule() const override { return LOCTEXT("NS_Rule", "Matter and nothing trade places."); }
	virtual FText GetHint() const override { return LOCTEXT("NS_Hint", "Invert cells: walls turn into empty space, empty space turns into solid floor. You have three inversions."); }

	virtual void Setup() override
	{
		G.Parse({
			TEXT("############"),
			TEXT("#..........#"),
			TEXT("#S...#...E.#"),
			TEXT("######..####"),
			TEXT("######^^####"),
		});
		Width = G.W; Height = G.H;
		Tools = { MakeTool(LOCTEXT("NS_Invert", "Invert"), FLinearColor(1.f, 0.3f, 0.7f), 3) };
		StepSeconds = 0.2f;
		MaxSteps = 80;
	}

	virtual bool CanPlace(const FIntPoint& C, int32) const override
	{
		const bool bBorder = C.X == 0 || C.Y == 0 || C.X == Width - 1 || C.Y == Height - 1;
		const TCHAR Ch = G.Get(C);
		return !bBorder && (Ch == TEXT('#') || Ch == TEXT('.'));
	}

	virtual void ApplySolution() override
	{
		Placed.Reset();
		Place(FIntPoint(5, 2), 0); // the wall in the way becomes air
		Place(FIntPoint(6, 1), 0); // the pit becomes floor
		Place(FIntPoint(7, 1), 0);
	}

	virtual void OnRun() override
	{
		W = FProtoWalker();
		W.Pos = G.Find(TEXT('S'));
		Seen.Reset();
	}

	virtual void OnStep() override
	{
		if (!W.Step([&](const FIntPoint& C) { return IsSolid(C); }, Width, Height))
		{
			W.bDead = true;
			Fail(LOCTEXT("NS_Fell", "The courier fell out of the world."));
			return;
		}
		const TCHAR Ch = G.Get(W.Pos);
		if (Ch == TEXT('^')) { W.bDead = true; Fail(LOCTEXT("NS_Spikes", "Spikes. Something real got in the way.")); return; }
		if (Ch == TEXT('E')) { Win(LOCTEXT("NS_Win", "Delivered through a wall that isn't there.")); return; }
		bool bAgain = false;
		Seen.Add(FIntVector(W.Pos.X, W.Pos.Y, W.Dir), &bAgain);
		if (bAgain) Fail(LOCTEXT("NS_Loop", "The courier is walking in circles."));
	}

	virtual void Draw(TArray<FProtoShape>& Out, float Time) const override
	{
		for (int32 Y = 0; Y < Height; ++Y)
		{
			for (int32 X = 0; X < Width; ++X)
			{
				const FIntPoint C(X, Y);
				const TCHAR Ch = G.Get(C);
				const bool bInv = Placed.Contains(C);
				if (Ch == TEXT('#') && !bInv) Box(Out, V(C), ProtoColors::Wall, 0.04f, 0.96f);
				else if (Ch == TEXT('#') && bInv) Box(Out, V(C), FLinearColor(1.f, 0.3f, 0.7f), 0.25f, 0.9f, EProtoMat::Ghost, 0.f);
				else if (bInv) Box(Out, V(C), FLinearColor(0.12f, 0.0f, 0.08f), 1.2f + 0.4f * FMath::Sin(Time * 4.f + X), 0.96f);
			}
		}
		FProtoGrid Rest = G;
		for (TCHAR& Ch : Rest.Cells) if (Ch == TEXT('#')) Ch = TEXT('.');
		DrawTerrain(Out, Rest); // spikes and exit
		Walker(Out, W, ProtoColors::Bot);
	}
};

// =====================================================================================================================
// 9. Cold Fire: fire freezes. Water that touches it turns to ice.

class FProtoColdFire : public FProtoGame
{
	FProtoGrid G;
	TArray<FProtoDrop> Drops;
	int32 Emitted = 0;
	static constexpr int32 TotalDrops = 8;

	bool IsSolid(const FIntPoint& C) const
	{
		if (!G.InBounds(C)) return false; // the drain is open
		return G.Get(C) == TEXT('#') || Placed.Contains(C);
	}

public:
	virtual FText GetName() const override { return LOCTEXT("CF_Name", "Cold Fire"); }
	virtual FText GetRule() const override { return LOCTEXT("CF_Rule", "Fire freezes things."); }
	virtual FText GetHint() const override { return LOCTEXT("CF_Hint", "Water pours from above and drains away. Light cold fires: any water touching one freezes solid. Freeze ice on every green cell."); }

	virtual void Setup() override
	{
		G.Parse({
			TEXT("........."),
			TEXT("....W...."),
			TEXT("........."),
			TEXT("........."),
			TEXT("........."),
			TEXT("#..TTT..#"),
			TEXT("####.####"),
		});
		Width = G.W; Height = G.H;
		Tools = { MakeTool(LOCTEXT("CF_Fire", "Cold Fire"), FLinearColor(0.35f, 0.85f, 1.f), 3) };
		StepSeconds = 0.14f;
		MaxSteps = 200;
	}

	virtual bool CanPlace(const FIntPoint& C, int32) const override { return G.Get(C) == TEXT('.'); }

	virtual void ApplySolution() override
	{
		Placed.Reset();
		Place(FIntPoint(4, 0), 0); // plug the drain
		Place(FIntPoint(2, 1), 0);
		Place(FIntPoint(6, 1), 0);
	}

	virtual void OnRun() override
	{
		Drops.Reset();
		Emitted = 0;
	}

	virtual void OnStep() override
	{
		bool bMoved = false;
		StepDrops(Drops, DirDown, [this](const FIntPoint& C) { return IsSolid(C); }, Width, Height, bMoved);
		const FIntPoint Source = G.Find(TEXT('W'));
		const bool bSourceBlocked = Drops.ContainsByPredicate([&](const FProtoDrop& D) { return D.Pos == Source; });
		if (Steps % 2 == 1 && Emitted < TotalDrops && !bSourceBlocked)
		{
			FProtoDrop D;
			D.Pos = Source;
			D.Dir = (Emitted % 2 == 0) ? -1 : 1;
			Drops.Add(D);
			++Emitted;
			bMoved = true;
		}
		for (FProtoDrop& D : Drops)
		{
			if (D.bFrozen) continue;
			for (const FIntPoint& N : Neighbours)
			{
				if (Placed.Contains(D.Pos + N))
				{
					D.bFrozen = true;
					Sounds.Add(TEXT("shrink"));
					break;
				}
			}
		}
		bool bAll = true;
		for (const FIntPoint& T : G.FindAll(TEXT('T')))
		{
			bAll &= Drops.ContainsByPredicate([&](const FProtoDrop& D) { return D.Pos == T && D.bFrozen; });
		}
		if (bAll) Win(LOCTEXT("CF_Win", "Ice everywhere. Made with fire."));
		else if (!bMoved && (Emitted >= TotalDrops || bSourceBlocked)) Fail(LOCTEXT("CF_Fail", "The water got away before it froze in the right places."));
	}

	virtual void Draw(TArray<FProtoShape>& Out, float Time) const override
	{
		DrawTerrain(Out, G);
		for (const FIntPoint& T : G.FindAll(TEXT('T'))) Box(Out, V(T), ProtoColors::Target, 1.f, 0.85f, EProtoMat::Ghost, -0.4f);
		const FIntPoint Source = G.Find(TEXT('W'));
		Arrow(Out, V(Source), DirDown, ProtoColors::Water, 1.5f, -0.2f);
		for (const TPair<FIntPoint, int32>& It : Placed)
		{
			FProtoShape Flame;
			Flame.Mesh = EProtoMesh::Cone;
			Flame.Mat = EProtoMat::Glow;
			Flame.Loc = FVector(It.Key.X, 0.1f, It.Key.Y - 0.1f);
			Flame.Scale = FVector(0.45f, 0.45f, 0.6f + 0.08f * FMath::Sin(Time * 9.f + It.Key.X));
			Flame.Color = Tools[0].Color;
			Flame.Glow = 3.f;
			Out.Add(Flame);
			Ball(Out, V(It.Key) + FVector2D(0.f, -0.25f), FLinearColor(0.8f, 1.f, 1.f), 4.f, 0.25f);
		}
		for (const FProtoDrop& D : Drops)
		{
			if (D.bFrozen) Box(Out, V(D.Pos), ProtoColors::Ice, 0.6f, 0.94f);
			else Ball(Out, V(D.Pos), ProtoColors::Water, 1.2f, 0.7f, EProtoMat::Glow);
		}
	}
};

// =====================================================================================================================
// 10. Anti-Mass: gravity pushes. Anti-mass nodes repel the ball; place them to fly it into the ring.

class FProtoAntiMass : public FProtoGame
{
	FProtoGrid G;
	FVector2D Pos, Vel;
	TArray<FVector2D> Trail;
	static constexpr float Dt = 0.04f;
	static constexpr float Gravity = 5.f;
	static constexpr float Strength = 7.f;
	static constexpr float Range = 4.f;
	static constexpr float GoalRadius = 0.55f;

	FVector2D Launch() const { return FVector2D(G.Find(TEXT('>'))); }
	FVector2D Goal() const { return FVector2D(G.Find(TEXT('G'))); }

	/** One physics step. Returns +1 won, -1 crashed, 0 still flying. */
	int32 Integrate(FVector2D& P, FVector2D& Vl, const TArray<FVector2D>& Nodes) const
	{
		FVector2D A(0.f, -Gravity);
		for (const FVector2D& N : Nodes)
		{
			const FVector2D D = P - N;
			const float Len = D.Size();
			if (Len < Range && Len > KINDA_SMALL_NUMBER)
			{
				A += D / Len * (Strength / FMath::Max(Len * Len, 0.25f));
			}
		}
		A = A.GetClampedToMaxSize(40.f);
		Vl += A * Dt;
		P += Vl * Dt;
		const FIntPoint Cell(FMath::RoundToInt(P.X), FMath::RoundToInt(P.Y));
		if (G.Get(Cell) == TEXT('#')) return -1;
		if (FVector2D::Distance(P, Goal()) < GoalRadius) return 1;
		return 0;
	}

	bool Simulate(const TArray<FVector2D>& Nodes) const
	{
		FVector2D P = Launch(), Vl = FVector2D(3.f, 0.5f);
		for (int32 i = 0; i < MaxSteps; ++i)
		{
			const int32 R = Integrate(P, Vl, Nodes);
			if (R != 0) return R > 0;
		}
		return false;
	}

public:
	virtual FText GetName() const override { return LOCTEXT("AM_Name", "Anti-Mass"); }
	virtual FText GetRule() const override { return LOCTEXT("AM_Rule", "Gravity pushes instead of pulls."); }
	virtual FText GetHint() const override { return LOCTEXT("AM_Hint", "The launcher fires a ball that falls normally. Anti-mass nodes push it away, harder the closer it flies. Steer it into the gold ring."); }

	virtual void Setup() override
	{
		G.Parse({
			TEXT("############"),
			TEXT("#..........#"),
			TEXT("#..........#"),
			TEXT("#>.......G.#"),
			TEXT("#..........#"),
			TEXT("#..........#"),
			TEXT("#..........#"),
			TEXT("############"),
		});
		Width = G.W; Height = G.H;
		Tools = { MakeTool(LOCTEXT("AM_Node", "Anti-Mass Node"), FLinearColor(0.8f, 0.35f, 1.f), 3) };
		StepSeconds = 0.03f;
		MaxSteps = 300;
	}

	virtual bool CanPlace(const FIntPoint& C, int32) const override { return G.Get(C) == TEXT('.'); }

	virtual void ApplySolution() override
	{
		// The flight is continuous, so the reference solution is found by search (fewest nodes first).
		Placed.Reset();
		TArray<FIntPoint> Cells = G.FindAll(TEXT('.'));
		const int32 N = Cells.Num();
		for (int32 a = 0; a < N; ++a)
		{
			if (Simulate({ FVector2D(Cells[a]) })) { Place(Cells[a], 0); return; }
		}
		for (int32 a = 0; a < N; ++a)
		{
			for (int32 b = a + 1; b < N; ++b)
			{
				if (Simulate({ FVector2D(Cells[a]), FVector2D(Cells[b]) })) { Place(Cells[a], 0); Place(Cells[b], 0); return; }
			}
		}
		for (int32 a = 0; a < N; ++a)
		{
			for (int32 b = a + 1; b < N; ++b)
			{
				for (int32 c = b + 1; c < N; ++c)
				{
					if (Simulate({ FVector2D(Cells[a]), FVector2D(Cells[b]), FVector2D(Cells[c]) }))
					{
						Place(Cells[a], 0); Place(Cells[b], 0); Place(Cells[c], 0);
						return;
					}
				}
			}
		}
	}

	virtual void OnRun() override
	{
		Pos = Launch();
		Vel = FVector2D(3.f, 0.5f);
		Trail.Reset();
	}

	virtual void OnStep() override
	{
		TArray<FVector2D> Nodes;
		for (const TPair<FIntPoint, int32>& It : Placed) Nodes.Add(FVector2D(It.Key));
		const int32 R = Integrate(Pos, Vel, Nodes);
		if (Steps % 3 == 0) Trail.Add(Pos);
		if (R > 0) Win(LOCTEXT("AM_Win", "Bullseye. Pushed there by gravity."));
		else if (R < 0) Fail(LOCTEXT("AM_Crash", "The ball crashed."));
	}

	virtual void Draw(TArray<FProtoShape>& Out, float Time) const override
	{
		DrawTerrain(Out, G);
		Arrow(Out, Launch(), DirRight, FLinearColor(1.f, 0.45f, 0.1f), 2.f, 0.f);
		FProtoShape Ring;
		Ring.Mesh = EProtoMesh::Cylinder;
		Ring.Mat = EProtoMat::Glow;
		Ring.Loc = FVector(Goal().X, -0.2f, Goal().Y);
		Ring.Rot = FRotator(0.f, 0.f, 90.f);
		Ring.Scale = FVector(1.1f, 1.1f, 0.05f);
		Ring.Color = ProtoColors::Gold;
		Ring.Glow = 2.f;
		Out.Add(Ring);
		Ball(Out, Goal(), FLinearColor(0.05f, 0.03f, 0.f), 0.f, 0.75f, EProtoMat::Solid, -0.1f);
		for (const TPair<FIntPoint, int32>& It : Placed)
		{
			Ball(Out, V(It.Key), Tools[0].Color, 3.f, 0.5f);
			const float Pulse = FMath::Fmod(Time * 0.8f, 1.f);
			Ball(Out, V(It.Key), Tools[0].Color, 0.35f * (1.f - Pulse), 0.6f + Pulse * 2.5f, EProtoMat::Ghost, 0.f);
		}
		if (State != EProtoState::Build)
		{
			for (const FVector2D& T : Trail) Ball(Out, T, FLinearColor(1.f, 0.5f, 0.1f), 1.f, 0.14f, EProtoMat::Glow);
			Ball(Out, Pos, FLinearColor(1.f, 0.45f, 0.1f), 1.5f, 0.55f, EProtoMat::Solid, 0.2f);
		}
	}
};

TUniquePtr<FProtoGame> MakeProtoFrozenMoments() { return MakeUnique<FProtoFrozenMoments>(); }
TUniquePtr<FProtoGame> MakeProtoHeavyLight() { return MakeUnique<FProtoHeavyLight>(); }
TUniquePtr<FProtoGame> MakeProtoNegativeSpace() { return MakeUnique<FProtoNegativeSpace>(); }
TUniquePtr<FProtoGame> MakeProtoColdFire() { return MakeUnique<FProtoColdFire>(); }
TUniquePtr<FProtoGame> MakeProtoAntiMass() { return MakeUnique<FProtoAntiMass>(); }

#undef LOCTEXT_NAMESPACE
