// -BeziInputTest: an end-to-end check of the real input path (Slate buttons, viewport clicks, keys) that runs
// unattended. Every event goes through FSlateApplication exactly like hardware input would, so this catches HUD
// click-through, buttons that never fire, and board picking that's off by a cell.
// Run: powershell -File Tools\InputTest.ps1

#include "WorkshopPlayerController.h"

#include "Engine/GameViewportClient.h"
#include "Framework/Application/SlateApplication.h"
#include "Slate/SGameLayerManager.h"
#include "Widgets/SViewport.h"
#include "WorkshopHUD.h"

void AWorkshopPlayerController::Check(bool bOk, const TCHAR* What)
{
	if (!bOk) ++InputFailures;
	UE_LOG(LogTemp, Display, TEXT("BeziInput: %s %s"), bOk ? TEXT("PASS") : TEXT("FAIL"), What);
}

void AWorkshopPlayerController::SynthClickAbsolute(const FVector2D& Abs, bool bRight)
{
	FSlateApplication& S = FSlateApplication::Get();
	const FKey Button = bRight ? EKeys::RightMouseButton : EKeys::LeftMouseButton;
	const TSet<FKey> None;
	TSet<FKey> Held;
	Held.Add(Button);
	const FVector2D Last = S.GetCursorPos();
	S.SetCursorPos(Abs);
	S.ProcessMouseMoveEvent(FPointerEvent(0, Abs, Last, None, EKeys::Invalid, 0.f, FModifierKeysState()));
	S.ProcessMouseButtonDownEvent(nullptr, FPointerEvent(0, Abs, Abs, Held, Button, 0.f, FModifierKeysState()));
	S.ProcessMouseButtonUpEvent(FPointerEvent(0, Abs, Abs, None, Button, 0.f, FModifierKeysState()));
}

bool AWorkshopPlayerController::SynthClickButton(const FString& LabelPrefix)
{
	FVector2D Abs;
	if (!SWorkshopHUD::FindButtonCenter(LabelPrefix, Abs))
	{
		UE_LOG(LogTemp, Display, TEXT("BeziInput: no button '%s'"), *LabelPrefix);
		return false;
	}
	SynthClickAbsolute(Abs);
	return true;
}

bool AWorkshopPlayerController::CellToAbsolute(const FIntPoint& Cell, FVector2D& OutAbs) const
{
	FVector2D Pixel;
	if (!Board || !ProjectWorldLocationToScreen(Board->CellToWorld(Cell), Pixel, true))
	{
		return false;
	}
	UGameViewportClient* GVC = GetWorld() ? GetWorld()->GetGameViewport() : nullptr;
	TSharedPtr<SViewport> ViewportWidget = GVC ? GVC->GetGameViewportWidget() : nullptr;
	if (!ViewportWidget.IsValid())
	{
		return false;
	}
	const FGeometry& G = ViewportWidget->GetCachedGeometry();
	// Viewport pixels -> widget local units -> desktop.
	const FVector2D Local = Pixel * (G.GetLocalSize().X / FMath::Max(1.0, (double)GVC->Viewport->GetSizeXY().X));
	OutAbs = FVector2D(G.LocalToAbsolute(FVector2f(Local)));
	return true;
}

bool AWorkshopPlayerController::SynthClickCell(const FIntPoint& Cell)
{
	FVector2D Abs;
	if (!CellToAbsolute(Cell, Abs)) return false;
	SynthClickAbsolute(Abs);
	return true;
}

