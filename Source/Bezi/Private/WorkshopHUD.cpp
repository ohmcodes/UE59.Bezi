#include "WorkshopHUD.h"

#include "BeziArtSet.h"
#include "Engine/Texture2D.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "LevelLibrary.h"
#include "Proto/ProtoBoard.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SDPIScaler.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/Layout/SUniformGridPanel.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"
#include "WorkshopPlayerController.h"

#define LOCTEXT_NAMESPACE "WorkshopHUD"

namespace HudStyle
{
	const FLinearColor Ink(0.92f, 0.97f, 1.0f);
	const FLinearColor Dim(0.55f, 0.68f, 0.9f);
	const FLinearColor Accent(0.3f, 0.85f, 1.0f);
	const FLinearColor PanelColor(0.01f, 0.04f, 0.12f, 0.82f);
	const FLinearColor RunGreen(0.15f, 0.8f, 0.35f);
	const FLinearColor StopRed(0.9f, 0.25f, 0.2f);
	const FLinearColor Neutral(0.16f, 0.3f, 0.55f);

	FSlateFontInfo Font(int32 Size, bool bBold = false)
	{
		if (UBeziArtSet* Art = UBeziArtSet::Get())
		{
			if (Art->Font)
			{
				return FSlateFontInfo(Art->Font, Size, bBold ? TEXT("Bold") : TEXT("Regular"));
			}
		}
		return FCoreStyle::GetDefaultFontStyle(bBold ? "Bold" : "Regular", Size);
	}

	/** The orange Bezi mascot (DA_Art->Mascot); an empty brush if it was not imported. */
	const FSlateBrush* MascotBrush()
	{
		static FSlateBrush Brush;
		UBeziArtSet* Art = UBeziArtSet::Get();
		if (Art && Art->Mascot && Brush.GetResourceObject() != Art->Mascot)
		{
			Brush.SetResourceObject(Art->Mascot);
			Brush.ImageSize = FVector2D(110.f, 110.f);
			Brush.DrawAs = ESlateBrushDrawType::Image;
		}
		return &Brush;
	}

	/** Tray icon for a part (DA_Art->Icons); nullptr if not imported. */
	const FSlateBrush* PartIconBrush(EPart Part)
	{
		static FSlateBrush Brushes[8]; // fixed storage: Slate keeps pointers to these
		static const TCHAR* Keys[] = { TEXT(""), TEXT("arrow"), TEXT("phase"), TEXT("portal"), TEXT("shrink"), TEXT("echo") };
		UBeziArtSet* Art = UBeziArtSet::Get();
		const int32 Idx = (int32)Part;
		if (!Art || Idx <= 0 || Idx >= UE_ARRAY_COUNT(Keys)) return nullptr;
		const TObjectPtr<UTexture2D>* Tex = Art->Icons.Find(FName(Keys[Idx]));
		if (!Tex || !*Tex) return nullptr;
		FSlateBrush& B = Brushes[Idx];
		if (B.GetResourceObject() != *Tex)
		{
			B.SetResourceObject(*Tex);
			B.ImageSize = FVector2D(44.f, 44.f);
			B.DrawAs = ESlateBrushDrawType::Image;
		}
		return &B;
	}

	/** Work-order thumbnail (DA_Art->LevelThumbs[Index]); nullptr if missing. */
	const FSlateBrush* ThumbBrush(int32 Index)
	{
		static FSlateBrush Brushes[64]; // fixed storage: Slate keeps pointers to these
		UBeziArtSet* Art = UBeziArtSet::Get();
		if (!Art || Index < 0 || Index >= 64 || !Art->LevelThumbs.IsValidIndex(Index) || !Art->LevelThumbs[Index]) return nullptr;
		FSlateBrush& B = Brushes[Index];
		if (B.GetResourceObject() != Art->LevelThumbs[Index])
		{
			B.SetResourceObject(Art->LevelThumbs[Index]);
			B.ImageSize = FVector2D(176.f, 99.f);
			B.DrawAs = ESlateBrushDrawType::Image;
		}
		return &B;
	}

	const FSlateBrush* TrayTileBrush()
	{
		static FSlateRoundedBoxBrush Brush(FLinearColor::White, 8.f, FLinearColor(1.f, 1.f, 1.f, 0.35f), 1.5f);
		return &Brush;
	}

	const FSlateBrush* PanelBrush()
	{
		static FSlateRoundedBoxBrush Brush(PanelColor, 10.f, FLinearColor(0.3f, 0.6f, 1.0f, 0.35f), 1.5f);
		return &Brush;
	}

