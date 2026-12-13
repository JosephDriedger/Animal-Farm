#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Blueprint/UserWidget.h"
#include "Components/BuildModeComponent.h"
#include "Components/CurrencyComponent.h"
#include "Components/FarmOrdersComponent.h"
#include "Components/InventoryComponent.h"
#include "Components/ShopComponent.h"
#include "Components/StorageComponent.h"
#include "Core/FarmGameUserSettings.h"
#include "Core/FarmMenuSubsystem.h"
#include "Data/ItemCatalog.h"
#include "Data/ItemDataAsset.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "TextureResource.h"
#include "HAL/FileManager.h"
#include "ImageUtils.h"
#include "Misc/Paths.h"
#include "RenderingThread.h"
#include "TextureCompiler.h"
#include "Slate/WidgetRenderer.h"
#include "Styling/CoreStyle.h"
#include "UI/BuildModeWidget.h"
#include "UI/ConfirmWidget.h"
#include "UI/FarmUIStyle.h"
#include "UI/GuidePromptWidget.h"
#include "UI/InventoryWidget.h"
#include "UI/OrderBoardWidget.h"
#include "UI/FarmJournalWidget.h"
#include "Components/FarmMilestonesComponent.h"
#include "UI/MainMenuWidget.h"
#include "UI/PauseMenuWidget.h"
#include "UI/SaveSlotWidget.h"
#include "UI/SettingsWidget.h"
#include "UI/ShopWidget.h"
#include "UI/StorageWidget.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SOverlay.h"

// Builds every panel the way the game shows it, so a broken panel fails here. With
// -UIGallery (and without -nullrhi) it also renders each one at 1920x1080, placed and sized as
// in game, to Saved/Automation/UIGallery/. -UIGalleryBackground=<png> puts a farm screenshot
// behind them.

namespace UIGallery
{
	struct FShot
	{
		FString Name;
		UUserWidget* Panel = nullptr;
		FVector2D Size;
		// Where it sits on screen, as in game: the anchor point and the offset from it.
		FVector2D Anchor = FVector2D(0.5f, 0.5f);
		FVector2D Offset = FVector2D::ZeroVector;
		bool bShade = true;
	};

	UTexture2D* LoadBackground()
	{
		FString Path;
		if (!FParse::Value(FCommandLine::Get(), TEXT("UIGalleryBackground="), Path)) return nullptr;
		return FImageUtils::ImportFileAsTexture2D(Path);
	}

