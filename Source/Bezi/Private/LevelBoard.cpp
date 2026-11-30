#include "LevelBoard.h"

#include "BeziArtSet.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/SoundBase.h"

namespace BoardStyle
{
	const FLinearColor Paper(0.018f, 0.075f, 0.24f);
	const FLinearColor GridLine(0.25f, 0.55f, 1.0f);
	const FLinearColor Wall(0.42f, 0.55f, 0.85f);
	const FLinearColor Bedrock(0.08f, 0.1f, 0.2f);
	const FLinearColor Vent(1.0f, 0.4f, 0.65f);
	const FLinearColor Spike(1.0f, 0.12f, 0.08f);
	const FLinearColor Exit(0.2f, 1.0f, 0.35f);
	const FLinearColor Plate(1.0f, 0.85f, 0.15f);
	const FLinearColor Door(1.0f, 0.25f, 0.2f);
	const FLinearColor Crumble(0.95f, 0.6f, 0.3f);
	const FLinearColor Ghost(0.45f, 0.9f, 1.0f);
	const FLinearColor Bot(1.0f, 0.4f, 0.04f);
	const FLinearColor Clone(0.3f, 0.75f, 1.0f);
	const FLinearColor Eye(0.6f, 1.0f, 1.0f);
	const FLinearColor MascotEye(0.76f, 0.77f, 0.78f);
	/** SM_Mascot is 200 x 200 x 300 cm with its pivot at the base; this fits it to the old 1-unit courier cube. */
	constexpr float MascotScale = 0.5f;
	/** Turns the model so its face looks at the camera (+Y). */
	constexpr float MascotYaw = 0.f;
	const FLinearColor Charged(0.75f, 0.35f, 1.0f);
	const FLinearColor Good(0.2f, 1.0f, 0.4f);
	const FLinearColor Bad(1.0f, 0.2f, 0.15f);
	constexpr float Cell = 100.f;
}

ALevelBoard::ALevelBoard()
{
	PrimaryActorTick.bCanEverTick = true;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(Root);
	Camera->SetFieldOfView(35.f);
	Camera->bConstrainAspectRatio = false;
	Camera->PostProcessSettings.bOverride_BloomIntensity = true;
	Camera->PostProcessSettings.BloomIntensity = 0.8f;
	Camera->PostProcessSettings.bOverride_VignetteIntensity = true;
	Camera->PostProcessSettings.VignetteIntensity = 0.5f;

	UDirectionalLightComponent* Sun = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Light"));
	Sun->SetupAttachment(Root);
	Sun->SetMobility(EComponentMobility::Movable);
	Sun->SetIntensity(2.2f);
	Sun->SetCastShadows(true);
	Sun->SetRelativeRotation(FRotationMatrix::MakeFromX(FVector(0.35f, -1.f, -0.6f)).Rotator());
}

UBeziArtSet* ALevelBoard::Art() const
{
	return UBeziArtSet::Get();
}

// ---------------------------------------------------------------------------------------------------------------------
// Component helpers

UStaticMeshComponent* ALevelBoard::NewMesh(UStaticMesh* Mesh, UMaterialInterface* Mat, const FLinearColor& Color, float Glow,
	TObjectPtr<UMaterialInstanceDynamic>* OutMID)
{
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
	C->SetStaticMesh(Mesh);
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetMobility(EComponentMobility::Movable);
	C->SetupAttachment(Root);
	C->RegisterComponent();
	if (Mat)
	{
		UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(Mat, C);
		MID->SetVectorParameterValue(TEXT("Color"), Color);
		MID->SetScalarParameterValue(TEXT("Glow"), Glow);
		C->SetMaterial(0, MID);
		if (OutMID) *OutMID = MID;
	}
	SpawnedComponents.Add(C);
	return C;
}

UInstancedStaticMeshComponent* ALevelBoard::NewISM(UStaticMesh* Mesh, UMaterialInterface* Mat, const FLinearColor& Color, float Glow)
{
	UInstancedStaticMeshComponent* C = NewObject<UInstancedStaticMeshComponent>(this);
	C->SetStaticMesh(Mesh);
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetMobility(EComponentMobility::Movable);
	C->SetupAttachment(Root);
	C->RegisterComponent();
	if (Mat)
	{
		UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(Mat, C);
		MID->SetVectorParameterValue(TEXT("Color"), Color);
		MID->SetScalarParameterValue(TEXT("Glow"), Glow);
		C->SetMaterial(0, MID);
	}
	SpawnedComponents.Add(C);
	return C;
}

void ALevelBoard::ClearVisuals()
{
	for (UActorComponent* C : SpawnedComponents)
	{
		if (C) C->DestroyComponent();
	}
	SpawnedComponents.Reset();
	PartVisuals.Reset();
	BotVisuals.Reset();
	Effects.Reset();
	DoorMeshes.Reset();
	ExitCores.Reset();
	HoverVisual = FPartVisual();
	HoverCell = nullptr;
	HoverCellMID = nullptr;
	TutorialMarker = nullptr;
	TutorialMID = nullptr;
	CrumbleMeshes.Reset();
	GhostMesh = nullptr;
	GhostPath = nullptr;
}

FVector ALevelBoard::CellToWorld(const FIntPoint& Cell, float Depth) const
{
	return GetActorLocation() + FVector(Cell.X * BoardStyle::Cell, Depth, Cell.Y * BoardStyle::Cell);
}

FIntPoint ALevelBoard::WorldToCell(const FVector& World) const
{
	const FVector Local = World - GetActorLocation();
	return FIntPoint(FMath::RoundToInt(Local.X / BoardStyle::Cell), FMath::RoundToInt(Local.Z / BoardStyle::Cell));
}

// ---------------------------------------------------------------------------------------------------------------------
// Level setup