	const FButtonStyle* Button()
	{
		static FButtonStyle Style = []
		{
			FButtonStyle S;
			S.SetNormal(FSlateRoundedBoxBrush(FLinearColor(0.82f, 0.82f, 0.82f), 8.f));
			S.SetHovered(FSlateRoundedBoxBrush(FLinearColor::White, 8.f, FLinearColor::White, 2.f));
			S.SetPressed(FSlateRoundedBoxBrush(FLinearColor(0.6f, 0.6f, 0.6f), 8.f));
			S.SetDisabled(FSlateRoundedBoxBrush(FLinearColor(0.3f, 0.3f, 0.3f, 0.5f), 8.f));
			S.SetNormalPadding(FMargin(14.f, 8.f));
			S.SetPressedPadding(FMargin(14.f, 9.f, 14.f, 7.f));
			return S;
		}();
		return &Style;
	}

	TSharedRef<STextBlock> Text(const TAttribute<FText>& InText, int32 Size, const FLinearColor& Color = Ink, bool bBold = false)
	{
		return SNew(STextBlock)
			.Text(InText)
			.Font(Font(Size, bBold))
			.ColorAndOpacity(Color)
			.ShadowOffset(FVector2D(1.f, 1.f))
			.ShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.6f));
	}

	/** Widgets that should swallow the mouse: the board ignores hover/clicks while the pointer is over one of them. */
	TArray<TWeakPtr<SWidget>>& Blockers()
	{
		static TArray<TWeakPtr<SWidget>> List;
		return List;
	}

	template <typename T>
	TSharedRef<T> Block(TSharedRef<T> Widget)
	{
		Blockers().Add(Widget);
		return Widget;
	}

	/** Buttons by label, for the -BeziInputTest self test. */
	TMap<FString, TWeakPtr<SWidget>>& Named()
	{
		static TMap<FString, TWeakPtr<SWidget>> Map;
		return Map;
	}

	TSharedRef<SButton> MakeButton(const TAttribute<FText>& Label, const FLinearColor& Color, TFunction<void()> OnClick,
		int32 FontSize = 20, float MinWidth = 0.f);

	TSharedRef<SButton> MakeButtonImpl(const TAttribute<FText>& Label, const FLinearColor& Color, TFunction<void()> OnClick,
		int32 FontSize, float MinWidth)
	{
		return Block<SButton>(SNew(SButton)
			.ButtonStyle(Button())
			.IsFocusable(false)
			.ButtonColorAndOpacity(Color)
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Center)
			.OnClicked_Lambda([OnClick]() { OnClick(); return FReply::Handled(); })
			[
				SNew(SBox)
				.MinDesiredWidth(MinWidth)
				.HAlign(HAlign_Center)
				[
					Text(Label, FontSize, Ink, true)
				]
			]);
	}

	TSharedRef<SButton> MakeButton(const TAttribute<FText>& Label, const FLinearColor& Color, TFunction<void()> OnClick,
		int32 FontSize, float MinWidth)
	{
		TSharedRef<SButton> B = MakeButtonImpl(Label, Color, OnClick, FontSize, MinWidth);
		Named().Add(Label.Get().ToString(), B);
		return B;
	}

	TSharedRef<SWidget> Panel(TSharedRef<SWidget> Content, FMargin Padding = FMargin(20.f))
	{
		return Block<SBorder>(SNew(SBorder)
			.BorderImage(PanelBrush())
			.Padding(Padding)
			.OnMouseButtonDown_Lambda([](const FGeometry&, const FPointerEvent&) { return FReply::Handled(); })
			[
				Content
			]);
	}

	FText DirName(const FIntPoint& D)
	{
		if (D == BoardDirs::Up) return LOCTEXT("Up", "UP");
		if (D == BoardDirs::Down) return LOCTEXT("Down", "DOWN");
		if (D == BoardDirs::Left) return LOCTEXT("Left", "LEFT");
		return LOCTEXT("Right", "RIGHT");
	}
}

void SWorkshopHUD::Construct(const FArguments& InArgs)
{
	Owner = InArgs._Owner;
	SetVisibility(EVisibility::SelfHitTestInvisible);
	Rebuild();
}

bool SWorkshopHUD::FindButtonCenter(const FString& LabelPrefix, FVector2D& OutAbsolute)
{
	for (const TPair<FString, TWeakPtr<SWidget>>& It : HudStyle::Named())
	{
		TSharedPtr<SWidget> W = It.Value.Pin();
		if (W.IsValid() && It.Key.StartsWith(LabelPrefix))
		{
			OutAbsolute = FVector2D(W->GetCachedGeometry().GetAbsolutePositionAtCoordinates(FVector2f(0.5f, 0.5f)));
			return true;
		}
	}
	return false;
}

bool SWorkshopHUD::IsPointerOverUI()
{
	for (const TWeakPtr<SWidget>& W : HudStyle::Blockers())
	{
		TSharedPtr<SWidget> Pinned = W.Pin();
		if (Pinned.IsValid() && Pinned->IsHovered())
		{
			return true;
		}
	}
	return false;
}

