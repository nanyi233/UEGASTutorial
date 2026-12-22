#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "AdvancedHUD.generated.h"

UCLASS()
class DEMO08_ADVANCEDGAMEPLAY_API AAdvancedHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

private:
	void DrawBar(float X, float Y, float W, float H, float Ratio, const FLinearColor& Fill, const FString& Label);
};
