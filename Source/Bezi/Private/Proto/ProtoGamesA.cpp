// Prototypes 1-5: Gravity Painter, Rising Rain, Solid Shadows, Paradox Gears, Falling Up.
#include "Proto/ProtoGame.h"

#define LOCTEXT_NAMESPACE "ProtoGamesA"

using namespace ProtoDirs;

// =====================================================================================================================
// 1. Gravity Painter: gravity is a paint. Paint arrows on cells; a ball that enters a painted cell now falls that way.

class FProtoGravityPainter : public FProtoGame
{
	FProtoGrid G;
	FIntPoint BallPos, Grav;
	TArray<FIntPoint> Trail;
	TSet<FIntVector4> Seen;

	static FIntPoint ToolDir(int32 Tool) { return Tool == 0 ? DirUp : Tool == 1 ? DirRight : Tool == 2 ? DirLeft : DirDown; }

public:
	virtual FText GetName() const override { return LOCTEXT("GP_Name", "Gravity Painter"); }
	virtual FText GetRule() const override { return LOCTEXT("GP_Rule", "Gravity is a paint. Down is whatever you paint it."); }
	virtual FText GetHint() const override { return LOCTEXT("GP_Hint", "Paint gravity on cells. A ball entering a painted cell falls that way from then on. Guide it to the gold ring."); }

	virtual void Setup() override
	{
		G.Parse({
			TEXT("###########"),
			TEXT("#B...#..G.#"),
			TEXT("#....#....#"),
			TEXT("#....#....#"),
			TEXT("#.........#"),
			TEXT("###########"),
		});
		Width = G.W; Height = G.H;
		Tools = {
			MakeTool(LOCTEXT("GP_Up", "Paint UP"), FLinearColor(1.f, 0.62f, 0.1f), 1),
			MakeTool(LOCTEXT("GP_Right", "Paint RIGHT"), FLinearColor(1.f, 0.62f, 0.1f), 1),
			MakeTool(LOCTEXT("GP_Left", "Paint LEFT"), FLinearColor(1.f, 0.62f, 0.1f), 1),
		};
		StepSeconds = 0.14f;
		MaxSteps = 120;
	}

	virtual bool CanPlace(const FIntPoint& C, int32 Tool) const override { return G.Get(C) == TEXT('.'); }

	virtual void ApplySolution() override
	{
		Placed.Reset();
		Place(FIntPoint(1, 1), 1); // land, then roll right
		Place(FIntPoint(8, 1), 0); // then fall up the far shaft into the ring
	}

	virtual void OnRun() override
	{
		BallPos = G.Find(TEXT('B'));
		Grav = DirDown;
		Trail.Reset();
		Seen.Reset();
	}

	virtual void OnStep() override
	{
		const FIntPoint Next = BallPos + Grav;
		if (G.Get(Next) == TEXT('#'))
		{
			Fail(LOCTEXT("GP_Rest", "The ball came to rest. Gravity needs another coat of paint."));
			return;
		}
		Trail.Add(BallPos);
		BallPos = Next;
		if (G.Get(BallPos) == TEXT('G'))
		{
			Win(LOCTEXT("GP_Win", "Delivered by custom gravity."));
			return;
		}
		const int32 Tool = ToolAt(BallPos);
		if (Tool != INDEX_NONE && ToolDir(Tool) != Grav)
		{
			Grav = ToolDir(Tool);
			Sounds.Add(TEXT("flip"));
		}
		bool bAgain = false;
		Seen.Add(FIntVector4(BallPos.X, BallPos.Y, Grav.X, Grav.Y), &bAgain);
		if (bAgain) Fail(LOCTEXT("GP_Loop", "The ball is bouncing between paints forever."));
	}