void SWorkshopHUD::Rebuild()
{
	HudStyle::Blockers().Reset();
	HudStyle::Named().Reset();
	AWorkshopPlayerController* PC = Owner.Get();
	TSharedRef<SWidget> Content = SNullWidget::NullWidget;
	if (PC)
	{
		switch (PC->GetScreen())
		{
		case EWorkshopScreen::Title:       Content = BuildTitle(); break;
		case EWorkshopScreen::LevelSelect: Content = BuildLevelSelect(); break;
		case EWorkshopScreen::HowTo:       Content = BuildHowTo(); break;
		case EWorkshopScreen::Credits:     Content = BuildCredits(); break;
		case EWorkshopScreen::Playing:     Content = BuildPlaying(); break;
		case EWorkshopScreen::Prototypes:  Content = BuildPrototypes(); break;
		case EWorkshopScreen::ProtoPlaying: Content = BuildProtoPlaying(); break;
		}
	}
	ChildSlot
	[
		SNew(SDPIScaler)
		.DPIScale_Lambda([this]()
		{
			// Scale the UI with the canvas height so it reads the same in a small itch.io embed and full screen.
			const float H = GetCachedGeometry().GetLocalSize().Y;
			return H > 1.f ? FMath::Clamp(H / 900.f, 0.55f, 1.6f) : 1.f;
		})
		.Visibility(EVisibility::SelfHitTestInvisible)
		[
			Content
		]
	];
}

// ---------------------------------------------------------------------------------------------------------------------

TSharedRef<SWidget> SWorkshopHUD::BuildTitle()
{
	TWeakObjectPtr<AWorkshopPlayerController> W = Owner;
	using namespace HudStyle;
	return SNew(SOverlay)
		+ SOverlay::Slot()
		[
			SNew(SBorder)
			.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
			.BorderBackgroundColor(FLinearColor(0.f, 0.01f, 0.05f, 0.55f))
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			Panel(
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 4)
				[ SNew(SBox).WidthOverride(110.f).HeightOverride(110.f)[ SNew(SImage).Image(HudStyle::MascotBrush()) ] ]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
				[ Text(LOCTEXT("Title", "PARADOX WORKSHOP"), 64, Accent, true) ]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 4, 0, 26)
				[ Text(LOCTEXT("Tag", "Reality has rules. You have parts."), 24, Ink) ]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 6)
				[
					MakeButton(TAttribute<FText>::CreateLambda([W]()
					{
						return (W.IsValid() && W->GetCompletedCount() > 0) ? LOCTEXT("Continue", "CONTINUE") : LOCTEXT("Start", "START");
					}), RunGreen, [W]()
					{
						if (!W.IsValid()) return;
						int32 Next = 0;
						while (Next < W->GetLevelCount() - 1 && W->IsCompleted(Next)) ++Next;
						W->PlayLevel(Next);
					}, 26, 280.f)
				]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 6)
				[ MakeButton(LOCTEXT("Levels", "LEVELS"), Neutral, [W]() { if (W.IsValid()) W->ShowScreen(EWorkshopScreen::LevelSelect); }, 22, 280.f) ]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 6)
				[ MakeButton(LOCTEXT("Lab", "BONUS: PROTOTYPE LAB"), Neutral, [W]() { if (W.IsValid()) W->ShowScreen(EWorkshopScreen::Prototypes); }, 22, 280.f) ]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 6)
				[ MakeButton(LOCTEXT("HowTo", "HOW TO PLAY"), Neutral, [W]() { if (W.IsValid()) W->ShowScreen(EWorkshopScreen::HowTo); }, 22, 280.f) ]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 6)
				[ MakeButton(LOCTEXT("Credits", "CREDITS"), Neutral, [W]() { if (W.IsValid()) W->ShowScreen(EWorkshopScreen::Credits); }, 22, 280.f) ]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 22, 0, 0)
				[ Text(LOCTEXT("Footer", "Bezi Jam 15  |  UNREAL + BLUEPRINT  |  Mouse to build, Space to run"), 15, Dim) ],
				FMargin(48.f, 36.f))
		];
}

