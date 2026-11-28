#include "WorkshopPlayerController.h"

#include "BeziArtSet.h"
#include "BeziSaveGame.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "Sound/SoundBase.h"
#include "UnrealClient.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Kismet/GameplayStatics.h"
#include "LevelLibrary.h"
#include "WorkshopHUD.h"
#include "Widgets/SWeakWidget.h"

#define LOCTEXT_NAMESPACE "Workshop"

AWorkshopPlayerController::AWorkshopPlayerController()
{
	bShowMouseCursor = true;
	bEnableClickEvents = false;
	DefaultMouseCursor = EMouseCursor::Default;
}

void AWorkshopPlayerController::BeginPlay()
{
	Super::BeginPlay();
	if (!IsLocalController())
	{
		return;
	}

	LoadProgress();

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Board = GetWorld()->SpawnActor<ALevelBoard>(ALevelBoard::StaticClass(), FTransform::Identity, Params);
	Board->OnModeChanged.AddUObject(this, &AWorkshopPlayerController::HandleModeChanged);
	SetViewTarget(Board);

	FInputModeGameAndUI Mode;
	Mode.SetHideCursorDuringCapture(false);
	Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(Mode);

	if (GEngine && GEngine->GameViewport)
	{
		HUD = SNew(SWorkshopHUD).Owner(this);
		GEngine->GameViewport->AddViewportWidgetContent(HUD.ToSharedRef(), 10);
	}

	// The title screen plays over the first level, so the workshop is visible behind the menu.
	LevelIndex = 0;
	Board->LoadLevel(LevelLibrary::GetLevels()[0]);
	ShowScreen(EWorkshopScreen::Title);

	bInputTest = FParse::Param(FCommandLine::Get(), TEXT("BeziInputTest"));

	FString ShotArg;
	if (FParse::Value(FCommandLine::Get(), TEXT("BeziShots="), ShotArg, false) || FParse::Param(FCommandLine::Get(), TEXT("BeziShots")))
	{
		bShotMode = true;
		TArray<FString> Parts;
		ShotArg.ParseIntoArray(Parts, TEXT(","));
		if (Parts.Num() <= 1) ShotArg.ParseIntoArray(Parts, TEXT("+"));
		for (const FString& P : Parts) ShotLevels.Add(FCString::Atoi(*P) - 1);
		if (ShotLevels.Num() == 0)
		{
			for (int32 i = 0; i < GetLevelCount(); ++i) ShotLevels.Add(i);
		}
	}

	// Looping music (synthesized by Tools/Python/synth_sounds.py). On the web it starts after the first click.
	if (UBeziArtSet* Art = UBeziArtSet::Get())
	{
		if (const TObjectPtr<USoundBase>* Music = Art->Sounds.Find(TEXT("music")))
		{
			if (*Music) UGameplayStatics::SpawnSound2D(this, *Music, 1.f, 1.f, 0.f, nullptr, true, false);
		}
	}
}

void AWorkshopPlayerController::EndPlay(const EEndPlayReason::Type Reason)
{
	if (HUD.IsValid() && GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(HUD.ToSharedRef());
	}
	HUD.Reset();
	Super::EndPlay(Reason);
}

int32 AWorkshopPlayerController::GetLevelCount() const
{
	return LevelLibrary::GetLevels().Num();
}

// ---------------------------------------------------------------------------------------------------------------------
// Flow

void AWorkshopPlayerController::ShowScreen(EWorkshopScreen NewScreen)
{
	Screen = NewScreen;
	if (Board && Screen != EWorkshopScreen::Playing)
	{
		Board->StopRun();
		Board->ClearHover();
	}
	RefreshHUD();
}

void AWorkshopPlayerController::PlayLevel(int32 Index)
{
	const TArray<FLevelDef>& Levels = LevelLibrary::GetLevels();
	if (!Levels.IsValidIndex(Index) || !Board)
	{
		return;
	}
	LevelIndex = Index;
	Board->LoadLevel(Levels[Index]);
	LastViewportSize = FVector2D::ZeroVector; // force a camera refit
	SelectedPart = EPart::None;
	for (int32 P = 1; P < (int32)EPart::Count; ++P)
	{
		if (Board->GetRemaining((EPart)P) > 0)
		{
			SelectedPart = (EPart)P;
			break;
		}
	}
	PlacementDir = BoardDirs::Up;
	SetStatus(SelectedPart != EPart::None ? PartInfo::Description(SelectedPart) : LOCTEXT("NoParts", "No parts needed. Press RUN."));
	ShowScreen(EWorkshopScreen::Playing);
}