	virtual void Draw(TArray<FProtoShape>& Out, float Time) const override
	{
		DrawTerrain(Out, G);
		const FIntPoint Goal = G.Find(TEXT('G'));
		Box(Out, V(Goal), ProtoColors::Gold, 1.2f, 0.85f, EProtoMat::Ghost, -0.3f);
		Ball(Out, V(Goal), ProtoColors::Gold, 3.f, 0.3f + 0.04f * FMath::Sin(Time * 4.f));
		for (const TPair<FIntPoint, int32>& It : Placed)
		{
			Box(Out, V(It.Key), Tools[It.Value].Color, 0.5f, 0.88f, EProtoMat::Ghost, -0.4f);
			Arrow(Out, V(It.Key), ToolDir(It.Value), Tools[It.Value].Color);
		}
		for (const FIntPoint& T : Trail) Ball(Out, V(T), FLinearColor(1.f, 0.5f, 0.1f), 1.f, 0.15f, EProtoMat::Ghost);
		Ball(Out, V(BallPos), FLinearColor(1.f, 0.45f, 0.1f), 1.5f, 0.6f, EProtoMat::Solid, 0.2f);
	}
};

// =====================================================================================================================
// 2. Rising Rain: rain falls up. Build walls to trap it in the ceiling basin.

class FProtoRisingRain : public FProtoGame
{
	FProtoGrid G;
	TArray<FProtoDrop> Drops;
	int32 Emitted = 0;
	static constexpr int32 TotalDrops = 14;

	bool IsSolid(const FIntPoint& C) const
	{
		if (!G.InBounds(C)) return false; // the sky is open
		return G.Get(C) == TEXT('#') || Placed.Contains(C);
	}

public:
	virtual FText GetName() const override { return LOCTEXT("RR_Name", "Rising Rain"); }
	virtual FText GetRule() const override { return LOCTEXT("RR_Rule", "Rain falls up."); }
	virtual FText GetHint() const override { return LOCTEXT("RR_Hint", "The spring pours water that falls toward the sky. Build walls so it fills the green basin before it escapes through the roof."); }

	virtual void Setup() override
	{
		G.Parse({
			TEXT("#######..###"),
			TEXT("#TTT.......#"),
			TEXT("#..........#"),
			TEXT("#..........#"),
			TEXT("#..........#"),
			TEXT("#..........#"),
			TEXT("#......W...#"),
			TEXT("############"),
		});
		Width = G.W; Height = G.H;
		Tools = { MakeTool(LOCTEXT("RR_Wall", "Wall"), FLinearColor(0.7f, 0.8f, 1.f), 2) };
		StepSeconds = 0.12f;
		MaxSteps = 300;
	}

	virtual bool CanPlace(const FIntPoint& C, int32) const override { return G.Get(C) == TEXT('.'); }

	virtual void ApplySolution() override
	{
		Placed.Reset();
		Place(FIntPoint(7, 6), 0); // cap the roof hole above the spring's column
	}

	virtual void OnRun() override
	{
		Drops.Reset();
		Emitted = 0;
	}

	virtual void OnStep() override
	{
		bool bMoved = false;
		StepDrops(Drops, DirUp, [this](const FIntPoint& C) { return IsSolid(C); }, Width, Height, bMoved);
		const FIntPoint Spring = G.Find(TEXT('W'));
		const bool bSpringBlocked = Drops.ContainsByPredicate([&](const FProtoDrop& D) { return D.Pos == Spring; });
		if (Steps % 2 == 1 && Emitted < TotalDrops && !bSpringBlocked)
		{
			FProtoDrop D;
			D.Pos = Spring;
			D.Dir = (Emitted % 2 == 0) ? -1 : 1;
			Drops.Add(D);
			++Emitted;
			bMoved = true;
		}
		bool bAllFull = true;
		for (const FIntPoint& T : G.FindAll(TEXT('T')))
		{
			bAllFull &= Drops.ContainsByPredicate([&](const FProtoDrop& D) { return D.Pos == T; });
		}
		if (bAllFull)
		{
			Win(LOCTEXT("RR_Win", "The basin is full. Of upward water."));
		}
		else if (!bMoved && (Emitted >= TotalDrops || bSpringBlocked))
		{
			Fail(LOCTEXT("RR_Fail", "The rain escaped into the sky."));
		}
	}

