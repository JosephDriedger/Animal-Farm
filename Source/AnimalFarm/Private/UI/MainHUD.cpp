// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/MainHUD.h"

#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/CurrencyComponent.h"
#include "Components/TextBlock.h"
#include "GameFramework/Pawn.h"
#include "UI/FarmUIStyle.h"

void UMainHUD::NativeConstruct()
{
	Super::NativeConstruct();
	
	if (APlayerController* PC = GetOwningPlayer())
	{
		if (APawn* Pawn = PC->GetPawn())
		{
			CurrencyComponent = Pawn->FindComponentByClass<UCurrencyComponent>();
		}
	}
	
	if (CurrencyComponent)
	{
		if (!MoneyText) CreateDefaultMoneyText();
		CurrencyComponent->OnMoneyChanged.AddUniqueDynamic(this, &UMainHUD::RefreshMoneyText);
		RefreshMoneyText(CurrencyComponent->GetMoney());
	}
}

void UMainHUD::NativeDestruct()
{
	if (CurrencyComponent)
	{
		CurrencyComponent->OnMoneyChanged.RemoveDynamic(this, &UMainHUD::RefreshMoneyText);
	}
	Super::NativeDestruct();
}

void UMainHUD::CreateDefaultMoneyText()
{
	UCanvasPanel* Canvas = WidgetTree ? Cast<UCanvasPanel>(WidgetTree->RootWidget) : nullptr;
	if (!Canvas) return;

	// Gold coin and amount in a dark pill, matching the shop header.
	UTextBlock* Amount = nullptr;
	UWidget* Pill = FarmUI::MakeMoneyPill(WidgetTree, Amount, 22.0f);
	MoneyText = Amount;
	Pill->SetVisibility(ESlateVisibility::HitTestInvisible);

	UCanvasPanelSlot* CanvasSlot = Canvas->AddChildToCanvas(Pill);
	CanvasSlot->SetAnchors(FAnchors(1.0f, 0.0f));
	CanvasSlot->SetAlignment(FVector2D(1.0f, 0.0f));
	CanvasSlot->SetPosition(FVector2D(-32.0f, 24.0f));
	CanvasSlot->SetAutoSize(true);
}

void UMainHUD::RefreshMoneyText(int32 NewTotal)
{
	if (MoneyText) MoneyText->SetText(FText::Format(NSLOCTEXT("HUD", "Money", "${0}"), FText::AsNumber(NewTotal)));
}
