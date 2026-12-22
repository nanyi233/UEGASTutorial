#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "GameplayTagContainer.h"
#include "CostCooldownHUD.generated.h"

UCLASS()
class DEMO02_ABILITYCOSTCOOLDOWN_API ACostCooldownHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

private:
	void DrawSkillSlot(float X, float Y, float W, float H, const FString& Key, const FString& Name, const FString& CostStr, const FGameplayTag& CooldownTag, bool bCanAfford);
};
