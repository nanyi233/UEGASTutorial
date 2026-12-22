#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "Demo08Effects.generated.h"

UCLASS() class DEMO08_ADVANCEDGAMEPLAY_API UGE_AdvCombatExec : public UGameplayEffect { GENERATED_BODY() public: UGE_AdvCombatExec(); };
UCLASS() class DEMO08_ADVANCEDGAMEPLAY_API UGE_AdvPassiveRegen : public UGameplayEffect { GENERATED_BODY() public: UGE_AdvPassiveRegen(); };
UCLASS() class DEMO08_ADVANCEDGAMEPLAY_API UGE_AdvManaRestore : public UGameplayEffect { GENERATED_BODY() public: UGE_AdvManaRestore(); };
UCLASS() class DEMO08_ADVANCEDGAMEPLAY_API UGE_AdvCostMana20 : public UGameplayEffect { GENERATED_BODY() public: UGE_AdvCostMana20(); };
UCLASS() class DEMO08_ADVANCEDGAMEPLAY_API UGE_AdvCostStamina25 : public UGameplayEffect { GENERATED_BODY() public: UGE_AdvCostStamina25(); };
UCLASS() class DEMO08_ADVANCEDGAMEPLAY_API UGE_AdvCD_Fire : public UGameplayEffect { GENERATED_BODY() public: UGE_AdvCD_Fire(); };
UCLASS() class DEMO08_ADVANCEDGAMEPLAY_API UGE_AdvCD_Frost : public UGameplayEffect { GENERATED_BODY() public: UGE_AdvCD_Frost(); };
UCLASS() class DEMO08_ADVANCEDGAMEPLAY_API UGE_AdvCD_Storm : public UGameplayEffect { GENERATED_BODY() public: UGE_AdvCD_Storm(); };
UCLASS() class DEMO08_ADVANCEDGAMEPLAY_API UGE_AdvCD_Dodge : public UGameplayEffect { GENERATED_BODY() public: UGE_AdvCD_Dodge(); };
UCLASS() class DEMO08_ADVANCEDGAMEPLAY_API UGE_AdvDodgeShield : public UGameplayEffect { GENERATED_BODY() public: UGE_AdvDodgeShield(); };
UCLASS() class DEMO08_ADVANCEDGAMEPLAY_API UGE_AdvCleanse : public UGameplayEffect { GENERATED_BODY() public: UGE_AdvCleanse(); };
UCLASS() class DEMO08_ADVANCEDGAMEPLAY_API UGE_AdvBurning : public UGameplayEffect { GENERATED_BODY() public: UGE_AdvBurning(); };
UCLASS() class DEMO08_ADVANCEDGAMEPLAY_API UGE_AdvFrozen : public UGameplayEffect { GENERATED_BODY() public: UGE_AdvFrozen(); };
UCLASS() class DEMO08_ADVANCEDGAMEPLAY_API UGE_AdvShocked : public UGameplayEffect { GENERATED_BODY() public: UGE_AdvShocked(); };
UCLASS() class DEMO08_ADVANCEDGAMEPLAY_API UGE_AdvDeadState : public UGameplayEffect { GENERATED_BODY() public: UGE_AdvDeadState(); };
UCLASS() class DEMO08_ADVANCEDGAMEPLAY_API UGE_TavernFeastBuff : public UGameplayEffect { GENERATED_BODY() public: UGE_TavernFeastBuff(); };
UCLASS() class DEMO08_ADVANCEDGAMEPLAY_API UGE_BlacksmithUpgrade : public UGameplayEffect { GENERATED_BODY() public: UGE_BlacksmithUpgrade(); };
UCLASS() class DEMO08_ADVANCEDGAMEPLAY_API UGE_HealthPotion : public UGameplayEffect { GENERATED_BODY() public: UGE_HealthPotion(); };
UCLASS() class DEMO08_ADVANCEDGAMEPLAY_API UGE_ManaElixir : public UGameplayEffect { GENERATED_BODY() public: UGE_ManaElixir(); };
