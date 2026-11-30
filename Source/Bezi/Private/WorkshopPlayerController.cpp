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
#include "Proto/ProtoBoard.h"
#include "WorkshopHUD.h"
#include "Framework/Application/SlateApplication.h"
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

	// The prototype lab lives far below the workshop so the two boards never share a frame.
	Proto = GetWorld()->SpawnActor<AProtoBoard>(AProtoBoard::StaticClass(), FTransform(FVector(0.f, 0.f, -100000.f)), Params);
	Proto->OnStateChanged.AddUObject(this, &AWorkshopPlayerController::RefreshHUD);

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
	bProtoShots = FParse::Param(FCommandLine::Get(), TEXT("BeziProtoShots"));
	bThumbs = FParse::Param(FCommandLine::Get(), TEXT("BeziThumbs"));
	if (FParse::Value(FCommandLine::Get(), TEXT("BeziCapture="), CaptureTag))
	{
		bCapture = CaptureTag.Len() > 1;
		bCaptureProto = CaptureTag.StartsWith(TEXT("P"));
		CaptureIndex = FCString::Atoi(*CaptureTag.Mid(1)) - 1;
	}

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
	const bool bLeavingProto = Screen == EWorkshopScreen::ProtoPlaying && NewScreen != EWorkshopScreen::ProtoPlaying;
	bDragging = false;
	Screen = NewScreen;
	if (bLeavingProto && Proto)
	{
		if (Proto->GetGame() && Proto->GetGame()->GetState() != EProtoState::Build) Proto->ToggleRun();
		Proto->SetHover(FIntPoint::ZeroValue, false);
		Proto->SetActorTickEnabled(false);
		Proto->SetActorHiddenInGame(true);
		SetViewTarget(Board);
	}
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
		if (Save && !bShotMode && !bInputTest && !bCapture)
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

void AWorkshopPlayerController::OpenPrototype(int32 Index)
{
	if (!Proto || Index < 0 || Index >= ProtoLibrary::Num()) return;
	Proto->Load(Index);
	Proto->SetActorTickEnabled(true);
	Proto->SetActorHiddenInGame(false);
	LastProtoViewportSize = FVector2D::ZeroVector;
	SetViewTarget(Proto);
	ShowScreen(EWorkshopScreen::ProtoPlaying);
}

void AWorkshopPlayerController::ToggleProtoRun()
{
	if (Proto && Screen == EWorkshopScreen::ProtoPlaying) Proto->ToggleRun();
}

void AWorkshopPlayerController::SelectProtoTool(int32 Tool)
{
	FProtoGame* G = Proto ? Proto->GetGame() : nullptr;
	if (G && G->Tools.IsValidIndex(Tool) && G->Tools[Tool].Limit > 0)
	{
		G->SelectedTool = Tool;
		RefreshHUD();
	}
}

void AWorkshopPlayerController::ClearProto()
{
	if (Proto)
	{
		Proto->ClearBuild();
		RefreshHUD();
	}
}

void AWorkshopPlayerController::CycleProtoSpeed()
{
	if (!Proto) return;
	const float S = Proto->GetSpeed();
	Proto->SetSpeed(S < 1.5f ? 2.f : (S < 3.f ? 4.f : 1.f));
}

bool AWorkshopPlayerController::GetProtoMouseCell(FIntPoint& OutCell) const
{
	FVector Origin, Dir;
	if (!Proto || !DeprojectMousePositionToWorld(Origin, Dir) || FMath::IsNearlyZero(Dir.Y)) return false;
	const float T = (Proto->GetActorLocation().Y - Origin.Y) / Dir.Y;
	if (T <= 0.f) return false;
	OutCell = Proto->WorldToCell(Origin + Dir * T);
	return Proto->IsInside(OutCell);
}