TSharedRef<SWidget> SWorkshopHUD::BuildLevelSelect()
{
	TWeakObjectPtr<AWorkshopPlayerController> W = Owner;
	using namespace HudStyle;
	TSharedRef<SUniformGridPanel> Grid = SNew(SUniformGridPanel).SlotPadding(FMargin(8.f));
	const TArray<FLevelDef>& Levels = LevelLibrary::GetLevels();
	for (int32 i = 0; i < Levels.Num(); ++i)
	{
		const bool bDone = W.IsValid() && W->IsCompleted(i);
		const FText Label = FText::Format(LOCTEXT("LevelBtn", "{0}  {1}{2}"), FText::FromString(Levels[i].Id),
			FText::FromString(Levels[i].Name), bDone ? LOCTEXT("Done", "\nDELIVERED") : FText::GetEmpty());
		const FSlateBrush* Thumb = ThumbBrush(i);
		Grid->AddSlot(i % 6, i / 6)
		[
			SNew(SButton)
			.ButtonStyle(Button())
			.IsFocusable(false)
			.ButtonColorAndOpacity(bDone ? FLinearColor(0.1f, 0.5f, 0.3f) : Neutral)
			.OnClicked_Lambda([W, i]() { if (W.IsValid()) W->PlayLevel(i); return FReply::Handled(); })
			[
				SNew(SBox).WidthOverride(180.f).HAlign(HAlign_Center).VAlign(VAlign_Center)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
					[
						SNew(SBox).WidthOverride(176.f).HeightOverride(99.f).Visibility(Thumb ? EVisibility::Visible : EVisibility::Collapsed)
						[ SNew(SImage).Image(Thumb) ]
					]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 4, 0, 0)
					[
						SNew(STextBlock).Text(Label).Font(Font(15, true)).ColorAndOpacity(Ink).Justification(ETextJustify::Center)
					]
				]
			]
		];
	}
	return SNew(SOverlay)
		+ SOverlay::Slot()
		[
			SNew(SBorder)
			.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
			.BorderBackgroundColor(FLinearColor(0.f, 0.01f, 0.05f, 0.6f))
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			Panel(
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 12)
				[ Text(LOCTEXT("Select", "WORK ORDERS"), 40, Accent, true) ]
				+ SVerticalBox::Slot().AutoHeight()
				[ Grid ]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 16, 0, 0)
				[ MakeButton(LOCTEXT("Back", "BACK"), Neutral, [W]() { if (W.IsValid()) W->ShowScreen(EWorkshopScreen::Title); }, 20, 180.f) ],
				FMargin(32.f))
		];
}

TSharedRef<SWidget> SWorkshopHUD::BuildHowTo()
{
	TWeakObjectPtr<AWorkshopPlayerController> W = Owner;
	using namespace HudStyle;
	TSharedRef<SVerticalBox> Box = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 14)
		[ Text(LOCTEXT("HowTitle", "HOW TO PLAY"), 40, Accent, true) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 4)
		[ SNew(STextBlock).Font(Font(19)).ColorAndOpacity(Ink).AutoWrapText(true)
			.Text(LOCTEXT("How1", "Your courier walks on its own. It falls when nothing holds it up and turns around at walls. You can't steer it. You can only build the world it walks through.")) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 4)
		[ SNew(STextBlock).Font(Font(19)).ColorAndOpacity(Ink).AutoWrapText(true)
			.Text(LOCTEXT("How2", "BUILD: click a part in the tray (or press 1-5) and click an empty cell, or drag it from the tray onto the board. Drag a placed part to move it, or click it to pick it up. Right-click removes it, or rotates an arrow. R rotates too.")) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 4, 0, 12)
		[ SNew(STextBlock).Font(Font(19)).ColorAndOpacity(Ink).AutoWrapText(true)
			.Text(LOCTEXT("How3", "RUN (Space) to test your machine. Stop at any time to tweak it. F changes speed. Fewer parts is more elegant.")) ];
	for (int32 P = 1; P < (int32)EPart::Count; ++P)
	{
		Box->AddSlot().AutoHeight().Padding(0, 3)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 12, 0)
			[ SNew(SBox).WidthOverride(200.f)[ Text(PartInfo::DisplayName((EPart)P), 19, PartInfo::Color((EPart)P), true) ] ]
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
			[ SNew(STextBlock).Font(Font(17)).ColorAndOpacity(Ink).AutoWrapText(true).Text(PartInfo::Description((EPart)P)) ]
		];
	}
	Box->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0, 18, 0, 0)
	[ MakeButton(LOCTEXT("Back2", "BACK"), Neutral, [W]() { if (W.IsValid()) W->ShowScreen(EWorkshopScreen::Title); }, 20, 180.f) ];

	return SNew(SOverlay)
		+ SOverlay::Slot()
		[
			SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(0.f, 0.01f, 0.05f, 0.6f))
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(900.f)[ Panel(Box, FMargin(36.f)) ]
		];
}

TSharedRef<SWidget> SWorkshopHUD::BuildCredits()
{
	TWeakObjectPtr<AWorkshopPlayerController> W = Owner;
	using namespace HudStyle;
	bool bAllDone = W.IsValid();
	for (int32 i = 0; W.IsValid() && i < W->GetLevelCount(); ++i)
	{
		bAllDone &= W->IsCompleted(i);
	}
	return SNew(SOverlay)
		+ SOverlay::Slot()
		[
			SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(0.f, 0.01f, 0.05f, 0.6f))
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(820.f)
			[
				Panel(
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 12)
					[ Text(bAllDone ? LOCTEXT("AllDone", "ALL DELIVERIES COMPLETE") : LOCTEXT("CreditsTitle", "CREDITS"), 36, Accent, true) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 4)
					[ SNew(STextBlock).Font(Font(19)).ColorAndOpacity(Ink).AutoWrapText(true).Justification(ETextJustify::Center)
						.Text(LOCTEXT("Cred1", "Paradox Workshop\nDesign & development: ohmcodes\nBuilt in Unreal Engine 5.9 (WebAssembly + WebGPU preview) with Claude Code.\nMade in 4 days for Bezi Jam 15. Themes: UNREAL + BLUEPRINT.")) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 12)
					[ SNew(STextBlock).Font(Font(16)).ColorAndOpacity(Dim).AutoWrapText(true).Justification(ETextJustify::Center)
						.Text(LOCTEXT("Cred2", "All visuals are built from engine primitives. All sounds were synthesized for this game. Font: Roboto (Apache 2.0). Mascot: the Bezi mascot, recoloured, used for Bezi Jam 15.")) ]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 12, 0, 0)
					[ MakeButton(LOCTEXT("Back3", "BACK"), Neutral, [W]() { if (W.IsValid()) W->ShowScreen(EWorkshopScreen::Title); }, 20, 180.f) ],
					FMargin(36.f))
			]
		];
}

