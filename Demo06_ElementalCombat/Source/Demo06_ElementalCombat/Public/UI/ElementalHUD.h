#pragma once
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "ElementalHUD.generated.h"

UCLASS()
class DEMO06_ELEMENTALCOMBAT_API AElementalHUD : public AHUD
{
	GENERATED_BODY()
public:
	virtual void DrawHUD() override;
};
