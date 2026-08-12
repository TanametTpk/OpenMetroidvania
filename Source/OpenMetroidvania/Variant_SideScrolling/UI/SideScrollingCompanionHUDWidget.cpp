// Copyright Epic Games, Inc. All Rights Reserved.

#include "SideScrollingCompanionHUDWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/BorderSlot.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/ProgressBar.h"
#include "Components/SafeZone.h"
#include "Components/SizeBox.h"
#include "Components/SizeBoxSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/World.h"
#include "TimerManager.h"

void USideScrollingCompanionHUDWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (!WidgetTree)
	{
		return;
	}

	USafeZone* SafeZone = WidgetTree->ConstructWidget<USafeZone>(USafeZone::StaticClass(), TEXT("CompanionSafeZone"));
	WidgetTree->RootWidget = SafeZone;

	UCanvasPanel* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("CompanionCanvas"));
	SafeZone->AddChild(Canvas);

	CompanionPanel = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("CompanionPanel"));
	CompanionPanel->SetPadding(FMargin(12.0f, 9.0f));
	UCanvasPanelSlot* PanelSlot = Canvas->AddChildToCanvas(CompanionPanel);
	PanelSlot->SetAnchors(FAnchors(0.69f, 0.035f, 0.965f, 0.155f));
	PanelSlot->SetOffsets(FMargin(0.0f));

	UVerticalBox* Content = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("CompanionContent"));
	if (UBorderSlot* ContentSlot = Cast<UBorderSlot>(CompanionPanel->AddChild(Content)))
	{
		ContentSlot->SetHorizontalAlignment(HAlign_Fill);
		ContentSlot->SetVerticalAlignment(VAlign_Fill);
	}

	CompanionNameText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("CompanionName"));
	CompanionNameText->SetText(NSLOCTEXT("CompanionHUD", "DemonLordName", "Demon Lord  [Q / LB]"));
	CompanionNameText->SetShadowOffset(FVector2D(1.0f, 1.0f));
	CompanionNameText->SetShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.85f));
	FSlateFontInfo NameFont = CompanionNameText->GetFont();
	NameFont.Size = 17;
	CompanionNameText->SetFont(NameFont);
	Content->AddChildToVerticalBox(CompanionNameText)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 5.0f));

	UHorizontalBox* HeartRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("HeartRow"));
	Content->AddChildToVerticalBox(HeartRow)->SetHorizontalAlignment(HAlign_Fill);

	USizeBox* BarSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("HeartBarSize"));
	BarSize->SetHeightOverride(18.0f);
	if (UHorizontalBoxSlot* BarRowSlot = HeartRow->AddChildToHorizontalBox(BarSize))
	{
		BarRowSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		BarRowSlot->SetVerticalAlignment(VAlign_Center);
	}

	HeartBar = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(), TEXT("HeartBar"));
	if (USizeBoxSlot* HeartBarSlot = Cast<USizeBoxSlot>(BarSize->AddChild(HeartBar)))
	{
		HeartBarSlot->SetHorizontalAlignment(HAlign_Fill);
		HeartBarSlot->SetVerticalAlignment(VAlign_Fill);
	}

	HeartValueText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("HeartValue"));
	HeartValueText->SetJustification(ETextJustify::Right);
	if (UHorizontalBoxSlot* ValueSlot = HeartRow->AddChildToHorizontalBox(HeartValueText))
	{
		ValueSlot->SetSize(FSlateChildSize(ESlateSizeRule::Automatic));
		ValueSlot->SetPadding(FMargin(10.0f, 0.0f, 0.0f, 0.0f));
		ValueSlot->SetVerticalAlignment(VAlign_Center);
	}

	StatusText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("CompanionStatus"));
	FSlateFontInfo StatusFont = StatusText->GetFont();
	StatusFont.Size = 12;
	StatusText->SetFont(StatusFont);
	Content->AddChildToVerticalBox(StatusText)->SetPadding(FMargin(0.0f, 4.0f, 0.0f, 0.0f));

	SetVisibility(ESlateVisibility::Collapsed);
}