// ---------------------------------------------------------------------------------------------------------------------

TSharedRef<SWidget> SWorkshopHUD::BuildPlaying()
{
	TWeakObjectPtr<AWorkshopPlayerController> W = Owner;
	using namespace HudStyle;
	AWorkshopPlayerController* PC = Owner.Get();
	ALevelBoard* Board = PC ? PC->GetBoard() : nullptr;
	if (!Board) return SNullWidget::NullWidget;
	const FLevelDef& Level = Board->GetLevel();
	const bool bBuild = Board->GetMode() == EBoardMode::Build;

	// Tray.
	TSharedRef<SHorizontalBox> Tray = SNew(SHorizontalBox);
	int32 KeyNum = 0;
	for (int32 P = 1; P < (int32)EPart::Count; ++P)
	{
		const EPart Part = (EPart)P;
		++KeyNum;
		if (Level.TrayCount(Part) <= 0) continue;
		Tray->AddSlot().AutoWidth().Padding(6.f, 0.f)
		[
			// A tile, not an SButton: a button captures the mouse while pressed, which would hide a drag onto the board
			// from the game. Pressing selects the part (a click) and starts a drag; releasing over the board places it.
			Block<SBorder>(SNew(SBorder)
			.BorderImage(TrayTileBrush())
			.Padding(FMargin(12.f, 8.f))
			.IsEnabled(bBuild)
			.BorderBackgroundColor_Lambda([W, Part]()
			{
				const bool bSel = W.IsValid() && W->GetSelectedPart() == Part;
				const FLinearColor C = PartInfo::Color(Part);
				return FSlateColor(bSel ? C : C * 0.35f + FLinearColor(0.02f, 0.05f, 0.12f) * 0.65f);
			})
			.OnMouseButtonDown_Lambda([W, Part](const FGeometry&, const FPointerEvent& E)
			{
				if (W.IsValid() && E.GetEffectingButton() == EKeys::LeftMouseButton) { W->BeginTrayDrag(Part); W->SelectPart(Part); }
				return FReply::Handled();
			})
			[
				SNew(SBox).MinDesiredWidth(170.f).HAlign(HAlign_Center)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 8, 0)
					[
						SNew(SBox).WidthOverride(44.f).HeightOverride(44.f)
						.Visibility(PartIconBrush(Part) ? EVisibility::Visible : EVisibility::Collapsed)
						[ SNew(SImage).Image(PartIconBrush(Part)) ]
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)
					[ Text(PartInfo::DisplayName(Part), 17, Ink, true) ]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)
					[
						Text(TAttribute<FText>::CreateLambda([W, Part, KeyNum]()
						{
							ALevelBoard* B = W.IsValid() ? W->GetBoard() : nullptr;
							const int32 Left = B ? B->GetRemaining(Part) : 0;
							if (Part == EPart::Arrow && W.IsValid())
							{
								return FText::Format(LOCTEXT("TrayArrow", "x{0}   [{1}]   {2}"), Left, KeyNum, DirName(W->GetPlacementDir()));
							}
							return FText::Format(LOCTEXT("TrayCount", "x{0}   [{1}]"), Left, KeyNum);
						}), 15, Ink)
					]
					]
				]
			])
		];
		// Named so the input self test can press it.
		HudStyle::Named().Add(PartInfo::DisplayName(Part).ToString(), Tray->GetChildren()->GetChildAt(Tray->GetChildren()->Num() - 1));
	}

	TSharedRef<SOverlay> Root = SNew(SOverlay).Visibility(EVisibility::SelfHitTestInvisible)
		// Top-left: level card.
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(20.f)
		[
			SNew(SBox).MaxDesiredWidth(720.f)
			[
				Panel(
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[ Text(FText::Format(LOCTEXT("LevelOf", "WORK ORDER {0} / {1}"), PC->GetLevelIndex() + 1, PC->GetLevelCount()), 15, Dim, true) ]
					+ SVerticalBox::Slot().AutoHeight()
					[ Text(FText::FromString(Level.Name), 30, Ink, true) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 4, 0, 0)
					[ SNew(STextBlock).Text(FText::FromString(Level.Hint)).Font(Font(17)).ColorAndOpacity(Ink).WrapTextAt(680.f) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 6, 0, 0)
					[
						SNew(STextBlock).Font(Font(17, true)).ColorAndOpacity(FLinearColor(0.45f, 0.9f, 1.0f)).WrapTextAt(680.f)
						.Visibility(Board->IsPastSelfLevel() ? EVisibility::Visible : EVisibility::Collapsed)
						.Text(Board->GetPastTrailLength() > 0
							? FText::Format(LOCTEXT("PastOn", "PAST SELF: {0} steps recorded. It walks beside your next run. CLEAR forgets it."), Board->GetPastTrailLength() - 1)
							: LOCTEXT("PastOff", "NO PAST SELF YET. Your next run is recorded as one."))
					],
					FMargin(18.f, 12.f))
			]
		]
		// Top-right: menu buttons.
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(20.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().Padding(6, 0)
			[ MakeButton(LOCTEXT("Clear", "CLEAR"), Neutral, [W]() { if (W.IsValid()) W->ResetMachine(); }, 17) ]
			+ SHorizontalBox::Slot().AutoWidth().Padding(6, 0)
			[ MakeButton(LOCTEXT("Menu", "LEVELS  [M]"), Neutral, [W]() { if (W.IsValid()) W->ShowScreen(EWorkshopScreen::LevelSelect); }, 17) ]
		]
		// Bottom: status line, tray, run controls.
		+ SOverlay::Slot().HAlign(HAlign_Fill).VAlign(VAlign_Bottom).Padding(20.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 10)
			[
				Text(TAttribute<FText>::CreateLambda([W]() { return W.IsValid() ? W->GetStatusText() : FText::GetEmpty(); }), 18, Ink)
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f).HAlign(HAlign_Left).VAlign(VAlign_Center)
				[
					MakeButton(TAttribute<FText>::CreateLambda([W]()
					{
						ALevelBoard* B = W.IsValid() ? W->GetBoard() : nullptr;
						return FText::Format(LOCTEXT("Speed", "SPEED x{0}"), FText::AsNumber(B ? (int32)B->GetSpeed() : 1));
					}), Neutral, [W]() { if (W.IsValid()) W->CycleSpeed(); }, 17)
				]
				+ SHorizontalBox::Slot().AutoWidth().HAlign(HAlign_Center).VAlign(VAlign_Center)
				[ Tray ]
				+ SHorizontalBox::Slot().FillWidth(1.f).HAlign(HAlign_Right).VAlign(VAlign_Center)
				[
					MakeButton(bBuild ? LOCTEXT("Run", "RUN  [Space]") : LOCTEXT("Stop", "STOP  [Space]"),
						bBuild ? RunGreen : StopRed, [W]() { if (W.IsValid()) W->ToggleRun(); }, 24, 200.f)
				]
			]
		];

	const EBoardMode Mode = Board->GetMode();
	if (Mode == EBoardMode::Won || Mode == EBoardMode::Failed)
	{
		Root->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Center)[ BuildResultBanner() ];
	}
	return Root;
}

