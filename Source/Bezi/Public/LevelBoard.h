#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BoardSim.h"
#include "LevelBoard.generated.h"

class UStaticMeshComponent;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UStaticMesh;
class UMaterialInterface;
class UCameraComponent;
class UBeziArtSet;

UENUM()
enum class EBoardMode : uint8
{
	Build,
	Running,
	Won,
	Failed,
};

/** Why a placement was refused (shown in the status line). */
enum class EPlaceResult : uint8 { Ok, NotEmpty, NoneLeft, OutOfBounds, Locked };

DECLARE_MULTICAST_DELEGATE_OneParam(FOnBoardModeChanged, EBoardMode);

/**
 * Visual + interactive layer over FBoardSim. Owns the camera, renders the grid as a sheet of blueprint paper,
 * lets the player place parts in Build mode and plays the simulation back with interpolation in Running mode.
 * One cell = 100 units. World X = cell X, world Z = cell Y, the board lies in the Y = 0 plane facing +Y (camera on +Y looking -Y, so screen-right is +X).
 */
UCLASS()
class BEZI_API ALevelBoard : public AActor
{
	GENERATED_BODY()
public:
	ALevelBoard();

	virtual void Tick(float DeltaSeconds) override;

	void LoadLevel(const FLevelDef& Level);
	const FLevelDef& GetLevel() const { return Level; }

	// --- Build mode
	EPlaceResult CanPlace(EPart Part, const FIntPoint& Cell) const;
	EPlaceResult PlacePart(EPart Part, const FIntPoint& Cell, const FIntPoint& Dir);
	/** Removes the player part at Cell. Returns its type, or None. */
	EPart RemovePartAt(const FIntPoint& Cell, FPlacedPart* OutPart = nullptr);
	/** Rotates a player arrow at Cell clockwise. Returns true if there was one. */
	bool RotateArrowAt(const FIntPoint& Cell);
	void ClearPlayerParts();
	int32 GetRemaining(EPart Part) const;
	int32 GetPlayerPartCount() const { return PlayerParts.Num(); }
	bool HasPlayerPartAt(const FIntPoint& Cell) const;
	void SetHover(const FIntPoint& Cell, bool bValid, EPart Part, const FIntPoint& Dir);
	void ClearHover();

	// --- Run mode
	void StartRun();
	void StopRun();
	EBoardMode GetMode() const { return Mode; }
	const FString& GetFailReason() const { return FailReason; }
	int32 GetStepCount() const { return Sim.GetStepCount(); }
	void SetSpeed(float InMultiplier) { SpeedMultiplier = InMultiplier; }
	float GetSpeed() const { return SpeedMultiplier; }

	FIntPoint WorldToCell(const FVector& World) const;
	FVector CellToWorld(const FIntPoint& Cell, float Depth = 0.f) const;
	bool IsInside(const FIntPoint& Cell) const { return Cell.X >= 0 && Cell.Y >= 0 && Cell.X < Level.Width() && Cell.Y < Level.Height(); }

	UCameraComponent* GetCamera() const { return Camera; }

	/** Past Self levels: steps recorded from the last run (0 when there is no ghost yet). */
	int32 GetPastTrailLength() const { return PastTrail.Num(); }
	bool IsPastSelfLevel() const { return Level.bPastSelf; }
	/** Records a past run instantly (no playback) from the level's PastSolution. For screenshots, captures and tests. */
	void PrimePastSelf();
	void FitCamera(float ViewportAspect);

	FOnBoardModeChanged OnModeChanged;

	/** Seconds per sim step at 1x speed. */
	UPROPERTY(EditAnywhere, Category = "Board")
	float StepSeconds = 0.2f;

private:
	struct FBotVisual
	{
		TObjectPtr<UStaticMeshComponent> Body;
		TObjectPtr<UStaticMeshComponent> Eye;
		TObjectPtr<UStaticMeshComponent> Antenna;
		/** More mascot pieces (eye slits on both faces), destroyed with the body. */
		TArray<TObjectPtr<UStaticMeshComponent>> Extras;
		TObjectPtr<UMaterialInstanceDynamic> BodyMID;
		FVector FromLoc;
		FVector ToLoc;
		FQuat FromRot;
		FQuat ToRot;
		float FromScale = 1.f;
		float ToScale = 1.f;
		bool bWasActive = true;
		float DeathTime = -1.f;
	};