bool AWorkshopPlayerController::SynthMouseCell(const FIntPoint& Cell, bool bDown)
{
	FVector2D Abs;
	if (!CellToAbsolute(Cell, Abs)) return false;
	FSlateApplication& S = FSlateApplication::Get();
	const TSet<FKey> None;
	TSet<FKey> Held;
	Held.Add(EKeys::LeftMouseButton);
	const FVector2D Last = S.GetCursorPos();
	S.SetCursorPos(Abs);
	S.ProcessMouseMoveEvent(FPointerEvent(0, Abs, Last, bDown ? None : Held, EKeys::Invalid, 0.f, FModifierKeysState()));
	if (bDown) S.ProcessMouseButtonDownEvent(nullptr, FPointerEvent(0, Abs, Abs, Held, EKeys::LeftMouseButton, 0.f, FModifierKeysState()));
	else S.ProcessMouseButtonUpEvent(FPointerEvent(0, Abs, Abs, None, EKeys::LeftMouseButton, 0.f, FModifierKeysState()));
	return true;
}

void AWorkshopPlayerController::SynthMouseAbsolute(const FVector2D& Abs, bool bDown)
{
	FSlateApplication& S = FSlateApplication::Get();
	const TSet<FKey> None;
	TSet<FKey> Held;
	Held.Add(EKeys::LeftMouseButton);
	const FVector2D Last = S.GetCursorPos();
	S.SetCursorPos(Abs);
	S.ProcessMouseMoveEvent(FPointerEvent(0, Abs, Last, bDown ? None : Held, EKeys::Invalid, 0.f, FModifierKeysState()));
	if (bDown) S.ProcessMouseButtonDownEvent(nullptr, FPointerEvent(0, Abs, Abs, Held, EKeys::LeftMouseButton, 0.f, FModifierKeysState()));
	else S.ProcessMouseButtonUpEvent(FPointerEvent(0, Abs, Abs, None, EKeys::LeftMouseButton, 0.f, FModifierKeysState()));
}

void AWorkshopPlayerController::SynthKey(const FKey& Key)
{
	FSlateApplication& S = FSlateApplication::Get();
	const uint32* KeyCode = nullptr;
	const uint32* CharCode = nullptr;
	FInputKeyManager::Get().GetCodesFromKey(Key, KeyCode, CharCode);
	const uint32 KC = KeyCode ? *KeyCode : 0;
	const uint32 CC = CharCode ? *CharCode : 0;
	S.ProcessKeyDownEvent(FKeyEvent(Key, FModifierKeysState(), 0, false, CC, KC));
	S.ProcessKeyUpEvent(FKeyEvent(Key, FModifierKeysState(), 0, false, CC, KC));
}

