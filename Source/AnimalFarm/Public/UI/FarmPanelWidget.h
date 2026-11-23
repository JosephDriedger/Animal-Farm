#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "FarmPanelWidget.generated.h"

// Base for the native panels: fades and slides in when shown so menus don't pop.
UCLASS(Abstract)
class ANIMALFARM_API UFarmPanelWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	// Seconds for the open animation. 0 shows the panel immediately.
	float IntroSeconds = 0.16f;
	// How far the panel slides up while it fades in.
	float IntroSlide = 14.0f;

	bool IsIntroPlaying() const { return IntroElapsed < IntroSeconds; }

protected:
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& Geometry, float DeltaTime) override;

private:
	float IntroElapsed = 0.0f;

	void ApplyIntro(float Alpha);
};

// Dims the game behind a menu that pauses movement. Display only.
UCLASS()
class ANIMALFARM_API UFarmBackdropWidget : public UFarmPanelWidget
{
	GENERATED_BODY()

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
};
