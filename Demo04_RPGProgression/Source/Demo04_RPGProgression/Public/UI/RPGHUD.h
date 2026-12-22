#pragma once
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "RPGHUD.generated.h"

UCLASS()
class DEMO04_RPGPROGRESSION_API ARPGHUD : public AHUD
{
	GENERATED_BODY()
public:
	virtual void DrawHUD() override;
};
