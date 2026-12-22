#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "Demo07Effects.generated.h"

UCLASS() class DEMO07_MULTIPLAYERCOMBAT_API UGE_MPDamage : public UGameplayEffect { GENERATED_BODY() public: UGE_MPDamage(); };
UCLASS() class DEMO07_MULTIPLAYERCOMBAT_API UGE_MPHeal : public UGameplayEffect { GENERATED_BODY() public: UGE_MPHeal(); };
UCLASS() class DEMO07_MULTIPLAYERCOMBAT_API UGE_MPCost_Bolt : public UGameplayEffect { GENERATED_BODY() public: UGE_MPCost_Bolt(); };
UCLASS() class DEMO07_MULTIPLAYERCOMBAT_API UGE_MPCost_Dash : public UGameplayEffect { GENERATED_BODY() public: UGE_MPCost_Dash(); };
UCLASS() class DEMO07_MULTIPLAYERCOMBAT_API UGE_MPCost_Heal : public UGameplayEffect { GENERATED_BODY() public: UGE_MPCost_Heal(); };
UCLASS() class DEMO07_MULTIPLAYERCOMBAT_API UGE_MPCooldown_Dash : public UGameplayEffect { GENERATED_BODY() public: UGE_MPCooldown_Dash(); };
UCLASS() class DEMO07_MULTIPLAYERCOMBAT_API UGE_MPCooldown_Heal : public UGameplayEffect { GENERATED_BODY() public: UGE_MPCooldown_Heal(); };
UCLASS() class DEMO07_MULTIPLAYERCOMBAT_API UGE_MPPassiveRegen : public UGameplayEffect { GENERATED_BODY() public: UGE_MPPassiveRegen(); };
UCLASS() class DEMO07_MULTIPLAYERCOMBAT_API UGE_MPDeadState : public UGameplayEffect { GENERATED_BODY() public: UGE_MPDeadState(); };
