#include "UI/FarmPanelWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "UI/FarmUIStyle.h"

void UFarmPanelWidget::NativeConstruct()
{
	Super::NativeConstruct();
	// Without a world nothing ticks (automation tests), so show the panel as-is.
	IntroElapsed = GetWorld() ? 0.0f : IntroSeconds;
	ApplyIntro(IntroSeconds > 0.0f ? IntroElapsed / IntroSeconds : 1.0f);
}

void UFarmPanelWidget::NativeTick(const FGeometry& Geometry, float DeltaTime)
{
	Super::NativeTick(Geometry, DeltaTime);
	if (!IsIntroPlaying()) return;
	IntroElapsed = FMath::Min(IntroElapsed + DeltaTime, IntroSeconds);
	ApplyIntro(IntroElapsed / IntroSeconds);
}

void UFarmPanelWidget::ApplyIntro(float Alpha)
{
	const float Eased = FMath::InterpEaseOut(0.0f, 1.0f, FMath::Clamp(Alpha, 0.0f, 1.0f), 3.0f);
	SetRenderOpacity(Eased);
	SetRenderTranslation(FVector2D(0.0f, (1.0f - Eased) * IntroSlide));
}

TSharedRef<SWidget> UFarmBackdropWidget::RebuildWidget()
{
	if (!WidgetTree) WidgetTree = NewObject<UWidgetTree>(this);
	IntroSlide = 0.0f;
	UBorder* Shade = WidgetTree->ConstructWidget<UBorder>();
	Shade->SetBrushColor(FarmUI::Colors::Backdrop);
	WidgetTree->RootWidget = Shade;
	SetVisibility(ESlateVisibility::HitTestInvisible);
	return Super::RebuildWidget();
}