void ALevelBoard::LoadLevel(const FLevelDef& InLevel)
{
	FString Error;
	TArray<ETile> NewTiles;
	FIntPoint NewStart, NewWalk;
	TArray<FPlacedPart> NewLocked;
	if (!FBoardSim::ParseLevel(InLevel, NewTiles, NewStart, NewWalk, NewLocked, &Error))
	{
		UE_LOG(LogTemp, Error, TEXT("Bad level: %s"), *Error);
		return;
	}
	Level = InLevel;
	Tiles = MoveTemp(NewTiles);
	StartCell = NewStart;
	StartWalk = NewWalk;
	LockedParts = MoveTemp(NewLocked);
	PlayerParts.Reset();
	PastTrail.Reset();
	Mode = EBoardMode::Build;
	FailReason.Reset();
	Sim.Init(Level, {});
	ClearVisuals();
	BuildStaticVisuals();
	RebuildGhostVisuals();
	RebuildPartVisuals();
	SyncBotVisuals(true);
	OnModeChanged.Broadcast(Mode);
}

void ALevelBoard::BuildStaticVisuals()
{
	UBeziArtSet* A = Art();
	if (!A)
	{
		UE_LOG(LogTemp, Error, TEXT("DA_Art missing: run Tools/Python/make_assets.py"));
		return;
	}
	const int32 W = Level.Width();
	const int32 H = Level.Height();
	const float C = BoardStyle::Cell;

	// Blueprint paper: a big plane behind everything plus grid lines across the whole view.
	{
		UStaticMeshComponent* Paper = NewMesh(A->Cube, A->Glow, BoardStyle::Paper, 1.f);
		Paper->SetRelativeLocation(FVector((W - 1) * C * 0.5f, -90.f, (H - 1) * C * 0.5f));
		Paper->SetRelativeScale3D(FVector(W + 60, 0.02f, H + 60));
		Paper->SetCastShadow(false);

		UInstancedStaticMeshComponent* Lines = NewISM(A->Cube, A->Glow, BoardStyle::GridLine, 0.35f);
		Lines->SetCastShadow(false);
		const int32 Pad = 30;
		for (int32 X = -Pad; X <= W + Pad; ++X)
		{
			const float Thick = (X == 0 || X == W) ? 0.03f : 0.012f;
			Lines->AddInstance(FTransform(FQuat::Identity, FVector((X - 0.5f) * C, -70.f, (H - 1) * C * 0.5f), FVector(Thick, 0.01f, H + 2 * Pad)));
		}
		for (int32 Y = -Pad; Y <= H + Pad; ++Y)
		{
			const float Thick = (Y == 0 || Y == H) ? 0.03f : 0.012f;
			Lines->AddInstance(FTransform(FQuat::Identity, FVector((W - 1) * C * 0.5f, -70.f, (Y - 0.5f) * C), FVector(W + 2 * Pad, 0.01f, Thick)));
		}
	}

	UInstancedStaticMeshComponent* Walls = NewISM(A->Cube, A->Solid, BoardStyle::Wall, 0.04f);
	UInstancedStaticMeshComponent* Rock = NewISM(A->Cube, A->Solid, BoardStyle::Bedrock, 0.05f);
	UInstancedStaticMeshComponent* Vents = NewISM(A->Cube, A->Solid, BoardStyle::Vent, 0.6f);
	UInstancedStaticMeshComponent* Spikes = NewISM(A->Cone, A->Solid, BoardStyle::Spike, 1.5f);
	UInstancedStaticMeshComponent* Plates = NewISM(A->Cube, A->Glow, BoardStyle::Plate, 2.f);
	UInstancedStaticMeshComponent* ExitFrames = NewISM(A->Cube, A->Glow, BoardStyle::Exit, 3.f);

	auto TileAt = [&](int32 X, int32 Y) { return (X < 0 || Y < 0 || X >= W || Y >= H) ? ETile::Empty : Tiles[Y * W + X]; };
	auto IsSolidTile = [&](int32 X, int32 Y) { const ETile T = TileAt(X, Y); return T == ETile::Wall || T == ETile::Bedrock; };

	for (int32 Y = 0; Y < H; ++Y)
	{
		for (int32 X = 0; X < W; ++X)
		{
			const FVector P(X * C, 0.f, Y * C);
			switch (TileAt(X, Y))
			{
			case ETile::Wall:
				Walls->AddInstance(FTransform(FQuat::Identity, P, FVector(0.98f)));
				break;
			case ETile::Bedrock:
				Rock->AddInstance(FTransform(FQuat::Identity, P, FVector(0.98f)));
				break;
			case ETile::Vent:
				for (int32 i = 0; i < 4; ++i)
				{
					const float Off = -36.f + i * 24.f;
					Vents->AddInstance(FTransform(FQuat::Identity, P + FVector(0.f, 0.f, Off), FVector(0.95f, 0.9f, 0.07f)));
					Vents->AddInstance(FTransform(FQuat::Identity, P + FVector(Off, 0.f, 0.f), FVector(0.07f, 0.9f, 0.95f)));
				}
				break;
			case ETile::Spikes:
			{
				FIntPoint Dir = BoardDirs::Up;
				if (IsSolidTile(X, Y - 1)) Dir = BoardDirs::Up;
				else if (IsSolidTile(X, Y + 1)) Dir = BoardDirs::Down;
				else if (IsSolidTile(X - 1, Y)) Dir = BoardDirs::Right;
				else if (IsSolidTile(X + 1, Y)) Dir = BoardDirs::Left;
				const FVector Up(Dir.X, 0.f, Dir.Y);
				const FVector Side(Dir.Y, 0.f, -Dir.X);
				const FQuat Rot = FRotationMatrix::MakeFromZ(Up).ToQuat();
				for (int32 i = -1; i <= 1; ++i)
				{
					Spikes->AddInstance(FTransform(Rot, P - Up * 25.f + Side * (i * 30.f), FVector(0.28f, 0.28f, 0.5f)));
				}
				break;
			}
			case ETile::Exit:
			{
				ExitFrames->AddInstance(FTransform(FQuat::Identity, P + FVector(-42.f, 0.f, 0.f), FVector(0.08f, 0.3f, 0.9f)));
				ExitFrames->AddInstance(FTransform(FQuat::Identity, P + FVector(42.f, 0.f, 0.f), FVector(0.08f, 0.3f, 0.9f)));
				ExitFrames->AddInstance(FTransform(FQuat::Identity, P + FVector(0.f, 0.f, 42.f), FVector(0.92f, 0.3f, 0.08f)));
				ExitFrames->AddInstance(FTransform(FQuat::Identity, P + FVector(0.f, 0.f, -42.f), FVector(0.92f, 0.3f, 0.08f)));
				UStaticMeshComponent* Core = NewMesh(A->Sphere, A->Glow, BoardStyle::Exit, 4.f);
				Core->SetRelativeLocation(P);
				Core->SetRelativeScale3D(FVector(0.35f));
				Core->SetCastShadow(false);
				ExitCores.Add(Core);
				break;
			}
			case ETile::Crumble:
			{
				// Three cracked slabs that read as "this won't hold for long".
				UStaticMeshComponent* Slab = NewMesh(A->Cube, A->Solid, BoardStyle::Crumble, 0.15f);
				Slab->SetRelativeLocation(P + FVector(0.f, 0.f, 20.f));
				Slab->SetRelativeScale3D(FVector(0.94f, 0.9f, 0.5f));
				CrumbleMeshes.Add(FIntPoint(X, Y), Slab);
				break;
			}
			case ETile::Plate:
				Plates->AddInstance(FTransform(FQuat::Identity, P + FVector(0.f, 0.f, -42.f), FVector(0.8f, 0.8f, 0.12f)));
				break;
			case ETile::Door:
			{
				UStaticMeshComponent* Door = NewMesh(A->Cube, A->Ghost, BoardStyle::Door, 1.f);
				if (UMaterialInstanceDynamic* MID = Cast<UMaterialInstanceDynamic>(Door->GetMaterial(0)))
				{
					MID->SetScalarParameterValue(TEXT("Opacity"), 0.6f);
				}
				Door->SetRelativeLocation(P);
				Door->SetRelativeScale3D(FVector(0.9f, 0.6f, 0.95f));
				DoorMeshes.Add(Door);
				break;
			}
			default:
				break;
			}
		}
	}

	// Hover highlight.
	HoverCell = NewMesh(A->Cube, A->Ghost, BoardStyle::Good, 1.f, &HoverCellMID);
	HoverCell->SetRelativeScale3D(FVector(0.96f, 0.02f, 0.96f));
	HoverCell->SetCastShadow(false);
	HoverCell->SetVisibility(false);

	// First level with parts: show new players exactly where to click first.
	if (Level.Id == TEXT("02"))
	{
		const TArray<FPlacedPart> Solution = FBoardSim::ParseSolution(Level);
		if (Solution.Num())
		{
			TutorialMarker = NewMesh(A->Cube, A->Ghost, BoardStyle::Plate, 1.f, &TutorialMID);
			TutorialMarker->SetRelativeLocation(FVector(Solution[0].Cell.X * C, 50.f, Solution[0].Cell.Y * C));
			TutorialMarker->SetRelativeScale3D(FVector(0.9f, 0.02f, 0.9f));
			TutorialMarker->SetCastShadow(false);
		}
	}
}