void AWorkshopPlayerController::HandleProtoInput()
{
	FProtoGame* G = Proto ? Proto->GetGame() : nullptr;
	if (!G) return;

	int32 SX = 0, SY = 0;
	GetViewportSize(SX, SY);
	const FVector2D Size(SX, SY);
	if (SY > 0 && Size != LastProtoViewportSize)
	{
		LastProtoViewportSize = Size;
		Proto->FitCamera((float)SX / (float)SY);
	}

	FIntPoint Cell = FIntPoint::ZeroValue;
	const bool bOverBoard = !SWorkshopHUD::IsPointerOverUI() && GetProtoMouseCell(Cell);
	Proto->SetHover(Cell, bOverBoard && G->GetState() == EProtoState::Build);
	if (bOverBoard && G->GetState() == EProtoState::Build)
	{
		const bool bLeft = WasInputKeyJustPressed(EKeys::LeftMouseButton);
		const bool bRight = WasInputKeyJustPressed(EKeys::RightMouseButton);
		if (bLeft || bRight)
		{
			Proto->Click(Cell, bRight);
			RefreshHUD();
		}
	}
	if (WasInputKeyJustPressed(EKeys::SpaceBar) || WasInputKeyJustPressed(EKeys::Enter)) ToggleProtoRun();
	if (WasInputKeyJustPressed(EKeys::F)) CycleProtoSpeed();
	if ((WasInputKeyJustPressed(EKeys::BackSpace) || WasInputKeyJustPressed(EKeys::Delete)) && G->GetState() == EProtoState::Build) ClearProto();
	const FKey NumKeys[] = { EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four };
	for (int32 i = 0; i < 4; ++i)
	{
		if (WasInputKeyJustPressed(NumKeys[i])) SelectProtoTool(i);
	}
	if (WasInputKeyJustPressed(EKeys::Escape) || WasInputKeyJustPressed(EKeys::M)) ShowScreen(EWorkshopScreen::Prototypes);
}

