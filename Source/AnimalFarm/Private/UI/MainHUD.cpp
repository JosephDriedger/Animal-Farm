// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/MainHUD.h"

#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/CurrencyComponent.h"
#include "Components/TextBlock.h"
#include "GameFramework/Pawn.h"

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

	MoneyText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("MoneyText"));
	FSlateFontInfo Font = MoneyText->GetFont();
	Font.Size = 28;
	MoneyText->SetFont(Font);
	MoneyText->SetColorAndOpacity(FSlateColor(FLinearColor(1.0f, 0.85f, 0.3f)));
	MoneyText->SetShadowOffset(FVector2D(2.0f, 2.0f));
	MoneyText->SetShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.75f));
	MoneyText->SetVisibility(ESlateVisibility::HitTestInvisible);

	UCanvasPanelSlot* CanvasSlot = Canvas->AddChildToCanvas(MoneyText);
	CanvasSlot->SetAnchors(FAnchors(1.0f, 0.0f));
	CanvasSlot->SetAlignment(FVector2D(1.0f, 0.0f));
	CanvasSlot->SetPosition(FVector2D(-32.0f, 24.0f));
	CanvasSlot->SetAutoSize(true);
}

void UMainHUD::RefreshMoneyText(int32 NewTotal)
{
	if (MoneyText) MoneyText->SetText(FText::Format(NSLOCTEXT("HUD", "Money", "${0}"), FText::AsNumber(NewTotal)));
}