void ALevelBoard::FitCamera(float ViewportAspect)
{
	const float C = BoardStyle::Cell;
	const float W = Level.Width() * C + 2.f * C;
	const float H = Level.Height() * C + 4.4f * C; // room for the HUD: level card on top, tray at the bottom
	const float HalfFovRad = FMath::DegreesToRadians(Camera->FieldOfView * 0.5f);
	const float Aspect = FMath::Max(ViewportAspect, 0.5f);
	const float DistForW = (W * 0.5f) / FMath::Tan(HalfFovRad);
	const float DistForH = (H * 0.5f) / (FMath::Tan(HalfFovRad) / Aspect);
	const float Dist = FMath::Max(DistForW, DistForH) + 50.f;
	const FVector Center((Level.Width() - 1) * C * 0.5f, 0.f, (Level.Height() - 1) * C * 0.5f + 0.45f * C);
	Camera->SetRelativeLocation(Center + FVector(0.f, Dist, 0.f));
	Camera->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
}

// ---------------------------------------------------------------------------------------------------------------------
// Parts

ALevelBoard::FPartVisual ALevelBoard::MakePartVisual(const FPlacedPart& Part, bool bGhost)
{
	FPartVisual V;
	V.Part = Part;
	UBeziArtSet* A = Art();
	if (!A) return V;

	const FLinearColor Col = PartInfo::Color(Part.Type);
	const FVector P = FVector(Part.Cell.X * BoardStyle::Cell, 0.f, Part.Cell.Y * BoardStyle::Cell);
	auto Add = [&](UStaticMesh* Mesh, const FLinearColor& Color, float Glow, const FVector& Loc, const FQuat& Rot, const FVector& Scale)
	{
		TObjectPtr<UMaterialInstanceDynamic> MID = nullptr;
		UStaticMeshComponent* M = NewMesh(Mesh, bGhost ? A->Ghost : A->Glow, Color, Glow, &MID);
		if (bGhost && MID) MID->SetScalarParameterValue(TEXT("Opacity"), 0.45f);
		M->SetRelativeLocation(P + Loc);
		M->SetRelativeRotation(Rot);
		M->SetRelativeScale3D(Scale);
		M->SetCastShadow(false);
		V.Meshes.Add(M);
		V.MIDs.Add(MID);
		return M;
	};

	// Back tile so an occupied cell reads at a glance; locked parts get a darker, "bolted" tile.
	const FLinearColor TileColor = Part.bLocked ? FLinearColor(0.25f, 0.28f, 0.4f) : Col;
	Add(A->Cube, TileColor, Part.bLocked ? 0.5f : 0.35f, FVector(0.f, -45.f, 0.f), FQuat::Identity, FVector(0.88f, 0.04f, 0.88f));

	const FQuat FaceCamera = FRotator(0.f, 0.f, 90.f).Quaternion(); // cylinder axis along Y
	switch (Part.Type)
	{
	case EPart::Arrow:
	{
		const FVector Dir(Part.Dir.X, 0.f, Part.Dir.Y);
		const FQuat Rot = FRotationMatrix::MakeFromZ(Dir).ToQuat();
		Add(A->Cylinder, Col, 1.6f, -Dir * 10.f, Rot, FVector(0.14f, 0.14f, 0.45f));
		Add(A->Cone, Col, 2.f, Dir * 22.f, Rot, FVector(0.42f, 0.42f, 0.32f));
		break;
	}
	case EPart::Phase:
		Add(A->Cylinder, Col, 2.f, FVector::ZeroVector, FaceCamera, FVector(0.72f, 0.72f, 0.06f));
		Add(A->Cylinder, FLinearColor(0.05f, 0.0f, 0.12f), 1.f, FVector(0.f, 4.f, 0.f), FaceCamera, FVector(0.5f, 0.5f, 0.06f));
		Add(A->Cube, Col, 5.f, FVector(0.f, 8.f, 0.f), FQuat(FVector::YAxisVector, PI / 4), FVector(0.18f, 0.05f, 0.18f));
		break;
	case EPart::Portal:
		Add(A->Cylinder, Col, 4.f, FVector::ZeroVector, FaceCamera, FVector(0.86f, 0.86f, 0.05f));
		Add(A->Cylinder, FLinearColor(0.0f, 0.02f, 0.04f), 1.f, FVector(0.f, 4.f, 0.f), FaceCamera, FVector(0.62f, 0.62f, 0.05f));
		break;
	case EPart::Shrink:
		Add(A->Cone, Col, 3.f, FVector(0.f, 0.f, 26.f), FQuat(FVector::YAxisVector, PI), FVector(0.3f, 0.3f, 0.25f));
		Add(A->Cone, Col, 3.f, FVector(0.f, 0.f, -26.f), FQuat::Identity, FVector(0.3f, 0.3f, 0.25f));
		Add(A->Cube, Col, 5.f, FVector::ZeroVector, FQuat::Identity, FVector(0.16f));
		break;
	case EPart::Echo:
		Add(A->Sphere, Col, 4.f, FVector(-17.f, 0.f, 0.f), FQuat::Identity, FVector(0.3f));
		Add(A->Sphere, Col * 0.5f, 2.f, FVector(17.f, 0.f, 0.f), FQuat::Identity, FVector(0.3f));
		break;
	default:
		break;
	}
	return V;
}