void AWorkshopPlayerController::NextLevel()
{
	if (IsLastLevel())
	{
		ShowScreen(EWorkshopScreen::Credits);
		return;
	}
	PlayLevel(LevelIndex + 1);
}

void AWorkshopPlayerController::ToggleRun()
{
	if (!Board || Screen != EWorkshopScreen::Playing) return;
	if (Board->GetMode() == EBoardMode::Build)
	{
		Board->StartRun();
	}
	else
	{
		Board->StopRun();
	}
}

void AWorkshopPlayerController::ResetMachine()
{
	if (!Board) return;
	Board->StopRun();
	Board->ClearPlayerParts();
	SetStatus(LOCTEXT("Cleared", "Machine cleared. All parts are back in the tray."));
	RefreshHUD();
}

void AWorkshopPlayerController::CycleSpeed()
{
	if (!Board) return;
	const float S = Board->GetSpeed();
	Board->SetSpeed(S < 1.5f ? 2.f : (S < 3.f ? 4.f : 1.f));
}

void AWorkshopPlayerController::SelectPart(EPart Part)
{
	if (!Board || Board->GetLevel().TrayCount(Part) <= 0) return;
	SelectedPart = Part;
	SetStatus(PartInfo::Description(Part));
}

void AWorkshopPlayerController::HandleModeChanged(EBoardMode Mode)
{
	if (Mode == EBoardMode::Won)
	{
		const FLevelDef& L = Board->GetLevel();
		if (Save && !bShotMode && !bInputTest)
		{
			Save->Completed.AddUnique(L.Id);
			int32& Best = Save->BestParts.FindOrAdd(L.Id, MAX_int32);
			Best = FMath::Min(Best, Board->GetPlayerPartCount());
			SaveProgress();
		}
	}
	else if (Mode == EBoardMode::Failed)
	{
		SetStatus(FText::FromString(Board->GetFailReason()));
	}
	else if (Mode == EBoardMode::Running)
	{
		SetStatus(LOCTEXT("Running", "Running. Press Space to stop and tweak your machine."));
	}
	else if (Mode == EBoardMode::Build && SelectedPart != EPart::None)
	{
		SetStatus(PartInfo::Description(SelectedPart));
	}
	RefreshHUD();
}

void AWorkshopPlayerController::RefreshHUD()
{
	if (HUD.IsValid())
	{
		HUD->Rebuild();
	}
}

// ---------------------------------------------------------------------------------------------------------------------
// Progress

void AWorkshopPlayerController::LoadProgress()
{
	if (UGameplayStatics::DoesSaveGameExist(UBeziSaveGame::Slot, 0))
	{
		Save = Cast<UBeziSaveGame>(UGameplayStatics::LoadGameFromSlot(UBeziSaveGame::Slot, 0));
	}
	if (!Save)
	{
		Save = Cast<UBeziSaveGame>(UGameplayStatics::CreateSaveGameObject(UBeziSaveGame::StaticClass()));
	}
}

void AWorkshopPlayerController::SaveProgress()
{
	if (Save)
	{
		UGameplayStatics::SaveGameToSlot(Save, UBeziSaveGame::Slot, 0);
	}
}

bool AWorkshopPlayerController::IsCompleted(int32 Index) const
{
	const TArray<FLevelDef>& Levels = LevelLibrary::GetLevels();
	return Save && Levels.IsValidIndex(Index) && Save->Completed.Contains(Levels[Index].Id);
}

int32 AWorkshopPlayerController::GetBestParts(int32 Index) const
{
	const TArray<FLevelDef>& Levels = LevelLibrary::GetLevels();
	if (!Save || !Levels.IsValidIndex(Index)) return INDEX_NONE;
	const int32* Best = Save->BestParts.Find(Levels[Index].Id);
	return Best ? *Best : INDEX_NONE;
}

int32 AWorkshopPlayerController::GetParParts(int32 Index) const
{
	const TArray<FLevelDef>& Levels = LevelLibrary::GetLevels();
	return Levels.IsValidIndex(Index) ? FBoardSim::ParseSolution(Levels[Index]).Num() : 0;
}

int32 AWorkshopPlayerController::GetCompletedCount() const
{
	return Save ? Save->Completed.Num() : 0;
}

// ---------------------------------------------------------------------------------------------------------------------
// Input