void AWorkshopPlayerController::TickInputTest(float DeltaTime)
{
	InputTimer += DeltaTime;
	auto Next = [this]() { ++InputPhase; InputTimer = 0.f; };
	switch (InputPhase)
	{
	case 0:
		if (InputTimer > 2.5f)
		{
			Check(SynthClickButton(TEXT("START")), TEXT("START button exists"));
			Next();
		}
		break;
	case 1:
		if (InputTimer > 1.f)
		{
			Check(Screen == EWorkshopScreen::Playing && LevelIndex == 0, TEXT("START opens level 1"));
			SynthKey(EKeys::SpaceBar);
			Next();
		}
		break;
	case 2:
		if (Board->GetMode() == EBoardMode::Won || InputTimer > 15.f)
		{
			Check(Board->GetMode() == EBoardMode::Won, TEXT("Space runs level 1 and it is delivered"));
			Next();
		}
		break;
	case 3:
		if (InputTimer > 0.6f)
		{
			Check(SynthClickButton(TEXT("NEXT")), TEXT("NEXT button exists"));
			Next();
		}
		break;
	case 4:
		if (InputTimer > 1.f)
		{
			Check(LevelIndex == 1 && Screen == EWorkshopScreen::Playing, TEXT("NEXT opens level 2"));
			// Clicking under the level card must NOT place a part: the card covers the top-left corner of the board.
			const int32 Before = Board->GetPlayerPartCount();
			FVector2D CardPoint;
			if (SWorkshopHUD::FindButtonCenter(TEXT("CLEAR"), CardPoint))
			{
				// The CLEAR button sits in the top-right corner, over the paper. Clicking it should clear, not place.
				SynthClickAbsolute(CardPoint);
			}
			Check(Board->GetPlayerPartCount() == Before, TEXT("clicking a HUD button does not place a part"));
			InputPhase = 25; // click the board on a later frame, after the HUD rebuilt from CLEAR
			InputTimer = 0.f;
		}
		break;
	case 25:
		if (InputTimer > 0.4f)
		{
			Check(SynthClickCell(FIntPoint(3, 1)), TEXT("project cell (3,1) to screen"));
			InputPhase = 5;
			InputTimer = 0.f;
		}
		break;
	case 5:
		if (InputTimer > 0.4f)
		{
			Check(Board->HasPlayerPartAt(FIntPoint(3, 1)), TEXT("left-click places an arrow at (3,1)"));
			SynthKey(EKeys::R);
			SynthKey(EKeys::R);
			// Second arrow: press the tray button and drag it onto the board.
			FVector2D TrayAbs;
			Check(SWorkshopHUD::FindButtonCenter(TEXT("Gravity Arrow"), TrayAbs), TEXT("tray button found"));
			SynthMouseAbsolute(TrayAbs, true);
			InputPhase = 24;
			InputTimer = 0.f;
		}
		break;
	case 6:
		if (InputTimer > 0.4f)
		{
			Check(Board->GetPlayerPartCount() == 2, TEXT("second arrow dragged from the tray after R R (down)"));
			SynthMouseCell(FIntPoint(9, 3), true); // start dragging the down arrow
			InputPhase = 20;
			InputTimer = 0.f;
		}
		break;
	case 24:
		if (InputTimer > 0.3f)
		{
			SynthMouseCell(FIntPoint(9, 3), false); // release over the board
			InputPhase = 6;
			InputTimer = 0.f;
		}
		break;
	case 20:
		if (InputTimer > 0.3f) { SynthMouseCell(FIntPoint(8, 3), false); InputPhase = 21; InputTimer = 0.f; }
		break;
	case 21:
		if (InputTimer > 0.4f)
		{
			Check(Board->HasPlayerPartAt(FIntPoint(8, 3)) && !Board->HasPlayerPartAt(FIntPoint(9, 3)), TEXT("dragging a part moves it"));
			SynthMouseCell(FIntPoint(8, 3), true);
			InputPhase = 22;
			InputTimer = 0.f;
		}
		break;
	case 22:
		if (InputTimer > 0.3f) { SynthMouseCell(FIntPoint(9, 3), false); InputPhase = 23; InputTimer = 0.f; }
		break;
	case 23:
		if (InputTimer > 0.4f)
		{
			Check(Board->HasPlayerPartAt(FIntPoint(9, 3)) && Board->GetPlayerPartCount() == 2, TEXT("dragging it back restores the machine"));
			SynthKey(EKeys::SpaceBar);
			InputPhase = 7;
			InputTimer = 0.f;
		}
		break;
	case 7:
		if (Board->GetMode() == EBoardMode::Won || Board->GetMode() == EBoardMode::Failed || InputTimer > 20.f)
		{
			Check(Board->GetMode() == EBoardMode::Won, TEXT("level 2 built by mouse is delivered"));
			SynthKey(EKeys::M);
			Next();
		}
		break;
	case 8:
		if (InputTimer > 0.6f)
		{
			Check(Screen == EWorkshopScreen::LevelSelect && Board->GetMode() == EBoardMode::Build, TEXT("M opens levels and stops the run"));
			Check(SynthClickButton(TEXT("BACK")), TEXT("BACK button exists"));
			Next();
		}
		break;
	case 9:
		if (InputTimer > 0.6f)
		{
			Check(Screen == EWorkshopScreen::Title, TEXT("BACK returns to the title"));
			UE_LOG(LogTemp, Display, TEXT("BeziInput: DONE failures=%d"), InputFailures);
			ConsoleCommand(TEXT("quit"));
			Next();
		}
		break;
	default:
		break;
	}
}