void ALevelBoard::RebuildPartVisuals()
{
	for (FPartVisual& V : PartVisuals)
	{
		for (UStaticMeshComponent* M : V.Meshes)
		{
			if (M)
			{
				SpawnedComponents.Remove(M);
				M->DestroyComponent();
			}
		}
	}
	PartVisuals.Reset();
	// Same order as FBoardSim::Init: locked first, then the player's (keeps SimIndex in sync).
	int32 SimIndex = 0;
	for (const FPlacedPart& P : LockedParts)
	{
		FPartVisual V = MakePartVisual(P, false);
		V.SimIndex = SimIndex++;
		PartVisuals.Add(V);
	}
	for (const FPlacedPart& P : PlayerParts)
	{
		FPartVisual V = MakePartVisual(P, false);
		V.SimIndex = SimIndex++;
		PartVisuals.Add(V);
	}
}

EPlaceResult ALevelBoard::CanPlace(EPart Part, const FIntPoint& Cell) const
{
	if (!IsInside(Cell)) return EPlaceResult::OutOfBounds;
	if (Tiles[Cell.Y * Level.Width() + Cell.X] != ETile::Empty || Cell == StartCell) return EPlaceResult::NotEmpty;
	if (LockedParts.ContainsByPredicate([&Cell](const FPlacedPart& P) { return P.Cell == Cell; })) return EPlaceResult::Locked;
	if (HasPlayerPartAt(Cell)) return EPlaceResult::NotEmpty;
	if (GetRemaining(Part) <= 0) return EPlaceResult::NoneLeft;
	return EPlaceResult::Ok;
}

EPlaceResult ALevelBoard::PlacePart(EPart Part, const FIntPoint& Cell, const FIntPoint& Dir)
{
	if (Mode != EBoardMode::Build) return EPlaceResult::Locked;
	const EPlaceResult R = CanPlace(Part, Cell);
	if (R != EPlaceResult::Ok) return R;
	FPlacedPart P;
	P.Type = Part;
	P.Cell = Cell;
	P.Dir = Dir;
	PlayerParts.Add(P);
	RebuildPartVisuals();
	SpawnFx(CellToWorld(Cell, 20.f), PartInfo::Color(Part), 0.3f, 1.3f, 0.3f);
	PlaySound(TEXT("place"));
	return R;
}

EPart ALevelBoard::RemovePartAt(const FIntPoint& Cell, FPlacedPart* OutPart)
{
	if (Mode != EBoardMode::Build) return EPart::None;
	const int32 Index = PlayerParts.IndexOfByPredicate([&Cell](const FPlacedPart& P) { return P.Cell == Cell; });
	if (Index == INDEX_NONE) return EPart::None;
	const EPart Type = PlayerParts[Index].Type;
	if (OutPart) *OutPart = PlayerParts[Index];
	PlayerParts.RemoveAt(Index);
	RebuildPartVisuals();
	PlaySound(TEXT("click"));
	return Type;
}

bool ALevelBoard::RotateArrowAt(const FIntPoint& Cell)
{
	if (Mode != EBoardMode::Build) return false;
	for (FPlacedPart& P : PlayerParts)
	{
		if (P.Cell == Cell && P.Type == EPart::Arrow)
		{
			P.Dir = BoardDirs::RotateCW(P.Dir);
			RebuildPartVisuals();
			PlaySound(TEXT("click"));
			return true;
		}
	}
	return false;
}

void ALevelBoard::ClearPlayerParts()
{
	if (Mode != EBoardMode::Build) return;
	PlayerParts.Reset();
	PastTrail.Reset();
	RebuildPartVisuals();
	RebuildGhostVisuals();
}

int32 ALevelBoard::GetRemaining(EPart Part) const
{
	int32 Used = 0;
	for (const FPlacedPart& P : PlayerParts)
	{
		if (P.Type == Part) ++Used;
	}
	return Level.TrayCount(Part) - Used;
}

bool ALevelBoard::HasPlayerPartAt(const FIntPoint& Cell) const
{
	return PlayerParts.ContainsByPredicate([&Cell](const FPlacedPart& P) { return P.Cell == Cell; });
}