bool AWorkshopPlayerController::GetMouseCell(FIntPoint& OutCell) const
{
	FVector Origin, Dir;
	if (!Board || !DeprojectMousePositionToWorld(Origin, Dir) || FMath::IsNearlyZero(Dir.Y))
	{
		return false;
	}
	const float T = (Board->GetActorLocation().Y - Origin.Y) / Dir.Y;
	if (T <= 0.f) return false;
	OutCell = Board->WorldToCell(Origin + Dir * T);
	return Board->IsInside(OutCell);
}

void AWorkshopPlayerController::UpdateHover()
{
	if (!Board || Screen != EWorkshopScreen::Playing || Board->GetMode() != EBoardMode::Build || SWorkshopHUD::IsPointerOverUI())
	{
		if (Board) Board->ClearHover();
		return;
	}
	FIntPoint Cell;
	if (!GetMouseCell(Cell))
	{
		Board->ClearHover();
		return;
	}
	if (Board->HasPlayerPartAt(Cell))
	{
		Board->SetHover(Cell, true, EPart::None, PlacementDir);
		return;
	}
	const bool bValid = SelectedPart != EPart::None && Board->CanPlace(SelectedPart, Cell) == EPlaceResult::Ok;
	Board->SetHover(Cell, bValid, bValid ? SelectedPart : EPart::None, PlacementDir);
}

void AWorkshopPlayerController::HandleClick(bool bRight)
{
	if (!Board || Screen != EWorkshopScreen::Playing || Board->GetMode() != EBoardMode::Build || SWorkshopHUD::IsPointerOverUI())
	{
		return;
	}
	FIntPoint Cell;
	if (!GetMouseCell(Cell)) return;

	if (bRight)
	{
		if (!Board->RotateArrowAt(Cell))
		{
			if (Board->RemovePartAt(Cell) != EPart::None)
			{
				SetStatus(LOCTEXT("Removed", "Part returned to the tray."));
			}
		}
		RefreshHUD();
		return;
	}

	if (Board->HasPlayerPartAt(Cell))
	{
		// Pick it back up so it can be re-placed (and select that part type).
		FPlacedPart Removed;
		const EPart Picked = Board->RemovePartAt(Cell, &Removed);
		if (Picked != EPart::None)
		{
			SelectedPart = Picked;
			if (Picked == EPart::Arrow) PlacementDir = Removed.Dir;
			SetStatus(LOCTEXT("PickedUp", "Picked up. Click an empty cell to place it again."));
		}
		RefreshHUD();
		return;
	}

	if (SelectedPart == EPart::None) return;
	switch (Board->PlacePart(SelectedPart, Cell, PlacementDir))
	{
	case EPlaceResult::Ok:
		if (SelectedPart == EPart::Arrow)
		{
			SetStatus(LOCTEXT("PlacedArrow", "Right-click the arrow (or press R) to rotate it."));
		}
		else if (SelectedPart == EPart::Portal && (Board->GetLevel().TrayCount(EPart::Portal) - Board->GetRemaining(EPart::Portal)) % 2 == 1)
		{
			SetStatus(LOCTEXT("PortalHalf", "Portals work in pairs. Place the other end."));
		}
		else
		{
			SetStatus(PartInfo::Description(SelectedPart));
		}
		if (Board->GetRemaining(SelectedPart) <= 0)
		{
			// Auto-select the next part type that still has stock.
			for (int32 P = 1; P < (int32)EPart::Count; ++P)
			{
				if (Board->GetRemaining((EPart)P) > 0) { SelectedPart = (EPart)P; break; }
			}
		}
		break;
	case EPlaceResult::NoneLeft: SetStatus(LOCTEXT("NoneLeft", "None of those left in the tray.")); break;
	case EPlaceResult::Locked:   SetStatus(LOCTEXT("Locked", "That part is bolted down.")); break;
	default:                     SetStatus(LOCTEXT("NotEmpty", "Parts only go in empty cells.")); break;
	}
	RefreshHUD();
}

void AWorkshopPlayerController::ApplyReferenceSolution()
{
	if (!Board) return;
	for (const FPlacedPart& P : FBoardSim::ParseSolution(Board->GetLevel()))
	{
		Board->PlacePart(P.Type, P.Cell, P.Dir);
	}
}

void AWorkshopPlayerController::TakeShot(const FString& Name)
{
	const FString Path = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Shots") / (Name + TEXT(".png")));
	FScreenshotRequest::RequestScreenshot(Path, true, false);
	UE_LOG(LogTemp, Display, TEXT("BeziShots: %s"), *Path);
}

