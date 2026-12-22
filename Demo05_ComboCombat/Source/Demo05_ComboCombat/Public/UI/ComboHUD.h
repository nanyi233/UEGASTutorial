#pragma once
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "ComboHUD.generated.h"

UCLASS()
class DEMO05_COMBOCOMBAT_API AComboHUD : public AHUD
{
	GENERATED_BODY()
public:
	virtual void DrawHUD() override;
};