void ALevelBoard::SetHover(const FIntPoint& Cell, bool bValid, EPart Part, const FIntPoint& Dir)
{
	if (!HoverCell) return;
	HoverCell->SetVisibility(IsInside(Cell));
	HoverCell->SetRelativeLocation(FVector(Cell.X * BoardStyle::Cell, 52.f, Cell.Y * BoardStyle::Cell));
	if (HoverCellMID)
	{
		HoverCellMID->SetVectorParameterValue(TEXT("Color"), bValid ? BoardStyle::Good : BoardStyle::Bad);
		HoverCellMID->SetScalarParameterValue(TEXT("Opacity"), 0.22f);
	}

	const bool bWantGhost = bValid && Part != EPart::None;
	const bool bSame = HoverVisual.Meshes.Num() > 0 && HoverVisual.Part.Cell == Cell && HoverVisual.Part.Type == Part && HoverVisual.Part.Dir == Dir;
	if (bWantGhost && bSame) return;
	for (UStaticMeshComponent* M : HoverVisual.Meshes)
	{
		if (M)
		{
			SpawnedComponents.Remove(M);
			M->DestroyComponent();
		}
	}
	HoverVisual = FPartVisual();
	if (bWantGhost)
	{
		FPlacedPart P;
		P.Type = Part;
		P.Cell = Cell;
		P.Dir = Dir;
		HoverVisual = MakePartVisual(P, true);
	}
}

void ALevelBoard::ClearHover()
{
	SetHover(FIntPoint(-100, -100), false, EPart::None, BoardDirs::Up);
	if (HoverCell) HoverCell->SetVisibility(false);
}

// ---------------------------------------------------------------------------------------------------------------------
// Bots

FVector ALevelBoard::BotRestLocation(const FBotState& B)
{
	const float LiveScale = B.bSmall ? 0.45f : 0.62f;
	return FVector(B.Pos.X * 100.f, 0.f, B.Pos.Y * 100.f) + FVector(B.Gravity.X, 0.f, B.Gravity.Y) * (50.f - LiveScale * 50.f);
}

FQuat ALevelBoard::BotRotation(const FIntPoint& Gravity, const FIntPoint& Walk)
{
	const FVector Up(-Gravity.X, 0.f, -Gravity.Y);
	const FVector Fwd(Walk.X, 0.f, Walk.Y);
	return FRotationMatrix::MakeFromXZ(Fwd, Up).ToQuat();
}

void ALevelBoard::SyncBotVisuals(bool bSnap)
{
	UBeziArtSet* A = Art();
	if (!A) return;
	const TArray<FBotState>& Bots = Sim.GetBots();
	while (BotVisuals.Num() < Bots.Num())
	{
		const FBotState& B = Bots[BotVisuals.Num()];
		FBotVisual V;
		const FLinearColor BodyColor = B.bIsClone ? BoardStyle::Clone : BoardStyle::Bot;
		// The courier is the Bezi mascot model (DA_Art->MascotMesh). Body is an empty pivot the size of the old cube
		// (it carries position, gravity rotation, scale and the walk bob); the model hangs off it, base on the floor.
		V.Body = NewMesh(A->Cube, A->Solid, BodyColor, 0.15f, &V.BodyMID);
		if (A->MascotMesh)
		{
			V.Body->SetStaticMesh(nullptr);
			V.Antenna = NewMesh(A->MascotMesh, A->Solid, BodyColor, 0.15f);
			if (V.BodyMID) V.Antenna->SetMaterial(0, V.BodyMID); // body colour follows charged / clone state
			V.Antenna->AttachToComponent(V.Body, FAttachmentTransformRules::KeepRelativeTransform);
			V.Antenna->SetRelativeLocation(FVector(0.f, 0.f, -50.f));
			V.Antenna->SetRelativeScale3D(FVector(BoardStyle::MascotScale));
			// The model has one material, so the mascot's grey eye slits are added on the face that looks at the camera.
			for (int32 k = 0; k < 2; ++k)
			{
				UStaticMeshComponent* EyeMesh = NewMesh(A->Cube, A->Glow, BoardStyle::MascotEye, 1.2f);
				EyeMesh->AttachToComponent(V.Antenna, FAttachmentTransformRules::KeepRelativeTransform);
				EyeMesh->SetRelativeLocation(FVector(-2.f + k * 56.f, 84.f, 172.f));
				EyeMesh->SetRelativeScale3D(FVector(0.34f, 0.4f, 0.72f));
				EyeMesh->SetCastShadow(false);
				if (!V.Eye) V.Eye = EyeMesh; else V.Extras.Add(EyeMesh);
			}
			// Antenna on top of the head: a short stalk and a glowing ball.
			UStaticMeshComponent* Stalk = NewMesh(A->Cylinder, A->Solid, BoardStyle::MascotEye, 0.2f);
			Stalk->AttachToComponent(V.Antenna, FAttachmentTransformRules::KeepRelativeTransform);
			Stalk->SetRelativeLocation(FVector(0.f, 0.f, 318.f));
			Stalk->SetRelativeScale3D(FVector(0.12f, 0.12f, 0.45f));
			V.Extras.Add(Stalk);
			UStaticMeshComponent* Ball = NewMesh(A->Sphere, A->Glow, BodyColor, 4.f);
			Ball->AttachToComponent(V.Antenna, FAttachmentTransformRules::KeepRelativeTransform);
			Ball->SetRelativeLocation(FVector(0.f, 0.f, 350.f));
			Ball->SetRelativeScale3D(FVector(0.5f));
			Ball->SetCastShadow(false);
			V.Extras.Add(Ball);
		}
		V.FromLoc = V.ToLoc = FVector(B.Pos.X * BoardStyle::Cell, 0.f, B.Pos.Y * BoardStyle::Cell);
		V.FromRot = V.ToRot = BotRotation(B.Gravity, B.Walk);
		V.FromScale = V.ToScale = B.bSmall ? 0.45f : 0.62f;
		BotVisuals.Add(V);
	}
	for (int32 i = 0; i < Bots.Num(); ++i)
	{
		const FBotState& B = Bots[i];
		FBotVisual& V = BotVisuals[i];
		const FVector Target = BotRestLocation(B);
		const FQuat TargetRot = BotRotation(B.Gravity, B.Walk);
		float TargetScale = B.bSmall ? 0.45f : 0.62f;
		if (B.bDead || B.bExited) TargetScale = 0.f;
		V.FromLoc = bSnap ? Target : V.ToLoc;
		V.FromRot = bSnap ? TargetRot : V.ToRot;
		V.FromScale = bSnap ? TargetScale : V.ToScale;
		V.ToLoc = Target;
		V.ToRot = TargetRot;
		V.ToScale = TargetScale;
		if (V.BodyMID)
		{
			V.BodyMID->SetScalarParameterValue(TEXT("Glow"), B.bCharged ? 1.5f : 0.15f);
			V.BodyMID->SetVectorParameterValue(TEXT("Color"), B.bCharged ? BoardStyle::Charged : (B.bIsClone ? BoardStyle::Clone : BoardStyle::Bot));
		}
		ApplyBotPose(V, bSnap ? 1.f : 0.f);
	}
}

