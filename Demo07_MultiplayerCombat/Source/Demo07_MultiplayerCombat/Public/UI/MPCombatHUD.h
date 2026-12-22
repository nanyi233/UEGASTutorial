#pragma once
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "MPCombatHUD.generated.h"

UCLASS()
class DEMO07_MULTIPLAYERCOMBAT_API AMPCombatHUD : public AHUD
{
	GENERATED_BODY()
public:
	virtual void DrawHUD() override;
};