TSharedRef<SWidget> SWorkshopHUD::BuildResultBanner()
{
	TWeakObjectPtr<AWorkshopPlayerController> W = Owner;
	using namespace HudStyle;
	AWorkshopPlayerController* PC = Owner.Get();
	ALevelBoard* Board = PC->GetBoard();
	const bool bWon = Board->GetMode() == EBoardMode::Won;

	TSharedRef<SVerticalBox> Box = SNew(SVerticalBox);
	if (bWon)
	{
		const int32 Used = Board->GetPlayerPartCount();
		const int32 Par = PC->GetParParts(PC->GetLevelIndex());
		const FText Rating = Used < Par ? LOCTEXT("Genius", "PARADOX GENIUS: fewer parts than the designer!")
			: (Used == Par ? LOCTEXT("Elegant", "ELEGANT: matched the designer's machine.")
			: FText::Format(LOCTEXT("Works", "IT WORKS. The designer used {0} parts. Can you?"), Par));
		Box->AddSlot().AutoHeight().HAlign(HAlign_Center)[ Text(LOCTEXT("Delivered", "DELIVERED!"), 52, RunGreen, true) ];
		Box->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0, 6)
		[ Text(FText::Format(LOCTEXT("Stats", "{0} parts  |  {1} steps"), Used, Board->GetStepCount()), 20, Ink) ];
		Box->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0, 2, 0, 16)[ Text(Rating, 18, Accent) ];
		Box->AddSlot().AutoHeight().HAlign(HAlign_Center)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().Padding(8, 0)
			[ MakeButton(LOCTEXT("Rebuild", "REBUILD"), Neutral, [W]() { if (W.IsValid()) W->ToggleRun(); }, 20, 160.f) ]
			+ SHorizontalBox::Slot().AutoWidth().Padding(8, 0)
			[ MakeButton(PC->IsLastLevel() ? LOCTEXT("Finish", "FINISH") : LOCTEXT("Next", "NEXT  [Space]"), RunGreen,
				[W]() { if (W.IsValid()) W->NextLevel(); }, 22, 200.f) ]
		];
	}
	else
	{
		Box->AddSlot().AutoHeight().HAlign(HAlign_Center)[ Text(LOCTEXT("Failed", "MACHINE MALFUNCTION"), 40, StopRed, true) ];
		Box->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0, 8, 0, 16)[ Text(FText::FromString(Board->GetFailReason()), 20, Ink) ];
		Box->AddSlot().AutoHeight().HAlign(HAlign_Center)
		[ MakeButton(LOCTEXT("Tweak", "TWEAK MACHINE  [Space]"), Neutral, [W]() { if (W.IsValid()) W->ToggleRun(); }, 22, 260.f) ];
	}
	return Panel(Box, FMargin(40.f, 26.f));
}

