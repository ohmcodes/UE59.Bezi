#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Proto/ProtoGame.h"
#include "ProtoBoard.generated.h"

class UCameraComponent;
class UStaticMeshComponent;
class UMaterialInstanceDynamic;

/**
 * Renders and runs one prototype (FProtoGame). Each frame the game returns a list of primitive shapes and the board
 * maps them onto a pool of mesh components, so a prototype never touches actors or components itself.
 * One cell = 100 units, same layout and camera as ALevelBoard (board in the Y = 0 plane, camera on +Y).
 */
UCLASS()
class BEZI_API AProtoBoard : public AActor
{
	GENERATED_BODY()
public:
	AProtoBoard();
	virtual void Tick(float DeltaSeconds) override;

	void Load(int32 Index);
	FProtoGame* GetGame() const { return Game.Get(); }
	int32 GetIndex() const { return Index; }

	/** Build -> run; anything else -> back to build. */
	void ToggleRun();
	void Click(const FIntPoint& Cell, bool bRight);
	void ClearBuild();
	void SetHover(const FIntPoint& Cell, bool bShow) { HoverCell = Cell; bHover = bShow; }
	void SetSpeed(float S) { Speed = S; }
	float GetSpeed() const { return Speed; }

	FIntPoint WorldToCell(const FVector& World) const;
	bool IsInside(const FIntPoint& Cell) const { return Game && Game->InBounds(Cell); }
	void FitCamera(float ViewportAspect);
	UCameraComponent* GetCamera() const { return Camera; }

	DECLARE_MULTICAST_DELEGATE(FOnProtoStateChanged);
	FOnProtoStateChanged OnStateChanged;

private:
	struct FPoolItem
	{
		UStaticMeshComponent* Mesh = nullptr;
		UMaterialInstanceDynamic* MID = nullptr;
	};

	void BuildBackdrop();
	FPoolItem& Acquire(EProtoMesh Mesh, EProtoMat Mat, int32& Cursor);
	void PlaySounds();

	UPROPERTY() TObjectPtr<USceneComponent> Root;
	UPROPERTY() TObjectPtr<UCameraComponent> Camera;
	/** Every component this board spawned (keeps them referenced). */
	UPROPERTY(Transient) TArray<TObjectPtr<UActorComponent>> Spawned;
	UPROPERTY(Transient) TArray<TObjectPtr<UActorComponent>> BackdropComponents;

	TArray<FPoolItem> Pools[4][3];
	TUniquePtr<FProtoGame> Game;
	TArray<FProtoShape> Shapes;
	int32 Index = INDEX_NONE;
	float StepTimer = 0.f;
	float Speed = 1.f;
	float Time = 0.f;
	EProtoState LastState = EProtoState::Build;
	FIntPoint HoverCell = FIntPoint::ZeroValue;
	bool bHover = false;
};