	bool Render(FAutomationTestBase& Test, const FShot& Shot, UTexture2D* Background)
	{
		const FVector2D Screen(1920.0f, 1080.0f);
		FSlateBrush BackgroundBrush;
		if (Background)
		{
			BackgroundBrush.SetResourceObject(Background);
			BackgroundBrush.ImageSize = Screen;
		}
		const EHorizontalAlignment HAlign = Shot.Anchor.X < 0.25f ? HAlign_Left : Shot.Anchor.X > 0.75f ? HAlign_Right : HAlign_Center;
		const EVerticalAlignment VAlign = Shot.Anchor.Y < 0.25f ? VAlign_Top : Shot.Anchor.Y > 0.75f ? VAlign_Bottom : VAlign_Center;
		const FMargin Padding(FMath::Max(Shot.Offset.X, 0.0f), FMath::Max(Shot.Offset.Y, 0.0f), FMath::Max(-Shot.Offset.X, 0.0f), FMath::Max(-Shot.Offset.Y, 0.0f));

		TSharedRef<SOverlay> Root = SNew(SOverlay);
		Root->AddSlot()[Background ? StaticCastSharedRef<SWidget>(SNew(SImage).Image(&BackgroundBrush))
			: StaticCastSharedRef<SWidget>(SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(FColor(96, 128, 72))))];
		if (Shot.bShade)
		{
			Root->AddSlot()[SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FarmUI::Colors::Backdrop)];
		}
		Root->AddSlot().HAlign(HAlign).VAlign(VAlign).Padding(Padding)
		[
			SNew(SBox).WidthOverride(Shot.Size.X).HeightOverride(Shot.Size.Y)[Shot.Panel->TakeWidget()]
		];

		// Slate blends in linear space, so draw into a float target and convert to sRGB on the
		// way out. That gives the colours the game viewport shows; an 8-bit target is too light
		// with gamma correction and too dark without it.
		UTextureRenderTarget2D* Target = NewObject<UTextureRenderTarget2D>();
		Target->RenderTargetFormat = RTF_RGBA16f;
		Target->ClearColor = FLinearColor::Black;
		Target->InitAutoFormat(static_cast<uint32>(Screen.X), static_cast<uint32>(Screen.Y));
		Target->UpdateResourceImmediate(true);
		FWidgetRenderer Renderer(false);
		// Two passes: the first lays out text and images, the second draws them settled.
		Renderer.DrawWidget(Target, Root, Screen, 0.0f);
		Renderer.DrawWidget(Target, Root, Screen, 0.0f);
		FlushRenderingCommands();

		TArray<FLinearColor> Linear;
		FTextureRenderTargetResource* Resource = Target->GameThread_GetRenderTargetResource();
		if (!Resource || !Resource->ReadLinearColorPixels(Linear)) return Test.TestTrue(*FString::Printf(TEXT("%s read back"), *Shot.Name), false);
		TArray<FColor> Pixels;
		Pixels.Reserve(Linear.Num());
		for (const FLinearColor& Pixel : Linear) Pixels.Add(FLinearColor(Pixel.R, Pixel.G, Pixel.B, 1.0f).ToFColor(true));

		const FString Path = FPaths::ProjectSavedDir() / TEXT("Automation/UIGallery") / (Shot.Name + TEXT(".png"));
		IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path), true);
		const FImageView Image(Pixels.GetData(), static_cast<int32>(Screen.X), static_cast<int32>(Screen.Y));
		return Test.TestTrue(*FString::Printf(TEXT("%s rendered"), *Shot.Name), FImageUtils::SaveImageByExtension(*Path, Image));
	}

	template <typename T>
	T* Make()
	{
		T* Widget = NewObject<T>(GetTransientPackage());
		Widget->Initialize();
		return Widget;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FUIGalleryTest, "AnimalFarm.UI.Gallery",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FUIGalleryTest::RunTest(const FString& Parameters)
{
	using namespace UIGallery;
	UItemCatalog* Catalog = LoadObject<UItemCatalog>(nullptr, TEXT("/Game/_Main/Data/Items/DA_ItemCatalog.DA_ItemCatalog"));
	if (!TestNotNull(TEXT("Catalog loads"), Catalog)) return false;
	auto Item = [Catalog](const TCHAR* ID) { return Catalog->FindItem(FName(ID)); };

	// A player a few days in: tools, seeds, a harvest and some money.
	UInventoryComponent* Bags = NewObject<UInventoryComponent>();
	Bags->SetCapacity(UInventoryComponent::HotbarSize * 3);
	Bags->AddItems(Item(TEXT("Hoe")), 1);
	Bags->AddItems(Item(TEXT("WateringCan")), 1);
	Bags->AddItems(Item(TEXT("WheatSeed")), 24);
	Bags->AddItems(Item(TEXT("Wheat")), 9);
	Bags->AddItems(Item(TEXT("Wool")), 3);
	Bags->AddItems(Item(TEXT("Wood")), 12);
	Bags->AddItems(Item(TEXT("Stone")), 7);
	Bags->AddItems(Item(TEXT("SheepCrate")), 1);
	Bags->AddItems(Item(TEXT("Carrot")), 14);
	Bags->AddItems(Item(TEXT("Flour")), 4);
	// Some of it put away in the bag, as a player would arrange it.
	Bags->MoveSlot(4, 9, 3);
	Bags->MoveSlot(6, 12, 7);
	Bags->MoveSlot(5, 10, 12);
	Bags->SelectSlot(0);
	UCurrencyComponent* Wallet = NewObject<UCurrencyComponent>();
	Wallet->AddMoney(245);
	UStorageComponent* Chest = NewObject<UStorageComponent>();
	Chest->AddItems(Item(TEXT("Wool")), 6);
	Chest->AddItems(Item(TEXT("Wheat")), 30);
	UShopComponent* Shop = NewObject<UShopComponent>();
	Shop->Catalog = Catalog;
	Shop->ShopTitle = NSLOCTEXT("UIGallery", "ShopTitle", "General Store");
	Shop->Greeting = NSLOCTEXT("UIGallery", "Greeting", "Is that wool I see waiting? Bring it here before it piles up.");

	TArray<FShot> Shots;
	{
		UInventoryWidget* Panel = Make<UInventoryWidget>();
		Panel->SetInventory(Bags);
		Shots.Add({TEXT("Inventory"), Panel, FVector2D(940.0f, 560.0f)});
	}
	{
		UStorageWidget* Panel = Make<UStorageWidget>();
		Panel->SetInventories(Bags, Chest);
		Shots.Add({TEXT("Storage"), Panel, FVector2D(1180.0f, 640.0f)});
	}
	{
		UShopWidget* Panel = Make<UShopWidget>();
		Panel->SetShop(Shop, Bags, Wallet);
		Shots.Add({TEXT("ShopBuy"), Panel, FVector2D(720.0f, 640.0f)});
	}
	{
		UShopWidget* Panel = Make<UShopWidget>();
		Panel->SetShop(Shop, Bags, Wallet);
		Panel->TakeWidget();
		Panel->ShowBuyTab(false);
		Shots.Add({TEXT("ShopSell"), Panel, FVector2D(720.0f, 640.0f)});
	}
	{
		UBuildModeComponent* Build = NewObject<UBuildModeComponent>();
		Build->Enter();
		UBuildModeWidget* Panel = Make<UBuildModeWidget>();
		Panel->SetBuildMode(Build);
		Shots.Add({TEXT("BuildChoose"), Panel, FVector2D(360.0f, 560.0f), FVector2D(1.0f, 0.5f), FVector2D(-24.0f, 0.0f), false});
		UBuildModeComponent* Placing = NewObject<UBuildModeComponent>();
		Placing->Enter();
		Placing->SelectOption(TEXT("Farmland"));
		UBuildModeWidget* PlacingPanel = Make<UBuildModeWidget>();
		PlacingPanel->SetBuildMode(Placing);
		Shots.Add({TEXT("BuildPlace"), PlacingPanel, FVector2D(360.0f, 560.0f), FVector2D(1.0f, 0.5f), FVector2D(-24.0f, 0.0f), false});
	}
	{
		// Three orders: one the player can't fill yet, one they can part-fill and one they can fill.
		UFarmOrdersComponent* Orders = NewObject<UFarmOrdersComponent>();
		Orders->ItemCatalog = Catalog;
		auto Order = [](const TCHAR* ID, int32 Quantity, int32 Delivered, int32 Reward, int32 DueDay, const TCHAR* Customer)
		{
			FFarmOrder Result;
			Result.ItemID = ID;
			Result.Quantity = Quantity;
			Result.Delivered = Delivered;
			Result.Reward = Reward;
			Result.DueDay = DueDay;
			Result.Customer = Customer;
			return Result;
		};
		Orders->RestoreState({
			Order(TEXT("Flour"), 8, 0, 385, 2, TEXT("Rosa the baker")),
			Order(TEXT("Wheat"), 12, 0, 230, 1, TEXT("Old Tom")),
			Order(TEXT("Wool"), 3, 0, 70, 3, TEXT("The tailor")) }, 4, 1, 7, 1);
		UOrderBoardWidget* Panel = Make<UOrderBoardWidget>();
		Panel->SetOrders(Orders, Bags, Wallet);
		Shots.Add({TEXT("OrderBoard"), Panel, FVector2D(720.0f, 600.0f)});
	}
	{
		// A farm some weeks in: twelve milestones reached, making it a Farmer.
		UFarmMilestonesComponent* Milestones = NewObject<UFarmMilestonesComponent>();
		Milestones->RestoreState({
			{ EFarmStat::CropsHarvested, 180 }, { EFarmStat::AnimalProducts, 31 }, { EFarmStat::GoodsMade, 22 },
			{ EFarmStat::OrdersFilled, 14 }, { EFarmStat::MoneyEarned, 9400 }, { EFarmStat::TilesCleared, 64 },
			{ EFarmStat::BuildingsPlaced, 4 }, { EFarmStat::DaysFarmed, 18 } }, {});
		UFarmJournalWidget* Panel = Make<UFarmJournalWidget>();
		Panel->SetMilestones(Milestones);
		Shots.Add({TEXT("FarmJournal"), Panel, FVector2D(760.0f, 640.0f)});
	}
	Shots.Add({TEXT("MainMenu"), Make<UMainMenuWidget>(), UFarmMenuSubsystem::MenuSize(EFarmMenu::MainMenu)});
	Shots.Add({TEXT("PauseMenu"), Make<UPauseMenuWidget>(), UFarmMenuSubsystem::MenuSize(EFarmMenu::PauseMenu)});
	{
		USettingsWidget* Panel = Make<USettingsWidget>();
		Panel->bLiveSettings = false;
		Panel->SetSettings(NewObject<UFarmGameUserSettings>());
		Shots.Add({TEXT("Settings"), Panel, UFarmMenuSubsystem::MenuSize(EFarmMenu::Settings)});
	}
	{
		USaveSlotWidget* Panel = Make<USaveSlotWidget>();
		Panel->Configure(true);
		Shots.Add({TEXT("SaveSlots"), Panel, UFarmMenuSubsystem::MenuSize(EFarmMenu::SaveSlots)});
	}
	{
		UFarmConfirmWidget* Panel = Make<UFarmConfirmWidget>();
		Panel->Configure(NSLOCTEXT("UIGallery", "QuitTitle", "Quit to title?"),
			NSLOCTEXT("UIGallery", "QuitQuestion", "Anything since your last save will be lost."), NSLOCTEXT("UIGallery", "Quit", "Quit"), true);
		Shots.Add({TEXT("Confirm"), Panel, UFarmMenuSubsystem::MenuSize(EFarmMenu::Confirm)});
	}
	{
		UGuidePromptWidget* Panel = Make<UGuidePromptWidget>();
		Panel->ShowStep(EGuideStep::BuySeeds);
		Shots.Add({TEXT("GuidePrompt"), Panel, FVector2D(640.0f, 190.0f), FVector2D(0.5f, 0.0f), FVector2D(0.0f, 24.0f), false});
	}

	// Every panel builds.
	for (const FShot& Shot : Shots)
	{
		TestTrue(*FString::Printf(TEXT("%s builds"), *Shot.Name), Shot.Panel && Shot.Panel->TakeWidget() != SNullWidget::NullWidget);
	}

	if (FParse::Param(FCommandLine::Get(), TEXT("UIGallery")))
	{
		// Icons must be fully loaded before the offscreen draw, or their wells render empty.
		for (UItemDataAsset* Entry : Catalog->Items)
		{
			if (UTexture2D* Icon = Entry ? Entry->GetItemData().Icon.LoadSynchronous() : nullptr)
			{
				Icon->SetForceMipLevelsToBeResident(30.0f);
				Icon->WaitForStreaming();
			}
		}
#if WITH_EDITOR
		// Imported textures compile in the background in the editor; until they finish, Slate
		// draws nothing for them.
		FTextureCompilingManager::Get().FinishAllCompilation();
#endif
		FlushRenderingCommands();
		UTexture2D* Background = LoadBackground();
		for (const FShot& Shot : Shots) Render(*this, Shot, Background);
	}
	for (const FShot& Shot : Shots) Shot.Panel->ReleaseSlateResources(true);
	return true;
}

#endif