	virtual void Draw(TArray<FProtoShape>& Out, float Time) const override
	{
		DrawTerrain(Out, G);
		for (const FIntPoint& T : G.FindAll(TEXT('T'))) Box(Out, V(T), ProtoColors::Target, 1.f, 0.85f, EProtoMat::Ghost, -0.4f);
		const FIntPoint Spring = G.Find(TEXT('W'));
		Box(Out, V(Spring), ProtoColors::Water, 1.5f, 0.8f, EProtoMat::Ghost, -0.3f);
		Arrow(Out, V(Spring), DirUp, ProtoColors::Water, 1.5f, -0.2f);
		for (const TPair<FIntPoint, int32>& It : Placed) Box(Out, V(It.Key), Tools[0].Color, 0.3f, 0.94f);
		for (const FProtoDrop& D : Drops) Ball(Out, V(D.Pos), ProtoColors::Water, 1.2f, 0.7f, EProtoMat::Glow);
	}
};

// =====================================================================================================================
// 3. Solid Shadows: shadows are solid. Place a lamp so a pillar's shadow becomes a bridge.

class FProtoSolidShadows : public FProtoGame
{
	FProtoGrid G;
	FProtoWalker W;
	TSet<FIntVector> Seen;
	static constexpr int32 ShadowLength = 5;

	bool IsOpaque(const FIntPoint& C) const
	{
		const TCHAR Ch = G.Get(C);
		return Ch == TEXT('#') || Ch == TEXT('P') || Ch == TEXT('X') || Placed.Contains(C);
	}

	TSet<FIntPoint> Shadows() const
	{
		TSet<FIntPoint> Out;
		for (const TPair<FIntPoint, int32>& Lamp : Placed)
		{
			for (const FIntPoint& D : Neighbours)
			{
				FIntPoint C = Lamp.Key + D;
				while (G.InBounds(C) && !IsOpaque(C)) C += D;
				if (!G.InBounds(C)) continue;
				C += D; // behind the first thing the light hits
				for (int32 i = 0; i < ShadowLength && G.InBounds(C) && !IsOpaque(C); ++i, C += D)
				{
					if (G.Get(C) == TEXT('.')) Out.Add(C);
				}
			}
		}
		return Out;
	}

public:
	virtual FText GetName() const override { return LOCTEXT("SS_Name", "Solid Shadows"); }
	virtual FText GetRule() const override { return LOCTEXT("SS_Rule", "Shadows are solid. You can walk on darkness."); }
	virtual FText GetHint() const override { return LOCTEXT("SS_Hint", "Place a lamp. Anything it lights casts a solid shadow up to 5 cells long. Give the courier a bridge across the spikes."); }

	virtual void Setup() override
	{
		G.Parse({
			TEXT("............"),
			TEXT("............"),
			TEXT("............"),
			TEXT(".S........E."),
			TEXT("###.P.....##"),
			TEXT("##^^^^^^^^##"),
		});
		Width = G.W; Height = G.H;
		Tools = { MakeTool(LOCTEXT("SS_Lamp", "Lamp"), ProtoColors::Gold, 1) };
		StepSeconds = 0.2f;
		MaxSteps = 80;
	}

	virtual bool CanPlace(const FIntPoint& C, int32) const override { return G.Get(C) == TEXT('.'); }

	virtual void ApplySolution() override
	{
		Placed.Reset();
		Place(FIntPoint(3, 1), 0); // in the gap left of the pillar: its shadow spans the pit
	}

	virtual void OnRun() override
	{
		W = FProtoWalker();
		W.Pos = G.Find(TEXT('S'));
		Seen.Reset();
	}

	virtual void OnStep() override
	{
		const TSet<FIntPoint> Dark = Shadows();
		if (!W.Step([&](const FIntPoint& C) { return IsOpaque(C) || Dark.Contains(C); }, Width, Height))
		{
			W.bDead = true;
			Fail(LOCTEXT("SS_Fell", "The courier fell into the light."));
			return;
		}
		const TCHAR Ch = G.Get(W.Pos);
		if (Ch == TEXT('^')) { W.bDead = true; Fail(LOCTEXT("SS_Spikes", "Spikes. The darkness didn't reach far enough.")); return; }
		if (Ch == TEXT('E')) { Win(LOCTEXT("SS_Win", "Delivered across a bridge of shadow.")); return; }
		bool bAgain = false;
		Seen.Add(FIntVector(W.Pos.X, W.Pos.Y, W.Dir), &bAgain);
		if (bAgain) Fail(LOCTEXT("SS_Loop", "The courier is walking in circles."));
	}

