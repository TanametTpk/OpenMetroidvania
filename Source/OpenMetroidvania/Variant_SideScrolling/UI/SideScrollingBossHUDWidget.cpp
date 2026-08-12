// Copyright Epic Games, Inc. All Rights Reserved.

#include "SideScrollingBossHUDWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Border.h"
#include "Components/BorderSlot.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ProgressBar.h"
#include "Components/SafeZone.h"
#include "Components/SizeBox.h"
#include "Components/SizeBoxSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"

void USideScrollingBossHUDWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (!WidgetTree)
	{
		return;
	}

	USafeZone* SafeZone = WidgetTree->ConstructWidget<USafeZone>(USafeZone::StaticClass(), TEXT("BossSafeZone"));
	WidgetTree->RootWidget = SafeZone;

	UCanvasPanel* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("BossCanvas"));
	SafeZone->AddChild(Canvas);

	BossPanel = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("BossPanel"));
	UCanvasPanelSlot* PanelSlot = Canvas->AddChildToCanvas(BossPanel);
	PanelSlot->SetAnchors(FAnchors(0.04f, 0.875f, 0.96f, 0.965f));
	PanelSlot->SetOffsets(FMargin(0.0f));

	BossNameText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("BossName"));
	BossNameText->SetJustification(ETextJustify::Left);
	BossNameText->SetColorAndOpacity(FSlateColor(FLinearColor(0.83f, 0.76f, 0.62f, 1.0f)));
	BossNameText->SetShadowOffset(FVector2D(1.0f, 1.0f));
	BossNameText->SetShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.85f));
	FSlateFontInfo Font = BossNameText->GetFont();
	Font.Size = 18;
	Font.TypefaceFontName = TEXT("Regular");
	BossNameText->SetFont(Font);
	UVerticalBoxSlot* NameSlot = BossPanel->AddChildToVerticalBox(BossNameText);
	NameSlot->SetHorizontalAlignment(HAlign_Fill);
	NameSlot->SetPadding(FMargin(2.0f, 0.0f, 0.0f, 4.0f));

	USizeBox* BarSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("BossBarSize"));
	BarSize->SetHeightOverride(28.0f);
	BossPanel->AddChildToVerticalBox(BarSize)->SetHorizontalAlignment(HAlign_Fill);

	UBorder* BarFrame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("BossBarFrame"));
	BarFrame->SetBrushColor(FLinearColor(0.008f, 0.006f, 0.008f, 0.96f));
	BarFrame->SetPadding(FMargin(3.0f));
	if (USizeBoxSlot* FrameSlot = Cast<USizeBoxSlot>(BarSize->AddChild(BarFrame)))
	{
		FrameSlot->SetHorizontalAlignment(HAlign_Fill);
		FrameSlot->SetVerticalAlignment(VAlign_Fill);
	}

	UOverlay* BarOverlay = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("BossBarOverlay"));
	if (UBorderSlot* OverlayContainerSlot = Cast<UBorderSlot>(BarFrame->AddChild(BarOverlay)))
	{
		OverlayContainerSlot->SetHorizontalAlignment(HAlign_Fill);
		OverlayContainerSlot->SetVerticalAlignment(VAlign_Fill);
	}

	DamageBar = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(), TEXT("BossDamageBar"));
	DamageBar->SetFillColorAndOpacity(FLinearColor(0.46f, 0.09f, 0.035f, 1.0f));
	if (UOverlaySlot* DamageSlot = BarOverlay->AddChildToOverlay(DamageBar))
	{
		DamageSlot->SetHorizontalAlignment(HAlign_Fill);
		DamageSlot->SetVerticalAlignment(VAlign_Fill);
	}

	HealthBar = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(), TEXT("BossHealthBar"));
	HealthBar->SetFillColorAndOpacity(FLinearColor(0.68f, 0.012f, 0.035f, 1.0f));
	if (UOverlaySlot* HealthSlot = BarOverlay->AddChildToOverlay(HealthBar))
	{
		HealthSlot->SetHorizontalAlignment(HAlign_Fill);
		HealthSlot->SetVerticalAlignment(VAlign_Fill);
	}

	SetVisibility(ESlateVisibility::Collapsed);
}

void USideScrollingBossHUDWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (DamageBar)
	{
		DamageBar->SetPercent(FMath::FInterpConstantTo(DamageBar->GetPercent(), TargetPercent, InDeltaTime, 0.22f));
	}

	if (bShowing)
	{
		TransitionAlpha = FMath::Min(1.0f, TransitionAlpha + InDeltaTime / 0.25f);
		if (TransitionAlpha >= 1.0f)
		{
			bShowing = false;
		}
		ApplyTransitionVisuals();
	}
	else if (bHiding)
	{
		TransitionAlpha = FMath::Max(0.0f, TransitionAlpha - InDeltaTime / 0.2f);
		ApplyTransitionVisuals();
		if (TransitionAlpha <= 0.0f)
		{
			bHiding = false;
			SetVisibility(ESlateVisibility::Collapsed);
		}
	}
}

void USideScrollingBossHUDWidget::ShowBoss(FText BossName, float CurrentHealth, float MaxHealth)
{
	if (BossNameText)
	{
		BossNameText->SetText(BossName);
	}

	const float Percent = MaxHealth > 0.0f ? CurrentHealth / MaxHealth : 0.0f;
	TargetPercent = Percent;
	if (HealthBar)
	{
		HealthBar->SetPercent(Percent);
	}
	if (DamageBar)
	{
		DamageBar->SetPercent(Percent);
	}

	TransitionAlpha = 0.0f;
	bShowing = true;
	bHiding = false;
	SetVisibility(ESlateVisibility::HitTestInvisible);
	ApplyTransitionVisuals();
}

void USideScrollingBossHUDWidget::UpdateBossHealth(float CurrentHealth, float MaxHealth)
{
	TargetPercent = MaxHealth > 0.0f ? CurrentHealth / MaxHealth : 0.0f;
	if (HealthBar)
	{
		HealthBar->SetPercent(TargetPercent);
	}
}

void USideScrollingBossHUDWidget::HideBoss()
{
	if (GetVisibility() == ESlateVisibility::Collapsed)
	{
		return;
	}

	bShowing = false;
	bHiding = true;
	TransitionAlpha = FMath::Max(TransitionAlpha, 1.0f);
}

void USideScrollingBossHUDWidget::ApplyTransitionVisuals()
{
	if (!BossPanel)
	{
		return;
	}

	const float EasedAlpha = FMath::InterpEaseOut(0.0f, 1.0f, TransitionAlpha, 2.0f);
	BossPanel->SetRenderOpacity(EasedAlpha);
	BossPanel->SetRenderTranslation(FVector2D(0.0f, (1.0f - EasedAlpha) * 26.0f));
}
