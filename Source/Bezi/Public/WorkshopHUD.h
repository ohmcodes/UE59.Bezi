#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class AWorkshopPlayerController;

/**
 * The whole UI, written in Slate so it needs no editor-authored widget assets.
 * Rebuild() swaps the content for the current screen; live values (counts, speed, status) bind to lambdas.
 */
class BEZI_API SWorkshopHUD : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SWorkshopHUD) {}
		SLATE_ARGUMENT(TWeakObjectPtr<AWorkshopPlayerController>, Owner)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	void Rebuild();
	/** True while the mouse is over a HUD panel or button (the board should ignore it). */
	static bool IsPointerOverUI();
	/** Absolute (desktop) centre of the button whose label starts with LabelPrefix. For the input self test. */
	static bool FindButtonCenter(const FString& LabelPrefix, FVector2D& OutAbsolute);

private:
	TSharedRef<SWidget> BuildTitle();
	TSharedRef<SWidget> BuildLevelSelect();
	TSharedRef<SWidget> BuildHowTo();
	TSharedRef<SWidget> BuildCredits();
	TSharedRef<SWidget> BuildPlaying();
	TSharedRef<SWidget> BuildResultBanner();
	TSharedRef<SWidget> BuildPrototypes();
	TSharedRef<SWidget> BuildProtoPlaying();

	TWeakObjectPtr<AWorkshopPlayerController> Owner;
};