	virtual void Draw(TArray<FProtoShape>& Out, float Time) const override
	{
		DrawTerrain(Out, G);
		for (const FIntPoint& P : G.FindAll(TEXT('P'))) Box(Out, V(P), FLinearColor(0.8f, 0.8f, 0.85f), 0.1f, 0.8f);
		for (const FIntPoint& S : Shadows()) Box(Out, V(S), FLinearColor(0.05f, 0.0f, 0.12f), 0.2f, 0.94f);
		for (const TPair<FIntPoint, int32>& It : Placed)
		{
			Box(Out, V(It.Key), FLinearColor(0.3f, 0.25f, 0.1f), 0.2f, 0.9f);
			Ball(Out, V(It.Key), ProtoColors::Gold, 4.f + FMath::Sin(Time * 6.f), 0.45f, EProtoMat::Glow, 0.4f);
		}
		Walker(Out, W, ProtoColors::Bot);
	}
};

// =====================================================================================================================
// 4. Paradox Gears: a paradox gear spins both ways at once, so whatever it drives may turn either way.

class FProtoParadoxGears : public FProtoGame
{
	FProtoGrid G;
	TMap<FIntPoint, int32> Spin; // +1 clockwise, -1 counter-clockwise, 0 unpowered/both
	TSet<FIntPoint> PoweredParadox;
	FText Verdict;
	bool bVerdictWin = false;
	static constexpr int32 RequiredOutput = -1;

	bool IsNormalGear(const FIntPoint& C) const
	{
		const TCHAR Ch = G.Get(C);
		return Ch == TEXT('M') || Ch == TEXT('O') || ToolAt(C) == 0;
	}

	void Solve()
	{
		Spin.Reset();
		PoweredParadox.Reset();
		const FIntPoint Motor = G.Find(TEXT('M'));
		const FIntPoint Output = G.Find(TEXT('O'));
		bool bJam = false;

		// Flood one train of normal gears from Root. bFree: its direction can be chosen (driven through a paradox gear).
		auto Flood = [&](const FIntPoint& Root, int32 RootSpin)
		{
			TArray<FIntPoint> Queue = { Root };
			Spin.Add(Root, RootSpin);
			for (int32 i = 0; i < Queue.Num(); ++i)
			{
				const FIntPoint C = Queue[i];
				for (const FIntPoint& D : Neighbours)
				{
					const FIntPoint N = C + D;
					if (!IsNormalGear(N)) continue;
					const int32 Want = -Spin[C];
					if (const int32* Have = Spin.Find(N))
					{
						if (*Have != Want) bJam = true;
						continue;
					}
					Spin.Add(N, Want);
					Queue.Add(N);
				}
			}
			return Queue;
		};

		Flood(Motor, 1);
		// Paradox gears touching a powered train power the trains they touch, in whichever direction is needed.
		bool bChanged = true;
		while (bChanged)
		{
			bChanged = false;
			for (const TPair<FIntPoint, int32>& It : Placed)
			{
				if (It.Value != 1 || PoweredParadox.Contains(It.Key)) continue;
				bool bPowered = false;
				for (const FIntPoint& D : Neighbours)
				{
					bPowered |= Spin.Contains(It.Key + D) || PoweredParadox.Contains(It.Key + D);
				}
				if (!bPowered) continue;
				PoweredParadox.Add(It.Key);
				bChanged = true;
				for (const FIntPoint& D : Neighbours)
				{
					const FIntPoint N = It.Key + D;
					if (IsNormalGear(N) && !Spin.Contains(N))
					{
						// Pick the direction that makes the output happy if this train reaches it.
						const TArray<FIntPoint> Train = Flood(N, 1);
						if (Train.Contains(Output) && Spin[Output] != RequiredOutput)
						{
							for (const FIntPoint& T : Train) Spin[T] = -Spin[T];
						}
					}
				}
			}
		}

		if (bJam) { bVerdictWin = false; Verdict = LOCTEXT("PG_Jam", "JAMMED. Two gears were forced to spin both ways."); }
		else if (!Spin.Contains(Output)) { bVerdictWin = false; Verdict = LOCTEXT("PG_Loose", "The output gear isn't connected to the motor."); }
		else if (Spin[Output] != RequiredOutput) { bVerdictWin = false; Verdict = LOCTEXT("PG_Wrong", "The output turns the wrong way. On this grid, no normal train can fix that."); }
		else { bVerdictWin = true; Verdict = LOCTEXT("PG_Win", "The output turns counter-clockwise. Mechanically impossible; done anyway."); }
	}

public:
	virtual FText GetName() const override { return LOCTEXT("PG_Name", "Paradox Gears"); }
	virtual FText GetRule() const override { return LOCTEXT("PG_Rule", "A gear that spins both ways at once."); }
	virtual FText GetHint() const override { return LOCTEXT("PG_Hint", "Connect the motor (M) to the output (O) with gears. Neighbours turn opposite ways, so the output turns the wrong way. Fix that with one Paradox Gear."); }