// ---------------------------------------------------------------------------------------------------------------------
// Prototype lab

TSharedRef<SWidget> SWorkshopHUD::BuildPrototypes()
{
	TWeakObjectPtr<AWorkshopPlayerController> W = Owner;
	using namespace HudStyle;
	TSharedRef<SUniformGridPanel> Grid = SNew(SUniformGridPanel).SlotPadding(FMargin(8.f));
	for (int32 i = 0; i < ProtoLibrary::Num(); ++i)
	{
		TUniquePtr<FProtoGame> G = ProtoLibrary::Create(i);
		if (!G) continue;
		Grid->AddSlot(i % 5, i / 5)
		[
			Block<SButton>(SNew(SButton)
			.ButtonStyle(Button())
			.IsFocusable(false)
			.ButtonColorAndOpacity(Neutral)
			.OnClicked_Lambda([W, i]() { if (W.IsValid()) W->OpenPrototype(i); return FReply::Handled(); })
			[
				SNew(SBox).WidthOverride(220.f).HeightOverride(128.f).VAlign(VAlign_Center)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
					[ Text(FText::Format(LOCTEXT("ProtoNum", "P{0}"), i + 1), 14, Dim, true) ]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
					[ Text(G->GetName(), 19, Ink, true) ]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 4, 0, 0)
					[ SNew(STextBlock).Text(G->GetRule()).Font(Font(14)).ColorAndOpacity(Accent).AutoWrapText(true).Justification(ETextJustify::Center) ]
				]
			])
		];
	}
	return SNew(SOverlay)
		+ SOverlay::Slot()
		[
			SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(0.f, 0.01f, 0.05f, 0.6f))
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			Panel(
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
				[ Text(LOCTEXT("ProtoTitle", "PROTOTYPE LAB"), 40, Accent, true) ]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 4, 0, 12)
				[ Text(LOCTEXT("ProtoSub", "Ten small experiments. Each breaks one rule of reality, and you build the impossible thing."), 17, Ink) ]
				+ SVerticalBox::Slot().AutoHeight()
				[ Grid ]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 16, 0, 0)
				[ MakeButton(LOCTEXT("ProtoBack", "BACK"), Neutral, [W]() { if (W.IsValid()) W->ShowScreen(EWorkshopScreen::Title); }, 20, 180.f) ],
				FMargin(32.f))
		];
}

