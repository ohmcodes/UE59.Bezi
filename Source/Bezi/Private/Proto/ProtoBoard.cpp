#include "Proto/ProtoBoard.h"

#include "BeziArtSet.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/SoundBase.h"

namespace
{
	constexpr float CellSize = 100.f;
	const FLinearColor Paper(0.018f, 0.075f, 0.24f);
	const FLinearColor GridLine(0.25f, 0.55f, 1.0f);
}

AProtoBoard::AProtoBoard()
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
	// Lit by ALevelBoard's directional light (directional lights reach the whole world).
}

void AProtoBoard::Load(int32 InIndex)
{
	Index = InIndex;
	Game = ProtoLibrary::Create(InIndex);
	StepTimer = 0.f;
	LastState = EProtoState::Build;
	bHover = false;
	BuildBackdrop();
	OnStateChanged.Broadcast();
}

void AProtoBoard::BuildBackdrop()
{
	for (UActorComponent* C : BackdropComponents)
	{
		if (C)
		{
			Spawned.Remove(C);
			C->DestroyComponent();
		}
	}
	BackdropComponents.Reset();
	UBeziArtSet* A = UBeziArtSet::Get();
	if (!A || !Game) return;

	const int32 W = Game->Width;
	const int32 H = Game->Height;
	const float C = CellSize;

	auto Make = [&](UStaticMeshComponent* M, const FLinearColor& Color, float Glow)
	{
		M->SetStaticMesh(A->Cube);
		M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		M->SetMobility(EComponentMobility::Movable);
		M->SetupAttachment(Root);
		M->SetCastShadow(false);
		M->RegisterComponent();
		UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(A->Glow, M);
		MID->SetVectorParameterValue(TEXT("Color"), Color);
		MID->SetScalarParameterValue(TEXT("Glow"), Glow);
		M->SetMaterial(0, MID);
		Spawned.Add(M);
		BackdropComponents.Add(M);
	};

	UStaticMeshComponent* PaperMesh = NewObject<UStaticMeshComponent>(this);
	Make(PaperMesh, Paper, 1.f);
	PaperMesh->SetRelativeLocation(FVector((W - 1) * C * 0.5f, -90.f, (H - 1) * C * 0.5f));
	PaperMesh->SetRelativeScale3D(FVector(W + 60, 0.02f, H + 60));

	UInstancedStaticMeshComponent* Lines = NewObject<UInstancedStaticMeshComponent>(this);
	Make(Lines, GridLine, 0.35f);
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

void AProtoBoard::FitCamera(float ViewportAspect)
{
	if (!Game) return;
	const float C = CellSize;
	const float W = Game->Width * C + 2.f * C;
	const float H = Game->Height * C + 5.2f * C; // room for the HUD: card on top, tools at the bottom
	const float HalfFovRad = FMath::DegreesToRadians(Camera->FieldOfView * 0.5f);
	const float Aspect = FMath::Max(ViewportAspect, 0.5f);
	const float DistForW = (W * 0.5f) / FMath::Tan(HalfFovRad);
	const float DistForH = (H * 0.5f) / (FMath::Tan(HalfFovRad) / Aspect);
	const float Dist = FMath::Max(DistForW, DistForH) + 50.f;
	const FVector Center((Game->Width - 1) * C * 0.5f, 0.f, (Game->Height - 1) * C * 0.5f + 0.5f * C);
	Camera->SetRelativeLocation(Center + FVector(0.f, Dist, 0.f));
	Camera->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
}

FIntPoint AProtoBoard::WorldToCell(const FVector& World) const
{
	const FVector Local = World - GetActorLocation();
	return FIntPoint(FMath::RoundToInt(Local.X / CellSize), FMath::RoundToInt(Local.Z / CellSize));
}

void AProtoBoard::ToggleRun()
{
	if (!Game) return;
	if (Game->GetState() == EProtoState::Build)
	{
		Game->Run();
		StepTimer = 0.f;
	}
	else
	{
		Game->Stop();
	}
	PlaySounds();
	LastState = Game->GetState();
	OnStateChanged.Broadcast();
}

void AProtoBoard::Click(const FIntPoint& Cell, bool bRight)
{
	if (Game && Game->Click(Cell, bRight))
	{
		PlaySounds();
	}
}

void AProtoBoard::ClearBuild()
{
	if (Game) Game->ClearBuild();
}

void AProtoBoard::PlaySounds()
{
	if (!Game) return;
	UBeziArtSet* A = UBeziArtSet::Get();
	TSet<FName> Played;
	for (const FName& Key : Game->Sounds)
	{
		if (Played.Contains(Key) || !A) continue;
		Played.Add(Key);
		if (const TObjectPtr<USoundBase>* S = A->Sounds.Find(Key))
		{
			if (*S) UGameplayStatics::PlaySound2D(this, *S);
		}
	}
	Game->Sounds.Reset();
}

AProtoBoard::FPoolItem& AProtoBoard::Acquire(EProtoMesh Mesh, EProtoMat Mat, int32& Cursor)
{
	TArray<FPoolItem>& Pool = Pools[(int32)Mesh][(int32)Mat];
	if (Cursor >= Pool.Num())
	{
		UBeziArtSet* A = UBeziArtSet::Get();
		FPoolItem Item;
		UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(this);
		UStaticMesh* MeshAsset = nullptr;
		switch (Mesh)
		{
		case EProtoMesh::Cube: MeshAsset = A ? A->Cube : nullptr; break;
		case EProtoMesh::Sphere: MeshAsset = A ? A->Sphere : nullptr; break;
		case EProtoMesh::Cylinder: MeshAsset = A ? A->Cylinder : nullptr; break;
		case EProtoMesh::Cone: MeshAsset = A ? A->Cone : nullptr; break;
		}
		UMaterialInterface* MatAsset = nullptr;
		if (A) MatAsset = Mat == EProtoMat::Solid ? A->Solid : (Mat == EProtoMat::Glow ? A->Glow : A->Ghost);
		M->SetStaticMesh(MeshAsset);
		M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		M->SetMobility(EComponentMobility::Movable);
		M->SetupAttachment(Root);
		M->SetCastShadow(Mat == EProtoMat::Solid);
		M->RegisterComponent();
		if (MatAsset)
		{
			Item.MID = UMaterialInstanceDynamic::Create(MatAsset, M);
			M->SetMaterial(0, Item.MID);
		}
		Item.Mesh = M;
		Spawned.Add(M);
		Pool.Add(Item);
	}
	return Pool[Cursor++];
}

void AProtoBoard::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Time += DeltaSeconds;
	if (!Game) return;

	if (Game->GetState() == EProtoState::Running)
	{
		StepTimer += DeltaSeconds * Speed;
		int32 Guard = 0;
		while (StepTimer >= Game->StepSeconds && Game->GetState() == EProtoState::Running && Guard++ < 64)
		{
			StepTimer -= Game->StepSeconds;
			Game->Tick();
		}
	}
	PlaySounds();
	if (Game->GetState() != LastState)
	{
		LastState = Game->GetState();
		OnStateChanged.Broadcast();
	}

	Shapes.Reset();
	Game->Draw(Shapes, Time);
	if (bHover && Game->GetState() == EProtoState::Build && Game->InBounds(HoverCell))
	{
		FProtoShape S;
		S.Mat = EProtoMat::Ghost;
		S.Loc = FVector(HoverCell.X, -0.5f, HoverCell.Y);
		S.Scale = FVector(0.96f, 0.02f, 0.96f);
		S.Color = Game->Tools.IsValidIndex(Game->SelectedTool) ? Game->Tools[Game->SelectedTool].Color : FLinearColor::White;
		S.Glow = 0.35f;
		Shapes.Add(S);
	}

	int32 Cursors[4][3] = {};
	for (const FProtoShape& S : Shapes)
	{
		FPoolItem& Item = Acquire(S.Mesh, S.Mat, Cursors[(int32)S.Mesh][(int32)S.Mat]);
		if (!Item.Mesh) continue;
		Item.Mesh->SetRelativeLocation(S.Loc * CellSize);
		Item.Mesh->SetRelativeRotation(S.Rot);
		Item.Mesh->SetRelativeScale3D(S.Scale);
		Item.Mesh->SetVisibility(true);
		if (Item.MID)
		{
			Item.MID->SetVectorParameterValue(TEXT("Color"), S.Color);
			Item.MID->SetScalarParameterValue(S.Mat == EProtoMat::Ghost ? FName(TEXT("Opacity")) : FName(TEXT("Glow")), S.Glow);
		}
	}
	for (int32 m = 0; m < 4; ++m)
	{
		for (int32 t = 0; t < 3; ++t)
		{
			TArray<FPoolItem>& Pool = Pools[m][t];
			for (int32 i = Cursors[m][t]; i < Pool.Num(); ++i)
			{
				if (Pool[i].Mesh && Pool[i].Mesh->IsVisible()) Pool[i].Mesh->SetVisibility(false);
			}
		}
	}
}