	virtual void Setup() override
	{
		G.Parse({
			TEXT("...###..."),
			TEXT("...###..."),
			TEXT("M..###..O"),
			TEXT("........."),
			TEXT("........."),
		});
		G.OutsideChar = TEXT('#');
		Width = G.W; Height = G.H;
		Tools = {
			MakeTool(LOCTEXT("PG_Gear", "Gear"), FLinearColor(0.7f, 0.8f, 1.f), 9),
			MakeTool(LOCTEXT("PG_Paradox", "Paradox Gear"), FLinearColor(0.85f, 0.35f, 1.f), 1),
		};
		StepSeconds = 0.1f;
		MaxSteps = 40;
	}

	virtual bool CanPlace(const FIntPoint& C, int32) const override { return G.Get(C) == TEXT('.'); }

	virtual void ApplySolution() override
	{
		Placed.Reset();
		for (const FIntPoint& C : { FIntPoint(1, 2), FIntPoint(2, 2), FIntPoint(2, 1), FIntPoint(3, 1), FIntPoint(5, 1), FIntPoint(6, 1), FIntPoint(6, 2), FIntPoint(7, 2) })
		{
			Place(C, 0);
		}
		Place(FIntPoint(4, 1), 1);
	}

	virtual void OnRun() override
	{
		Solve();
	}

	virtual void OnStep() override
	{
		if (Steps >= 12)
		{
			if (bVerdictWin) Win(Verdict); else Fail(Verdict);
		}
	}

	void DrawGear(TArray<FProtoShape>& Out, const FIntPoint& C, const FLinearColor& Col, float Angle, float Glow) const
	{
		FProtoShape Disc;
		Disc.Mesh = EProtoMesh::Cylinder;
		Disc.Mat = EProtoMat::Solid;
		Disc.Loc = FVector(C.X, 0.f, C.Y);
		Disc.Rot = FRotator(0.f, 0.f, 90.f);
		Disc.Scale = FVector(0.7f, 0.7f, 0.2f);
		Disc.Color = Col;
		Disc.Glow = Glow;
		Out.Add(Disc);
		for (int32 k = 0; k < 6; ++k)
		{
			const float A = FMath::DegreesToRadians(Angle + k * 60.f);
			FProtoShape Tooth;
			Tooth.Loc = FVector(C.X + FMath::Cos(A) * 0.4f, 0.f, C.Y + FMath::Sin(A) * 0.4f);
			Tooth.Rot = FRotator(-(Angle + k * 60.f), 0.f, 0.f);
			Tooth.Scale = FVector(0.2f, 0.18f, 0.14f);
			Tooth.Color = Col;
			Tooth.Glow = Glow;
			Out.Add(Tooth);
		}
	}