TSharedRef<SWidget> SWorkshopHUD::BuildProtoPlaying()
{
	TWeakObjectPtr<AWorkshopPlayerController> W = Owner;
	using namespace HudStyle;
	AWorkshopPlayerController* PC = Owner.Get();
	AProtoBoard* ProtoBoard = PC ? PC->GetProto() : nullptr;
	FProtoGame* G = ProtoBoard ? ProtoBoard->GetGame() : nullptr;
	if (!G) return SNullWidget::NullWidget;
	const bool bBuild = G->GetState() == EProtoState::Build;

	TSharedRef<SHorizontalBox> ToolBar = SNew(SHorizontalBox);
	for (int32 t = 0; t < G->Tools.Num(); ++t)
	{
		const FProtoTool& Tool = G->Tools[t];
		if (Tool.Limit <= 0) continue;
		const bool bSel = G->SelectedTool == t;
		const FLinearColor C = Tool.Color;
		ToolBar->AddSlot().AutoWidth().Padding(6.f, 0.f)
		[
			Block<SButton>(SNew(SButton)
			.ButtonStyle(Button())
			.IsFocusable(false)
			.IsEnabled(bBuild)
			.ButtonColorAndOpacity(FSlateColor(bSel ? C : C * 0.35f + FLinearColor(0.02f, 0.05f, 0.12f) * 0.65f))
			.OnClicked_Lambda([W, t]() { if (W.IsValid()) W->SelectProtoTool(t); return FReply::Handled(); })
			[
				SNew(SBox).MinDesiredWidth(150.f).HAlign(HAlign_Center)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
					[ Text(Tool.Name, 17, Ink, true) ]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
					[ Text(FText::Format(LOCTEXT("ProtoToolCount", "x{0}   [{1}]"), G->Remaining(t), t + 1), 15, Ink) ]
				]
			])
		];
	}

	TSharedRef<SOverlay> Root = SNew(SOverlay).Visibility(EVisibility::SelfHitTestInvisible)
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(20.f)
		[
			SNew(SBox).MaxDesiredWidth(760.f)
			[
				Panel(
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[ Text(FText::Format(LOCTEXT("ProtoOf", "PROTOTYPE {0} / {1}"), ProtoBoard->GetIndex() + 1, ProtoLibrary::Num()), 15, Dim, true) ]
					+ SVerticalBox::Slot().AutoHeight()
					[ Text(G->GetName(), 30, Ink, true) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 2, 0, 0)
					[ SNew(STextBlock).Text(FText::Format(LOCTEXT("ProtoRuleFmt", "BROKEN RULE: {0}"), G->GetRule())).Font(Font(18, true)).ColorAndOpacity(Accent).WrapTextAt(720.f) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 4, 0, 0)
					[ SNew(STextBlock).Text(G->GetHint()).Font(Font(17)).ColorAndOpacity(Ink).WrapTextAt(720.f) ],
					FMargin(18.f, 12.f))
			]
		]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(20.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().Padding(6, 0)
			[ MakeButton(LOCTEXT("ProtoClear", "CLEAR"), Neutral, [W]() { if (W.IsValid()) W->ClearProto(); }, 17) ]
			+ SHorizontalBox::Slot().AutoWidth().Padding(6, 0)
			[ MakeButton(LOCTEXT("ProtoMenu", "LAB  [M]"), Neutral, [W]() { if (W.IsValid()) W->ShowScreen(EWorkshopScreen::Prototypes); }, 17) ]
		]
		+ SOverlay::Slot().HAlign(HAlign_Fill).VAlign(VAlign_Bottom).Padding(20.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).HAlign(HAlign_Left).VAlign(VAlign_Center)
			[
				MakeButton(TAttribute<FText>::CreateLambda([W]()
				{
					AProtoBoard* B = W.IsValid() ? W->GetProto() : nullptr;
					return FText::Format(LOCTEXT("ProtoSpeed", "SPEED x{0}"), FText::AsNumber(B ? (int32)B->GetSpeed() : 1));
				}), Neutral, [W]() { if (W.IsValid()) W->CycleProtoSpeed(); }, 17)
			]
			+ SHorizontalBox::Slot().AutoWidth().HAlign(HAlign_Center).VAlign(VAlign_Center)
			[ ToolBar ]
			+ SHorizontalBox::Slot().FillWidth(1.f).HAlign(HAlign_Right).VAlign(VAlign_Center)
			[
				MakeButton(bBuild ? LOCTEXT("ProtoRun", "RUN  [Space]") : LOCTEXT("ProtoStop", "STOP  [Space]"),
					bBuild ? RunGreen : StopRed, [W]() { if (W.IsValid()) W->ToggleProtoRun(); }, 24, 200.f)
			]
		];

	if (G->GetState() == EProtoState::Won || G->GetState() == EProtoState::Failed)
	{
		const bool bWon = G->GetState() == EProtoState::Won;
		const int32 Next = (ProtoBoard->GetIndex() + 1) % ProtoLibrary::Num();
		TSharedRef<SVerticalBox> Box = SNew(SVerticalBox);
		Box->AddSlot().AutoHeight().HAlign(HAlign_Center)
		[ Text(bWon ? LOCTEXT("ProtoWon", "IMPOSSIBLE. DONE.") : LOCTEXT("ProtoLost", "REALITY WON THIS ROUND"), bWon ? 48 : 38, bWon ? RunGreen : StopRed, true) ];
		Box->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0, 8, 0, 16)[ Text(G->GetMessage(), 20, Ink) ];
		TSharedRef<SHorizontalBox> Buttons = SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().Padding(8, 0)
			[ MakeButton(LOCTEXT("ProtoRebuild", "REBUILD  [Space]"), Neutral, [W]() { if (W.IsValid()) W->ToggleProtoRun(); }, 20, 200.f) ];
		if (bWon)
		{
			Buttons->AddSlot().AutoWidth().Padding(8, 0)
			[ MakeButton(LOCTEXT("ProtoNext", "NEXT PROTOTYPE"), RunGreen, [W, Next]() { if (W.IsValid()) W->OpenPrototype(Next); }, 20, 220.f) ];
		}
		Box->AddSlot().AutoHeight().HAlign(HAlign_Center)[ Buttons ];
		Root->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Center)[ Panel(Box, FMargin(40.f, 26.f)) ];
	}
	return Root;
}

#undef LOCTEXT_NAMESPACE