void ALevelBoard::ApplyBotPose(FBotVisual& V, float Alpha)
{
	if (!V.Body) return;
	const float A = FMath::Clamp(Alpha, 0.f, 1.f);
	const float Smooth = A * A * (3.f - 2.f * A);
	const FVector Loc = FMath::Lerp(V.FromLoc, V.ToLoc, A);
	const FQuat Rot = FQuat::Slerp(V.FromRot, V.ToRot, Smooth);
	float Scale = FMath::Lerp(V.FromScale, V.ToScale, Smooth);
	// Walk bob: a little squash at mid-step so movement reads as steps, not sliding.
	const float Bob = FMath::Sin(A * PI) * 0.06f;
	V.Body->SetRelativeLocation(Loc);
	V.Body->SetRelativeRotation(Rot);
	V.Body->SetRelativeScale3D(FVector(Scale * (1.f + Bob), Scale, Scale * (1.f - Bob)));
	V.Body->SetVisibility(Scale > 0.01f, true);

	// Keep the mascot's face toward the camera whatever its gravity, and mirror it to face the way it walks.
	if (V.Antenna && V.Body->GetStaticMesh() == nullptr)
	{
		const FVector Up = V.Body->GetUpVector();
		const FMatrix M = FRotationMatrix::MakeFromZY(Up, FVector(0.f, 1.f, 0.f));
		const float Facing = FVector::DotProduct(V.Body->GetForwardVector(), M.GetUnitAxis(EAxis::X)) >= 0.f ? 1.f : -1.f;
		V.Antenna->SetWorldRotation(M.ToQuat() * FRotator(0.f, BoardStyle::MascotYaw, 0.f).Quaternion());
		V.Antenna->SetRelativeScale3D(FVector(BoardStyle::MascotScale * Facing, BoardStyle::MascotScale, BoardStyle::MascotScale));
	}
}

// ---------------------------------------------------------------------------------------------------------------------
// Run

void ALevelBoard::StartRun()
{
	if (Mode == EBoardMode::Running) return;
	ClearHover();
	FString Error;
	if (!Sim.Init(Level, PlayerParts, &Error))
	{
		UE_LOG(LogTemp, Error, TEXT("Sim init failed: %s"), *Error);
		return;
	}
	if (Level.bPastSelf && PastTrail.Num())
	{
		Sim.SetGhost(PastTrail);
	}
	for (FBotVisual& V : BotVisuals)
	{
		if (V.Body) { SpawnedComponents.Remove(V.Body); V.Body->DestroyComponent(); }
		if (V.Eye) { SpawnedComponents.Remove(V.Eye); V.Eye->DestroyComponent(); }
		if (V.Antenna) { SpawnedComponents.Remove(V.Antenna); V.Antenna->DestroyComponent(); }
		for (UStaticMeshComponent* X : V.Extras) { if (X) { SpawnedComponents.Remove(X); X->DestroyComponent(); } }
	}
	BotVisuals.Reset();
	RebuildPartVisuals();
	SyncBotVisuals(true);
	UpdateDoorVisuals(Sim.AreDoorsOpen());
	ResetCrumbleVisuals();
	RebuildGhostVisuals();
	SyncGhost(true);
	StepTimer = 0.f;
	EndDelay = 0.f;
	FailReason.Reset();
	PlaySound(TEXT("run"));
	SetMode(EBoardMode::Running);
}

void ALevelBoard::StopRun()
{
	if (Mode == EBoardMode::Build) return;
	if (Mode == EBoardMode::Running) RecordPastRun();
	Sim.Init(Level, {});
	for (FBotVisual& V : BotVisuals)
	{
		if (V.Body) { SpawnedComponents.Remove(V.Body); V.Body->DestroyComponent(); }
		if (V.Eye) { SpawnedComponents.Remove(V.Eye); V.Eye->DestroyComponent(); }
		if (V.Antenna) { SpawnedComponents.Remove(V.Antenna); V.Antenna->DestroyComponent(); }
		for (UStaticMeshComponent* X : V.Extras) { if (X) { SpawnedComponents.Remove(X); X->DestroyComponent(); } }
	}
	BotVisuals.Reset();
	RebuildPartVisuals();
	SyncBotVisuals(true);
	UpdateDoorVisuals(false);
	ResetCrumbleVisuals();
	RebuildGhostVisuals();
	SetMode(EBoardMode::Build);
}

void ALevelBoard::SetMode(EBoardMode NewMode)
{
	Mode = NewMode;
	OnModeChanged.Broadcast(Mode);
}

void ALevelBoard::PrimePastSelf()
{
	if (!Level.bPastSelf || Mode != EBoardMode::Build) return;
	FLevelDef Past = Level;
	Past.Solution = Level.PastSolution;
	FBoardSim PastSim;
	PastSim.Init(Level, FBoardSim::ParseSolution(Past));
	PastSim.RunToEnd();
	PastTrail = PastSim.GetRecordedTrail();
	RebuildGhostVisuals();
}

void ALevelBoard::RecordPastRun()
{
	if (Level.bPastSelf && Sim.GetStepCount() > 0)
	{
		PastTrail = Sim.GetRecordedTrail();
	}
}

FVector ALevelBoard::GhostLocation(const FIntPoint& Cell) const
{
	// Slightly behind the live courier so the two never z-fight when they share a cell.
	return FVector(Cell.X * BoardStyle::Cell, -22.f, Cell.Y * BoardStyle::Cell - 31.f);
}