	virtual void Draw(TArray<FProtoShape>& Out, float Time) const override
	{
		DrawTerrain(Out, G);
		const bool bTurning = State == EProtoState::Running || (State == EProtoState::Won);
		auto AngleOf = [&](const FIntPoint& C)
		{
			const int32* S = Spin.Find(C);
			const float Base = (C.X + C.Y) % 2 == 0 ? 0.f : 30.f; // mesh the teeth of neighbours
			return (bTurning && S) ? Base - *S * Time * 140.f : Base;
		};
		const FIntPoint Motor = G.Find(TEXT('M'));
		const FIntPoint Output = G.Find(TEXT('O'));
		DrawGear(Out, Motor, FLinearColor(1.f, 0.4f, 0.1f), AngleOf(Motor), 1.5f);
		DrawGear(Out, Output, ProtoColors::Target, AngleOf(Output), 1.5f);
		Arrow(Out, V(Output) + FVector2D(0.f, 0.75f), DirLeft, ProtoColors::Target, 2.f, 0.3f); // wants counter-clockwise
		for (const TPair<FIntPoint, int32>& It : Placed)
		{
			if (It.Value == 0)
			{
				DrawGear(Out, It.Key, Tools[0].Color, AngleOf(It.Key), 0.2f);
			}
			else
			{
				// Both ways at once: two counter-rotating rings.
				const bool bOn = bTurning && PoweredParadox.Contains(It.Key);
				DrawGear(Out, It.Key, Tools[1].Color, bOn ? Time * 140.f : 0.f, 2.f);
				FProtoShape Ring;
				Ring.Mesh = EProtoMesh::Cylinder;
				Ring.Mat = EProtoMat::Ghost;
				Ring.Loc = FVector(It.Key.X, 0.3f, It.Key.Y);
				Ring.Rot = FRotator(bOn ? -Time * 140.f : 0.f, 0.f, 90.f);
				Ring.Scale = FVector(0.95f, 0.95f, 0.05f);
				Ring.Color = FLinearColor(1.f, 0.6f, 1.f);
				Ring.Glow = 0.4f;
				Out.Add(Ring);
			}
		}
	}
};

// =====================================================================================================================
// 5. Falling Up: dominoes fall in any direction, even up, with nothing to lean on.

class FProtoFallingUp : public FProtoGame
{
	FProtoGrid G;
	TSet<FIntPoint> Fallen;
	TArray<FIntPoint> Falling;

	static FIntPoint ToolDir(int32 Tool) { return Tool == 0 ? DirRight : Tool == 1 ? DirUp : DirLeft; }

	FIntPoint DirAt(const FIntPoint& C) const
	{
		if (G.Get(C) == TEXT('>')) return DirRight;
		const int32 T = ToolAt(C);
		return T == INDEX_NONE ? FIntPoint::ZeroValue : ToolDir(T);
	}

public:
	virtual FText GetName() const override { return LOCTEXT("FU_Name", "Falling Up"); }
	virtual FText GetRule() const override { return LOCTEXT("FU_Rule", "Dominoes fall any way they like. Even up."); }
	virtual FText GetHint() const override { return LOCTEXT("FU_Hint", "Place dominoes so the chain reaction climbs to the bell. Each one knocks over the cell it falls toward."); }

	virtual void Setup() override
	{
		G.Parse({
			TEXT("######"),
			TEXT("#B...#"),
			TEXT("####.#"),
			TEXT("#>...#"),
			TEXT("######"),
		});
		Width = G.W; Height = G.H;
		const FLinearColor Ivory(0.95f, 0.92f, 0.8f);
		Tools = {
			MakeTool(LOCTEXT("FU_R", "Domino RIGHT"), Ivory, 2),
			MakeTool(LOCTEXT("FU_U", "Domino UP"), FLinearColor(1.f, 0.62f, 0.1f), 2),
			MakeTool(LOCTEXT("FU_L", "Domino LEFT"), Ivory, 3),
		};
		StepSeconds = 0.25f;
		MaxSteps = 60;
	}

	virtual bool CanPlace(const FIntPoint& C, int32) const override { return G.Get(C) == TEXT('.'); }

	virtual void ApplySolution() override
	{
		Placed.Reset();
		Place(FIntPoint(2, 1), 0);
		Place(FIntPoint(3, 1), 0);
		Place(FIntPoint(4, 1), 1);
		Place(FIntPoint(4, 2), 1);
		Place(FIntPoint(4, 3), 2);
		Place(FIntPoint(3, 3), 2);
		Place(FIntPoint(2, 3), 2);
	}

