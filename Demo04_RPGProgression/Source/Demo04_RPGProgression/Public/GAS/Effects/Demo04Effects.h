#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "Demo04Effects.generated.h"

/** Instant GE backed by UExecCalc_RPGDamage (AttackPower vs Armor + Crit + Level Scaling) */
UCLASS()
class DEMO04_RPGPROGRESSION_API UGE_RPGDamageExec : public UGameplayEffect
{
	GENERATED_BODY()
public:
	UGE_RPGDamageExec();
};

/** Instant GE adding SetByCaller(Data.XP) to IncomingXP Meta Attribute */
UCLASS()
class DEMO04_RPGPROGRESSION_API UGE_XPReward : public UGameplayEffect
{
	GENERATED_BODY()
public:
	UGE_XPReward();
};

/** Instant GE permanently increasing BaseValues on LevelUp (+1 Level, +4 STR, +3 AGI, +8 ATK, +6 Armor, +0.04 Crit) */
UCLASS()
class DEMO04_RPGPROGRESSION_API UGE_LevelUpGrowth : public UGameplayEffect
{
	GENERATED_BODY()
public:
	UGE_LevelUpGrowth();
};

/** Instant GE overriding MaxHealth via UMMC_LevelScaledMaxHealth */
UCLASS()
class DEMO04_RPGPROGRESSION_API UGE_RecalcMaxHealthMMC : public UGameplayEffect
{
	GENERATED_BODY()
public:
	UGE_RecalcMaxHealthMMC();
};

/** Duration GE (8s): modifies CurrentValue ONLY (+12 AttackPower, +0.35 CritChance), leaving BaseValue intact */
UCLASS()
class DEMO04_RPGPROGRESSION_API UGE_Buff_WarCry : public UGameplayEffect
{
	GENERATED_BODY()
public:
	UGE_Buff_WarCry();
};

/** Infinite GE granting State.Dead */
UCLASS()
class DEMO04_RPGPROGRESSION_API UGE_Demo04DeadState : public UGameplayEffect
{
	GENERATED_BODY()
public:
	UGE_Demo04DeadState();
};