void ALevelBoard::RebuildGhostVisuals()
{
	UBeziArtSet* A = Art();
	if (!A) return;
	if (GhostMesh) { SpawnedComponents.Remove(GhostMesh); GhostMesh->DestroyComponent(); GhostMesh = nullptr; }
	if (GhostPath) { SpawnedComponents.Remove(GhostPath); GhostPath->DestroyComponent(); GhostPath = nullptr; }
	if (!Level.bPastSelf || PastTrail.Num() == 0) return;

	// The path the past self will walk, as faint dots (shown while building).
	GhostPath = NewISM(A->Sphere, A->Ghost, BoardStyle::Ghost, 1.f);
	GhostPath->SetCastShadow(false);
	TSet<FIntPoint> Seen;
	for (const FIntPoint& C : PastTrail)
	{
		bool bAgain = false;
		Seen.Add(C, &bAgain);
		if (!bAgain) GhostPath->AddInstance(FTransform(FQuat::Identity, FVector(C.X * BoardStyle::Cell, -30.f, C.Y * BoardStyle::Cell), FVector(0.16f)));
	}
	if (UMaterialInstanceDynamic* MID = Cast<UMaterialInstanceDynamic>(GhostPath->GetMaterial(0))) MID->SetScalarParameterValue(TEXT("Opacity"), 0.5f);

	// The past self itself: the mascot in see-through cyan.
	TObjectPtr<UMaterialInstanceDynamic> MID = nullptr;
	GhostMesh = NewMesh(A->MascotMesh ? A->MascotMesh.Get() : A->Sphere.Get(), A->Ghost, BoardStyle::Ghost, 1.f, &MID);
	if (MID) MID->SetScalarParameterValue(TEXT("Opacity"), 0.45f);
	GhostMesh->SetCastShadow(false);
	GhostMesh->SetRelativeScale3D(A->MascotMesh ? FVector(BoardStyle::MascotScale * 0.62f) : FVector(0.5f));
	GhostFrom = GhostTo = GhostLocation(PastTrail[0]);
	GhostMesh->SetRelativeLocation(GhostTo);
	GhostMesh->SetVisibility(Mode != EBoardMode::Build);
}

void ALevelBoard::SyncGhost(bool bSnap)
{
	if (!GhostMesh) return;
	GhostMesh->SetVisibility(Sim.IsGhostActive());
	if (GhostPath) GhostPath->SetVisibility(Mode == EBoardMode::Build);
	if (!Sim.IsGhostActive()) return;
	const FVector To = GhostLocation(Sim.GetGhostPos());
	GhostFrom = bSnap ? To : GhostTo;
	GhostTo = To;
	if (bSnap) GhostMesh->SetRelativeLocation(To);
}

void ALevelBoard::ResetCrumbleVisuals()
{
	for (const TPair<FIntPoint, TObjectPtr<UStaticMeshComponent>>& It : CrumbleMeshes)
	{
		if (It.Value) It.Value->SetVisibility(true);
	}
}

void ALevelBoard::UpdateDoorVisuals(bool bOpen)
{
	for (UStaticMeshComponent* D : DoorMeshes)
	{
		if (!D) continue;
		D->SetRelativeScale3D(bOpen ? FVector(0.9f, 0.6f, 0.06f) : FVector(0.9f, 0.6f, 0.95f));
		if (UMaterialInstanceDynamic* MID = Cast<UMaterialInstanceDynamic>(D->GetMaterial(0)))
		{
			MID->SetVectorParameterValue(TEXT("Color"), bOpen ? BoardStyle::Good : BoardStyle::Door);
			MID->SetScalarParameterValue(TEXT("Opacity"), bOpen ? 0.25f : 0.6f);
		}
	}
}

void ALevelBoard::HandleStepEvents()
{
	for (const FSimEventRecord& E : Sim.GetStepEvents())
	{
		const FVector At = CellToWorld(E.Cell, 30.f);
		switch (E.Type)
		{
		case ESimEvent::GravityShift:
			SpawnFx(At, PartInfo::Color(EPart::Arrow), 0.3f, 1.6f, 0.35f);
			PlaySound(TEXT("flip"));
			break;
		case ESimEvent::Charged:
			SpawnFx(At, PartInfo::Color(EPart::Phase), 0.3f, 1.4f, 0.35f);
			PlaySound(TEXT("phase"));
			break;
		case ESimEvent::Phased:
			SpawnFx(At, PartInfo::Color(EPart::Phase), 1.0f, 2.2f, 0.5f);
			PlaySound(TEXT("phase"));
			break;
		case ESimEvent::Teleported:
			SpawnFx(At, PartInfo::Color(EPart::Portal), 1.2f, 0.1f, 0.4f);
			PlaySound(TEXT("portal"));
			if (BotVisuals.IsValidIndex(E.BotIndex))
			{
				// Snap: a portal is a cut, not a slide.
				FBotVisual& V = BotVisuals[E.BotIndex];
				const FBotState& B = Sim.GetBots()[E.BotIndex];
				V.ToLoc = BotRestLocation(B);
				V.FromLoc = V.ToLoc;
				V.FromRot = V.ToRot;
			}
			break;
		case ESimEvent::Shrunk:
		case ESimEvent::Grew:
			SpawnFx(At, PartInfo::Color(EPart::Shrink), 0.3f, 1.4f, 0.35f);
			PlaySound(TEXT("shrink"));
			break;
		case ESimEvent::Cloned:
			SpawnFx(At, PartInfo::Color(EPart::Echo), 0.3f, 1.8f, 0.45f);
			PlaySound(TEXT("echo"));
			break;
		case ESimEvent::Docked:
			SpawnFx(At, BoardStyle::Plate, 0.3f, 1.6f, 0.4f);
			PlaySound(TEXT("click"));
			break;
		case ESimEvent::DoorsOpened:
			UpdateDoorVisuals(true);
			for (UStaticMeshComponent* D : DoorMeshes)
			{
				if (D) SpawnFx(D->GetComponentLocation() + FVector(0, 30, 0), BoardStyle::Good, 0.3f, 1.5f, 0.4f);
			}
			break;
		case ESimEvent::Exited:
			SpawnFx(At, BoardStyle::Exit, 0.4f, 3.0f, 0.7f);
			break;
		case ESimEvent::Died:
			SpawnFx(At, BoardStyle::Bad, 0.4f, 2.0f, 0.5f);
			break;
		case ESimEvent::DoorsClosed:
			UpdateDoorVisuals(false);
			PlaySound(TEXT("click"));
			break;
		case ESimEvent::Crumbled:
			if (TObjectPtr<UStaticMeshComponent>* Slab = CrumbleMeshes.Find(E.Cell))
			{
				if (*Slab) (*Slab)->SetVisibility(false);
			}
			SpawnFx(CellToWorld(E.Cell, 0.f), BoardStyle::Crumble, 0.5f, 1.3f, 0.35f);
			PlaySound(TEXT("click"));
			break;
		default:
			break;
		}
	}
}