	virtual void OnRun() override
	{
		Fallen.Reset();
		Falling = { G.Find(TEXT('>')) };
	}

	virtual void OnStep() override
	{
		TArray<FIntPoint> Next;
		for (const FIntPoint& C : Falling)
		{
			Fallen.Add(C);
			const FIntPoint Hit = C + DirAt(C);
			if (G.Get(Hit) == TEXT('B'))
			{
				Win(LOCTEXT("FU_Win", "DING. Gravity was more of a suggestion."));
				return;
			}
			if (DirAt(Hit) != FIntPoint::ZeroValue && !Fallen.Contains(Hit))
			{
				Next.AddUnique(Hit);
			}
		}
		if (Next.Num()) Sounds.Add(TEXT("click"));
		Falling = Next;
		if (Falling.Num() == 0)
		{
			Fail(LOCTEXT("FU_Fail", "The chain stopped short of the bell."));
		}
	}

	void DrawDomino(TArray<FProtoShape>& Out, const FIntPoint& C, const FIntPoint& Dir, const FLinearColor& Col, bool bDown) const
	{
		if (!bDown)
		{
			FProtoShape S;
			S.Loc = FVector(C.X, 0.f, C.Y);
			S.Scale = FVector(0.22f, 0.5f, 0.85f);
			S.Color = Col;
			S.Glow = 0.1f;
			Out.Add(S);
			Arrow(Out, V(C), Dir, FLinearColor(1.f, 0.62f, 0.1f), 1.5f, 0.35f);
			return;
		}
		// Lying toward where it fell.
		FProtoShape S;
		S.Loc = FVector(C.X + Dir.X * 0.4f, 0.f, C.Y + Dir.Y * 0.4f);
		S.Scale = Dir.X != 0 ? FVector(0.85f, 0.5f, 0.22f) : FVector(0.22f, 0.5f, 0.85f);
		S.Color = Col * 0.6f;
		Out.Add(S);
	}

	virtual void Draw(TArray<FProtoShape>& Out, float Time) const override
	{
		DrawTerrain(Out, G);
		const FIntPoint Bell = G.Find(TEXT('B'));
		FProtoShape Cone;
		Cone.Mesh = EProtoMesh::Cone;
		Cone.Loc = FVector(Bell.X, 0.f, Bell.Y + 0.1f);
		Cone.Scale = FVector(0.6f, 0.6f, 0.6f);
		Cone.Color = ProtoColors::Gold;
		Cone.Glow = State == EProtoState::Won ? 4.f : 1.f;
		Cone.Rot = State == EProtoState::Won ? FRotator(0.f, 0.f, 15.f * FMath::Sin(Time * 18.f)) : FRotator::ZeroRotator;
		Out.Add(Cone);
		Ball(Out, V(Bell) + FVector2D(0.f, -0.3f), ProtoColors::Gold, 2.f, 0.2f);
		const FIntPoint Start = G.Find(TEXT('>'));
		DrawDomino(Out, Start, DirRight, FLinearColor(1.f, 0.4f, 0.1f), Fallen.Contains(Start));
		for (const TPair<FIntPoint, int32>& It : Placed)
		{
			DrawDomino(Out, It.Key, ToolDir(It.Value), Tools[It.Value].Color, Fallen.Contains(It.Key));
		}
	}
};

TUniquePtr<FProtoGame> MakeProtoGravityPainter() { return MakeUnique<FProtoGravityPainter>(); }
TUniquePtr<FProtoGame> MakeProtoRisingRain() { return MakeUnique<FProtoRisingRain>(); }
TUniquePtr<FProtoGame> MakeProtoSolidShadows() { return MakeUnique<FProtoSolidShadows>(); }
TUniquePtr<FProtoGame> MakeProtoParadoxGears() { return MakeUnique<FProtoParadoxGears>(); }
TUniquePtr<FProtoGame> MakeProtoFallingUp() { return MakeUnique<FProtoFallingUp>(); }

#undef LOCTEXT_NAMESPACE