void AWorkshopPlayerController::TickProtoShots(float DeltaTime)
{
	ProtoShotTimer += DeltaTime;
	FProtoGame* G = Proto ? Proto->GetGame() : nullptr;
	switch (ProtoShotPhase)
	{
	case 0:
		if (ProtoShotTimer > 2.f) { ShowScreen(EWorkshopScreen::Prototypes); ProtoShotPhase = 1; ProtoShotTimer = 0.f; }
		break;
	case 1:
		if (ProtoShotTimer > 1.f) { TakeShot(TEXT("p00_menu")); ProtoShotPhase = 2; ProtoShotTimer = 0.f; }
		break;
	case 2: // open the next prototype
		if (ProtoShotTimer > 0.5f)
		{
			if (ProtoShotCursor >= ProtoLibrary::Num()) { ProtoShotPhase = 6; ProtoShotTimer = 0.f; break; }
			OpenPrototype(ProtoShotCursor);
			ProtoShotPhase = 3;
			ProtoShotTimer = 0.f;
		}
		break;
	case 3: // place the reference solution
		if (ProtoShotTimer > 0.8f && G)
		{
			G->ApplySolution();
			RefreshHUD();
			ProtoShotPhase = 4;
			ProtoShotTimer = 0.f;
		}
		break;
	case 4:
		if (ProtoShotTimer > 0.6f)
		{
			TakeShot(FString::Printf(TEXT("p%02d_a_build"), ProtoShotCursor + 1));
			Proto->SetSpeed(3.f);
			ToggleProtoRun();
			ProtoShotPhase = 5;
			ProtoShotTimer = 0.f;
		}
		break;
	case 5:
		if (G && (G->GetState() != EProtoState::Running || ProtoShotTimer > 40.f) && ProtoShotTimer > 0.8f)
		{
			UE_LOG(LogTemp, Display, TEXT("BeziProtoShots: prototype %d '%s' result %s (%s)"), ProtoShotCursor + 1, *G->GetName().ToString(),
				G->GetState() == EProtoState::Won ? TEXT("WON") : TEXT("NOT WON"), *G->GetMessage().ToString());
			TakeShot(FString::Printf(TEXT("p%02d_b_result"), ProtoShotCursor + 1));
			Proto->SetSpeed(1.f);
			++ProtoShotCursor;
			ProtoShotPhase = 2;
			ProtoShotTimer = 0.f;
		}
		break;
	case 6:
		if (ProtoShotTimer > 1.f) { ConsoleCommand(TEXT("quit")); ProtoShotPhase = 7; }
		break;
	default:
		break;
	}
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
	// Self tests and captures always start from a fresh game, whatever the player's own save says.
	const TCHAR* Cmd = FCommandLine::Get();
	const bool bAutomated = FParse::Param(Cmd, TEXT("BeziInputTest")) || FParse::Param(Cmd, TEXT("BeziShots")) || FParse::Param(Cmd, TEXT("BeziProtoShots")) || FParse::Param(Cmd, TEXT("BeziThumbs"))
		|| FString(Cmd).Contains(TEXT("BeziShots=")) || FString(Cmd).Contains(TEXT("BeziCapture="));
	if (!bAutomated && UGameplayStatics::DoesSaveGameExist(UBeziSaveGame::Slot, 0))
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

void AWorkshopPlayerController::BeginTrayDrag(EPart Part)
{
	if (!Board || Board->GetMode() != EBoardMode::Build || Board->GetLevel().TrayCount(Part) <= 0) return;
	SelectPart(Part);
	bTrayDrag = Board->GetRemaining(Part) > 0;
}

void AWorkshopPlayerController::TickThumbs(float DeltaTime)
{
	ThumbTimer += DeltaTime;
	switch (ThumbPhase)
	{
	case 0:
		if (ThumbTimer > 1.5f)
		{
			if (HUD.IsValid()) HUD->SetVisibility(EVisibility::Collapsed);
			ThumbPhase = 1;
			ThumbTimer = 0.f;
		}
		break;
	case 1: // load the next level
		if (ThumbCursor >= GetLevelCount()) { ThumbPhase = 3; ThumbTimer = 0.f; break; }
		PlayLevel(ThumbCursor);
		if (HUD.IsValid()) HUD->SetVisibility(EVisibility::Collapsed);
		ThumbPhase = 2;
		ThumbTimer = 0.f;
		break;
	case 2:
		if (ThumbTimer > 0.7f)
		{
			TakeShot(FString::Printf(TEXT("thumb_%02d"), ThumbCursor + 1));
			++ThumbCursor;
			ThumbPhase = 1;
			ThumbTimer = -0.3f;
		}
		break;
	case 3:
		if (ThumbTimer > 1.f) { ConsoleCommand(TEXT("quit")); ThumbPhase = 4; }
		break;
	default:
		break;
	}
}

void AWorkshopPlayerController::HandleDragRelease()
{
	bDragging = false;
	if (!Board || Board->GetMode() != EBoardMode::Build || SelectedPart == EPart::None) return;
	FIntPoint Cell;
	const bool bOnBoard = !SWorkshopHUD::IsPointerOverUI() && GetMouseCell(Cell);
	if (bOnBoard && Cell == DragFrom)
	{
		return; // a plain click: the part stays picked up, as before
	}
	if (bOnBoard && Board->PlacePart(SelectedPart, Cell, DragDir) == EPlaceResult::Ok)
	{
		SetStatus(LOCTEXT("Moved", "Moved."));
	}
	else
	{
		// Dropped somewhere it can't go: put it back where it came from.
		Board->PlacePart(SelectedPart, DragFrom, DragDir);
		SetStatus(LOCTEXT("DropBack", "It can't go there. Put back."));
	}
	RefreshHUD();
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
			bDragging = true;
			DragFrom = Cell;
			DragDir = Removed.Dir;
			SetStatus(LOCTEXT("PickedUp", "Picked up. Drag it to another cell, or click an empty cell to place it again."));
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
	Board->PrimePastSelf();
	for (const FPlacedPart& P : FBoardSim::ParseSolution(Board->GetLevel()))
	{
		Board->PlacePart(P.Type, P.Cell, P.Dir);
	}
}

void AWorkshopPlayerController::CaptureFrame()
{
	const FString Path = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Capture") / CaptureTag / FString::Printf(TEXT("f_%04d.png"), CaptureFrameNum++));
	FScreenshotRequest::RequestScreenshot(Path, true, false);
}

void AWorkshopPlayerController::TickCapture(float DeltaTime)
{
	CaptureTimer += DeltaTime;
	FProtoGame* G = Proto ? Proto->GetGame() : nullptr;
	switch (CapturePhase)
	{
	case 0: // let the title settle, then open the level with nothing built
		if (CaptureTimer > 1.5f)
		{
			if (bCaptureProto)
			{
				OpenPrototype(CaptureIndex);
				G = Proto ? Proto->GetGame() : nullptr;
				if (G)
				{
					G->ApplySolution();
					for (const TPair<FIntPoint, int32>& It : G->GetPlaced()) CaptureProtoParts.Add(TPair<FIntPoint, int32>(It.Key, It.Value));
					G->ClearBuild();
				}
			}
			else
			{
				PlayLevel(CaptureIndex);
				Board->PrimePastSelf();
				RefreshHUD();
				CaptureParts = FBoardSim::ParseSolution(Board->GetLevel());
			}
			CapturePhase = 1;
			CaptureTimer = 0.f;
		}
		break;
	case 1: // empty board, then one part every half second
		CaptureFrame();
		if (CaptureTimer > 0.8f)
		{
			if (bCaptureProto && CaptureProtoParts.Num())
			{
				const TPair<FIntPoint, int32> P = CaptureProtoParts[0];
				CaptureProtoParts.RemoveAt(0);
				if (G) { G->SelectedTool = P.Value; G->PlaceForDemo(P.Key, P.Value); }
				RefreshHUD();
				CaptureTimer = 0.3f;
			}
			else if (!bCaptureProto && CaptureParts.Num())
			{
				const FPlacedPart P = CaptureParts[0];
				CaptureParts.RemoveAt(0);
				SelectPart(P.Type);
				Board->PlacePart(P.Type, P.Cell, P.Dir);
				RefreshHUD();
				CaptureTimer = 0.3f;
			}
			else
			{
				if (bCaptureProto) ToggleProtoRun(); else ToggleRun();
				CapturePhase = 2;
				CaptureTimer = 0.f;
			}
		}
		break;
	case 2: // run until decided, plus a beat on the result
	{
		CaptureFrame();
		const bool bDone = bCaptureProto ? (G && G->GetState() != EProtoState::Running) : (Board->GetMode() == EBoardMode::Won || Board->GetMode() == EBoardMode::Failed);
		if (!bDone) CaptureTimer = 0.f;
		if ((bDone && CaptureTimer > 1.5f) || CaptureFrameNum > 900)
		{
			UE_LOG(LogTemp, Display, TEXT("BeziCapture: %s done, %d frames"), *CaptureTag, CaptureFrameNum);
			CapturePhase = 3;
			CaptureTimer = 0.f;
		}
		break;
	}
	case 3:
		if (CaptureTimer > 0.5f) { ConsoleCommand(TEXT("quit")); CapturePhase = 4; }
		break;
	default:
		break;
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
	if (bProtoShots)
	{
		TickProtoShots(DeltaTime);
	}
	if (bCapture)
	{
		TickCapture(DeltaTime);
	}
	if (bThumbs)
	{
		TickThumbs(DeltaTime);
	}
	// A drag that started on a tray button ends when the mouse button comes up (Slate may hold the capture, so poll it).
	if (bTrayDrag && !FSlateApplication::Get().GetPressedMouseButtons().Contains(EKeys::LeftMouseButton))
	{
		bTrayDrag = false;
		HandleClick(false); // ignored over the HUD; on the board it places the selected part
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

	if (Screen == EWorkshopScreen::ProtoPlaying)
	{
		HandleProtoInput();
	}
	else if (Screen == EWorkshopScreen::Playing)
	{
		if (WasInputKeyJustPressed(EKeys::LeftMouseButton)) HandleClick(false);
		if (bDragging && WasInputKeyJustReleased(EKeys::LeftMouseButton)) HandleDragRelease();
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