void AWorkshopPlayerController::TickShotMode(float DeltaTime)
{
	ShotTimer += DeltaTime;
	switch (ShotPhase)
	{
	case 0: // title
		if (ShotTimer > 2.5f) { TakeShot(TEXT("00_title")); ShotPhase = 1; ShotTimer = 0.f; }
		break;
	case 1: // load + build shot
		if (ShotTimer > 0.6f)
		{
			if (!ShotLevels.IsValidIndex(ShotCursor))
			{
				ShowScreen(EWorkshopScreen::LevelSelect);
				ShotPhase = 5;
				ShotTimer = 0.f;
				break;
			}
			PlayLevel(ShotLevels[ShotCursor]);
			ApplyReferenceSolution();
			ShotPhase = 2;
			ShotTimer = 0.f;
		}
		break;
	case 2:
		if (ShotTimer > 1.0f)
		{
			TakeShot(FString::Printf(TEXT("%02d_a_build"), ShotLevels[ShotCursor] + 1));
			Board->SetSpeed(2.f);
			ToggleRun();
			ShotPhase = 3;
			ShotTimer = 0.f;
		}
		break;
	case 3:
		if (ShotTimer > 1.2f)
		{
			TakeShot(FString::Printf(TEXT("%02d_b_run"), ShotLevels[ShotCursor] + 1));
			ShotPhase = 4;
			ShotTimer = 0.f;
		}
		break;
	case 4:
		if (Board->GetMode() == EBoardMode::Won || Board->GetMode() == EBoardMode::Failed || ShotTimer > 30.f)
		{
			if (ShotTimer > 0.8f)
			{
				UE_LOG(LogTemp, Display, TEXT("BeziShots: level %d result %s"), ShotLevels[ShotCursor] + 1,
					Board->GetMode() == EBoardMode::Won ? TEXT("WON") : TEXT("NOT WON"));
				TakeShot(FString::Printf(TEXT("%02d_c_result"), ShotLevels[ShotCursor] + 1));
				++ShotCursor;
				ShotPhase = 1;
				ShotTimer = 0.f;
			}
		}
		break;
	case 5:
		if (ShotTimer > 1.0f) { TakeShot(TEXT("99_levels")); ShotPhase = 6; ShotTimer = 0.f; }
		break;
	case 6:
		if (ShotTimer > 1.0f) { ConsoleCommand(TEXT("quit")); ShotPhase = 7; }
		break;
	default:
		break;
	}
}

void AWorkshopPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);
	if (!Board) return;
	if (bShotMode)
	{
		TickShotMode(DeltaTime);
	}
	if (bInputTest)
	{
		TickInputTest(DeltaTime);
	}

	// Fit the camera whenever the viewport (browser canvas) changes size.
	int32 SX = 0, SY = 0;
	GetViewportSize(SX, SY);
	const FVector2D Size(SX, SY);
	if (SY > 0 && Size != LastViewportSize)
	{
		LastViewportSize = Size;
		Board->FitCamera((float)SX / (float)SY);
	}

	UpdateHover();

	if (Screen == EWorkshopScreen::Playing)
	{
		if (WasInputKeyJustPressed(EKeys::LeftMouseButton)) HandleClick(false);
		if (WasInputKeyJustPressed(EKeys::RightMouseButton)) HandleClick(true);
		if (WasInputKeyJustPressed(EKeys::SpaceBar) || WasInputKeyJustPressed(EKeys::Enter))
		{
			if (Board->GetMode() == EBoardMode::Won) NextLevel();
			else ToggleRun();
		}
		if (WasInputKeyJustPressed(EKeys::R))
		{
			FIntPoint Cell;
			if (!(GetMouseCell(Cell) && Board->RotateArrowAt(Cell)))
			{
				PlacementDir = BoardDirs::RotateCW(PlacementDir);
			}
		}
		if (WasInputKeyJustPressed(EKeys::F)) CycleSpeed();
		if ((WasInputKeyJustPressed(EKeys::BackSpace) || WasInputKeyJustPressed(EKeys::Delete)) && Board->GetMode() == EBoardMode::Build) ResetMachine();
		if (WasInputKeyJustPressed(EKeys::Escape) || WasInputKeyJustPressed(EKeys::M)) ShowScreen(EWorkshopScreen::LevelSelect);
		const FKey NumKeys[] = { EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five };
		for (int32 i = 0; i < 5; ++i)
		{
			if (WasInputKeyJustPressed(NumKeys[i])) { SelectPart((EPart)(i + 1)); RefreshHUD(); }
		}
	}
	else if (WasInputKeyJustPressed(EKeys::Escape) || WasInputKeyJustPressed(EKeys::M))
	{
		ShowScreen(EWorkshopScreen::Title);
	}
}

#undef LOCTEXT_NAMESPACE
