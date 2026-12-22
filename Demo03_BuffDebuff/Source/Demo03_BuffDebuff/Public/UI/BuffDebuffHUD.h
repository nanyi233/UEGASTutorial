#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "BuffDebuffHUD.generated.h"

UCLASS()
class DEMO03_BUFFDEBUFF_API ABuffDebuffHUD : public AHUD
{
	GENERATED_BODY()
public:
	virtual void DrawHUD() override;
};