void ALevelBoard::SpawnFx(const FVector& Loc, const FLinearColor& Color, float StartScale, float EndScale, float Life)
{
	UBeziArtSet* A = Art();
	if (!A) return;
	FFx Fx;
	Fx.Mesh = NewMesh(A->Sphere, A->Ghost, Color, 1.f, &Fx.MID);
	Fx.Mesh->SetWorldLocation(Loc);
	Fx.Mesh->SetWorldScale3D(FVector(StartScale));
	Fx.Mesh->SetCastShadow(false);
	Fx.StartScale = StartScale;
	Fx.EndScale = EndScale;
	Fx.Life = Life;
	Fx.Color = Color;
	Effects.Add(Fx);
}

void ALevelBoard::PlaySound(FName Key) const
{
	UBeziArtSet* A = Art();
	if (!A) return;
	if (const TObjectPtr<USoundBase>* S = A->Sounds.Find(Key))
	{
		if (*S) UGameplayStatics::PlaySound2D(this, *S);
	}
}

void ALevelBoard::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	TimeSeconds += DeltaSeconds;

	// Exit cores pulse; idle couriers breathe in build mode.
	for (UStaticMeshComponent* Core : ExitCores)
	{
		if (Core) Core->SetRelativeScale3D(FVector(0.32f + 0.06f * FMath::Sin(TimeSeconds * 4.f)));
	}

	if (TutorialMarker)
	{
		const bool bShow = Mode == EBoardMode::Build && PlayerParts.Num() == 0;
		TutorialMarker->SetVisibility(bShow);
		if (bShow)
		{
			const float Pulse = 0.5f + 0.5f * FMath::Sin(TimeSeconds * 5.f);
			TutorialMarker->SetRelativeScale3D(FVector(0.8f + 0.15f * Pulse, 0.02f, 0.8f + 0.15f * Pulse));
			if (TutorialMID) TutorialMID->SetScalarParameterValue(TEXT("Opacity"), 0.25f + 0.45f * Pulse);
		}
	}

	// Effects.
	for (int32 i = Effects.Num() - 1; i >= 0; --i)
	{
		FFx& Fx = Effects[i];
		Fx.Age += DeltaSeconds;
		const float T = FMath::Clamp(Fx.Age / Fx.Life, 0.f, 1.f);
		if (Fx.Mesh)
		{
			Fx.Mesh->SetWorldScale3D(FVector(FMath::Lerp(Fx.StartScale, Fx.EndScale, 1.f - FMath::Square(1.f - T))));
			if (Fx.MID) Fx.MID->SetScalarParameterValue(TEXT("Opacity"), 0.6f * (1.f - T));
		}
		if (T >= 1.f)
		{
			if (Fx.Mesh)
			{
				SpawnedComponents.Remove(Fx.Mesh);
				Fx.Mesh->DestroyComponent();
			}
			Effects.RemoveAt(i);
		}
	}

	if (Mode == EBoardMode::Build)
	{
		for (FBotVisual& V : BotVisuals)
		{
			if (V.Body)
			{
				const float Breath = 1.f + 0.03f * FMath::Sin(TimeSeconds * 3.f);
				V.Body->SetRelativeScale3D(FVector(V.ToScale * Breath, V.ToScale, V.ToScale / Breath));
			}
		}
		return;
	}
	if (Mode != EBoardMode::Running)
	{
		return;
	}

	const float Step = StepSeconds / FMath::Max(SpeedMultiplier, 0.1f);
	StepTimer += DeltaSeconds;

	if (Sim.GetResult() != ESimResult::Running)
	{
		// Let the last move finish, then report.
		for (FBotVisual& V : BotVisuals) ApplyBotPose(V, StepTimer / Step);
		if (GhostMesh) GhostMesh->SetRelativeLocation(FMath::Lerp(GhostFrom, GhostTo, FMath::Clamp(StepTimer / Step, 0.f, 1.f)));
		EndDelay += DeltaSeconds;
		if (EndDelay > Step + 0.35f)
		{
			RecordPastRun();
			if (Sim.GetResult() == ESimResult::Won)
			{
				PlaySound(TEXT("win"));
				SetMode(EBoardMode::Won);
			}
			else
			{
				FailReason = Sim.GetFailReason();
				PlaySound(TEXT("fail"));
				SetMode(EBoardMode::Failed);
			}
		}
		return;
	}

	while (StepTimer >= Step && Sim.GetResult() == ESimResult::Running)
	{
		StepTimer -= Step;
		Sim.Step();
		SyncBotVisuals(false);
		SyncGhost(false);
		HandleStepEvents();
		// Used echo splitters dim out.
		for (FPartVisual& V : PartVisuals)
		{
			if (V.Part.Type == EPart::Echo && Sim.IsEchoUsed(V.SimIndex))
			{
				for (UMaterialInstanceDynamic* MID : V.MIDs)
				{
					if (MID) MID->SetScalarParameterValue(TEXT("Glow"), 0.15f);
				}
			}
		}
	}
	for (FBotVisual& V : BotVisuals) ApplyBotPose(V, StepTimer / Step);
	if (GhostMesh) GhostMesh->SetRelativeLocation(FMath::Lerp(GhostFrom, GhostTo, FMath::Clamp(StepTimer / Step, 0.f, 1.f)));
}