	struct FPartVisual
	{
		TArray<TObjectPtr<UStaticMeshComponent>> Meshes;
		TArray<TObjectPtr<UMaterialInstanceDynamic>> MIDs;
		FPlacedPart Part;
		int32 SimIndex = INDEX_NONE;
	};

	struct FFx
	{
		TObjectPtr<UStaticMeshComponent> Mesh;
		TObjectPtr<UMaterialInstanceDynamic> MID;
		float Age = 0.f;
		float Life = 0.4f;
		float StartScale = 0.2f;
		float EndScale = 1.4f;
		FLinearColor Color;
	};

	UBeziArtSet* Art() const;
	UStaticMeshComponent* NewMesh(UStaticMesh* Mesh, UMaterialInterface* Mat, const FLinearColor& Color, float Glow,
		TObjectPtr<UMaterialInstanceDynamic>* OutMID = nullptr);
	UInstancedStaticMeshComponent* NewISM(UStaticMesh* Mesh, UMaterialInterface* Mat, const FLinearColor& Color, float Glow);
	void ClearVisuals();
	void BuildStaticVisuals();
	void RebuildPartVisuals();
	FPartVisual MakePartVisual(const FPlacedPart& Part, bool bGhost);
	void SyncBotVisuals(bool bSnap);
	void ApplyBotPose(FBotVisual& V, float Alpha);
	void SpawnFx(const FVector& Loc, const FLinearColor& Color, float StartScale, float EndScale, float Life);
	void HandleStepEvents();
	void PlaySound(FName Key) const;
	void SetMode(EBoardMode NewMode);
	void UpdateDoorVisuals(bool bOpen);
	static FQuat BotRotation(const FIntPoint& Gravity, const FIntPoint& Walk);
	/** Where a courier mesh sits in its cell: small couriers rest on their floor. */
	static FVector BotRestLocation(const FBotState& B);

	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> Root;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UCameraComponent> Camera;
	UPROPERTY(Transient) TArray<TObjectPtr<UActorComponent>> SpawnedComponents;

	FLevelDef Level;
	TArray<ETile> Tiles;
	FIntPoint StartCell;
	FIntPoint StartWalk;
	TArray<FPlacedPart> LockedParts;
	TArray<FPlacedPart> PlayerParts;

	FBoardSim Sim;
	EBoardMode Mode = EBoardMode::Build;
	FString FailReason;
	float StepTimer = 0.f;
	float SpeedMultiplier = 1.f;
	float TimeSeconds = 0.f;
	float EndDelay = 0.f;

	TArray<FPartVisual> PartVisuals;
	TArray<FBotVisual> BotVisuals;
	TArray<FFx> Effects;
	TArray<TObjectPtr<UStaticMeshComponent>> DoorMeshes;
	TArray<TObjectPtr<UStaticMeshComponent>> ExitCores;
	FPartVisual HoverVisual;
	TObjectPtr<UStaticMeshComponent> HoverCell;
	TObjectPtr<UMaterialInstanceDynamic> HoverCellMID;
	/** Level 02 only: pulses on the first cell of the reference solution until the player places a part. */
	TObjectPtr<UStaticMeshComponent> TutorialMarker;
	/** One mesh per crumbling floor so it can vanish when it breaks. */
	TMap<FIntPoint, TObjectPtr<UStaticMeshComponent>> CrumbleMeshes;
	void ResetCrumbleVisuals();

	// Past Self
	TArray<FIntPoint> PastTrail;
	TObjectPtr<UStaticMeshComponent> GhostMesh;
	TObjectPtr<UInstancedStaticMeshComponent> GhostPath;
	FVector GhostFrom = FVector::ZeroVector;
	FVector GhostTo = FVector::ZeroVector;
	void RecordPastRun();
	void RebuildGhostVisuals();
	void SyncGhost(bool bSnap);
	FVector GhostLocation(const FIntPoint& Cell) const;
	TObjectPtr<UMaterialInstanceDynamic> TutorialMID;
};