void USideScrollingCompanionHUDWidget::SetCompanionSnapshot(ESideScrollingCompanionHUDState State,
	float CurrentHeart, float MaxHeart)
{
	CurrentState = State;
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(StatusResetTimer);
	}
	if (State == ESideScrollingCompanionHUDState::Locked)
	{
		HideCompanion();
		return;
	}

	const float SafeMaxHeart = FMath::Max(0.0f, MaxHeart);
	const float SafeCurrentHeart = FMath::Clamp(CurrentHeart, 0.0f, SafeMaxHeart);
	if (HeartBar)
	{
		HeartBar->SetPercent(SafeMaxHeart > 0.0f ? SafeCurrentHeart / SafeMaxHeart : 0.0f);
	}
	if (HeartValueText)
	{
		HeartValueText->SetText(FText::Format(
			NSLOCTEXT("CompanionHUD", "HeartValueFormat", "{0} / {1}"),
			FText::AsNumber(FMath::RoundToInt(SafeCurrentHeart)),
			FText::AsNumber(FMath::RoundToInt(SafeMaxHeart))));
	}

	ApplyStateVisuals(State);
	SetVisibility(ESlateVisibility::HitTestInvisible);
}

void USideScrollingCompanionHUDWidget::HideCompanion()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(StatusResetTimer);
	}
	SetVisibility(ESlateVisibility::Collapsed);
}

void USideScrollingCompanionHUDWidget::ShowAssistRejected(
	const FText& Reason,
	const float Duration)
{
	if (!StatusText || CurrentState == ESideScrollingCompanionHUDState::Locked)
	{
		return;
	}

	StatusText->SetText(Reason);
	StatusText->SetColorAndOpacity(FSlateColor(FLinearColor(1.0f, 0.55f, 0.08f, 1.0f)));
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(
			StatusResetTimer,
			this,
			&USideScrollingCompanionHUDWidget::RestoreStateStatus,
			FMath::Max(0.1f, Duration),
			false);
	}
}

void USideScrollingCompanionHUDWidget::NativeDestruct()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(StatusResetTimer);
	}
	Super::NativeDestruct();
}

void USideScrollingCompanionHUDWidget::RestoreStateStatus()
{
	ApplyStateVisuals(CurrentState);
}

void USideScrollingCompanionHUDWidget::ApplyStateVisuals(ESideScrollingCompanionHUDState State)
{
	FLinearColor PanelColor(0.035f, 0.015f, 0.055f, 0.94f);
	FLinearColor AccentColor(0.88f, 0.08f, 0.32f, 1.0f);
	FText Status = NSLOCTEXT("CompanionHUD", "AlliedStatus", "Ready to assist");

	switch (State)
	{
	case ESideScrollingCompanionHUDState::RebellionPending:
		PanelColor = FLinearColor(0.14f, 0.008f, 0.012f, 0.96f);
		AccentColor = FLinearColor(1.0f, 0.035f, 0.02f, 1.0f);
		Status = NSLOCTEXT("CompanionHUD", "PendingStatus", "Rebellion pending - reach a checkpoint");
		break;

	case ESideScrollingCompanionHUDState::Transitioning:
		PanelColor = FLinearColor(0.14f, 0.008f, 0.012f, 0.96f);
		AccentColor = FLinearColor(1.0f, 0.035f, 0.02f, 1.0f);
		Status = NSLOCTEXT("CompanionHUD", "TransitionStatus", "The Demon Lord is waiting...");
		break;

	case ESideScrollingCompanionHUDState::Rebelling:
		PanelColor = FLinearColor(0.17f, 0.005f, 0.005f, 0.98f);
		AccentColor = FLinearColor(1.0f, 0.0f, 0.0f, 1.0f);
		Status = NSLOCTEXT("CompanionHUD", "RebellingStatus", "REBELLION");
		break;

	case ESideScrollingCompanionHUDState::Lost:
		PanelColor = FLinearColor(0.035f, 0.035f, 0.04f, 0.94f);
		AccentColor = FLinearColor(0.24f, 0.24f, 0.27f, 1.0f);
		Status = NSLOCTEXT("CompanionHUD", "LostStatus", "Bond broken - assist lost");
		break;

	case ESideScrollingCompanionHUDState::Allied:
	case ESideScrollingCompanionHUDState::Locked:
	default:
		break;
	}

	if (CompanionPanel)
	{
		CompanionPanel->SetBrushColor(PanelColor);
	}
	if (CompanionNameText)
	{
		CompanionNameText->SetColorAndOpacity(FSlateColor(AccentColor));
	}
	if (HeartBar)
	{
		HeartBar->SetFillColorAndOpacity(AccentColor);
	}
	if (HeartValueText)
	{
		HeartValueText->SetColorAndOpacity(FSlateColor(FLinearColor::White));
	}
	if (StatusText)
	{
		StatusText->SetText(Status);
		StatusText->SetColorAndOpacity(FSlateColor(AccentColor));
	}
}
