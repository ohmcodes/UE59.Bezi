#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "LevelBoard.h"
#include "WorkshopPlayerController.generated.h"

class SWorkshopHUD;
class AProtoBoard;
class UBeziSaveGame;

UENUM()
enum class EWorkshopScreen : uint8
{
	Title,
	LevelSelect,
	HowTo,
	Credits,
	Playing,
	Prototypes,
	ProtoPlaying,
};

/**
 * Owns the game flow: screens, level loading, mouse building, keyboard shortcuts and progress saving.
 * The HUD (SWorkshopHUD, Slate built in code) reads state from here and calls back into it.
 */
UCLASS()
class BEZI_API AWorkshopPlayerController : public APlayerController
{
	GENERATED_BODY()
public:
	AWorkshopPlayerController();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void PlayerTick(float DeltaTime) override;

	// --- Flow (called by the HUD)
	void ShowScreen(EWorkshopScreen Screen);
	EWorkshopScreen GetScreen() const { return Screen; }
	void PlayLevel(int32 Index);
	void NextLevel();
	void ToggleRun();
	void ResetMachine();
	void CycleSpeed();
	void SelectPart(EPart Part);
	/** Pressing a tray button: selects the part, and dragging onto the board places it where the mouse is released. */
	void BeginTrayDrag(EPart Part);

	// --- Prototype lab (10 standalone mini-games, see Proto/ProtoGame.h)
	void OpenPrototype(int32 Index);
	AProtoBoard* GetProto() const { return Proto; }
	void ToggleProtoRun();
	void SelectProtoTool(int32 Tool);
	void ClearProto();
	void CycleProtoSpeed();

	// --- State (read by the HUD)
	ALevelBoard* GetBoard() const { return Board; }
	int32 GetLevelIndex() const { return LevelIndex; }
	int32 GetLevelCount() const;
	EPart GetSelectedPart() const { return SelectedPart; }
	FIntPoint GetPlacementDir() const { return PlacementDir; }
	bool IsCompleted(int32 Index) const;
	int32 GetBestParts(int32 Index) const;
	int32 GetParParts(int32 Index) const;
	int32 GetCompletedCount() const;
	FText GetStatusText() const { return StatusText; }
	bool IsLastLevel() const { return LevelIndex >= GetLevelCount() - 1; }

private:
	void HandleModeChanged(EBoardMode Mode);
	void UpdateHover();
	void HandleClick(bool bRight);
	bool GetMouseCell(FIntPoint& OutCell) const;
	void SetStatus(const FText& Text) { StatusText = Text; }
	void LoadProgress();
	void SaveProgress();
	void RefreshHUD();

	/** -BeziShots[=1,4,12]: plays the reference solutions and saves screenshots to Saved/Shots, then quits. */
	void TickShotMode(float DeltaTime);
	void ApplyReferenceSolution();
	void TakeShot(const FString& Name);
	bool bShotMode = false;

	/** -BeziInputTest: drives the real Slate/viewport input path with synthetic clicks and keys, logs PASS/FAIL, quits. */
	void TickInputTest(float DeltaTime);
	void SynthClickAbsolute(const FVector2D& Abs, bool bRight = false);
	bool SynthClickButton(const FString& LabelPrefix);
	bool SynthClickCell(const FIntPoint& Cell);
	void SynthKey(const FKey& Key);
	/** Half a click on a cell (for drag tests): mouse down, or move + mouse up. */
	bool SynthMouseCell(const FIntPoint& Cell, bool bDown);
	void SynthMouseAbsolute(const FVector2D& Abs, bool bDown);
	bool CellToAbsolute(const FIntPoint& Cell, FVector2D& OutAbs) const;
	void Check(bool bOk, const TCHAR* What);
	bool bInputTest = false;
	int32 InputPhase = 0;
	float InputTimer = 0.f;
	int32 InputFailures = 0;
	TArray<int32> ShotLevels;
	int32 ShotCursor = 0;
	int32 ShotPhase = 0;
	float ShotTimer = 0.f;

	void HandleProtoInput();
	bool GetProtoMouseCell(FIntPoint& OutCell) const;
	/** -BeziProtoShots: solves every prototype on screen, saving screenshots to Saved/Shots, then quits. */
	void TickProtoShots(float DeltaTime);
	bool bProtoShots = false;
	int32 ProtoShotCursor = 0;
	int32 ProtoShotPhase = 0;
	float ProtoShotTimer = 0.f;
	FVector2D LastProtoViewportSize = FVector2D::ZeroVector;

	/**
	 * -BeziCapture=L12 (level 12) or -BeziCapture=P2 (prototype 2): records every frame to Saved/Capture/<tag>/ while the
	 * reference solution is built one part at a time and then run. Use with -benchmark -fps=15 for a steady frame rate.
	 */
	void TickCapture(float DeltaTime);
	void CaptureFrame();
	bool bCapture = false;
	bool bCaptureProto = false;
	int32 CaptureIndex = 0;
	int32 CapturePhase = 0;
	int32 CaptureFrameNum = 0;
	float CaptureTimer = 0.f;
	FString CaptureTag;
	TArray<FPlacedPart> CaptureParts;
	TArray<TPair<FIntPoint, int32>> CaptureProtoParts;

	UPROPERTY(Transient) TObjectPtr<AProtoBoard> Proto;
	UPROPERTY(Transient) TObjectPtr<ALevelBoard> Board;
	UPROPERTY(Transient) TObjectPtr<UBeziSaveGame> Save;

	TSharedPtr<SWorkshopHUD> HUD;
	EWorkshopScreen Screen = EWorkshopScreen::Title;
	int32 LevelIndex = 0;
	EPart SelectedPart = EPart::None;
	FIntPoint PlacementDir = FIntPoint(0, 1);
	FText StatusText;
	FVector2D LastViewportSize = FVector2D::ZeroVector;

	/** Drag and drop: pressing on a placed part picks it up; releasing on another cell drops it there. */
	void HandleDragRelease();
	bool bTrayDrag = false;
	/** -BeziThumbs: renders every level's empty board with the HUD hidden (Saved/Shots/thumb_NN.png), then quits. */
	void TickThumbs(float DeltaTime);
	bool bThumbs = false;
	int32 ThumbCursor = 0;
	int32 ThumbPhase = 0;
	float ThumbTimer = 0.f;
	bool bDragging = false;
	FIntPoint DragFrom = FIntPoint::ZeroValue;
	FIntPoint DragDir = FIntPoint(0, 1);
};
