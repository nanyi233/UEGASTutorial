#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "BasicCombatHUD.generated.h"

/**
 * Demo01 Real-Time GAS Combat HUD:
 * - Player Health Bar, AttackPower, and Active GameplayTags
 * - Live GAS Event Feed (Ability -> GE -> IncomingDamage -> Health -> Death)
 * - World-projected overhead Health Bars for all Enemies
 * - Victory / Defeat Overlay with Restart instruction
 */
UCLASS()
class DEMO01_BASICCOMBAT_API ABasicCombatHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

private:
	void DrawPlayerPanel();
	void DrawMatchStatusAndControls();
	void DrawEnemyHealthBars();
	void DrawMatchEndBanner();
};
