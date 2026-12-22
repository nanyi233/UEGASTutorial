#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "Demo03Effects.generated.h"

/** Instant GE: SetByCaller(Data.Damage) -> IncomingDamage */
UCLASS()
class DEMO03_BUFFDEBUFF_API UGE_Demo03Damage : public UGameplayEffect
{
	GENERATED_BODY()
public:
	UGE_Demo03Damage();
};

/** Infinite GE: +20 MaxHealth, grants Status.Buff.Vigor (lasts until removed) */
UCLASS()
class DEMO03_BUFFDEBUFF_API UGE_InfiniteAura_Vigor : public UGameplayEffect
{
	GENERATED_BODY()
public:
	UGE_InfiniteAura_Vigor();
};

/**
 * Duration + Periodic + Stacking GE:
 * - Duration: 6.0s, Period: 1.0s (deals 6 IncomingDamage per stack per tick)
 * - Stacking: AggregateByTarget, Max 5 stacks, RefreshOnSuccessfulApplication, RemoveSingleStackAndRefreshDuration
 * - AssetTags: Effect.Debuff, Effect.Debuff.Poison
 * - TargetTags: Status.Debuff.Poison
 */
UCLASS()
class DEMO03_BUFFDEBUFF_API UGE_Debuff_Poison : public UGameplayEffect
{
	GENERATED_BODY()
public:
	UGE_Debuff_Poison();
};

/**
 * Duration GE: -180 MoveSpeed for 5.0s
 * - AssetTags: Effect.Debuff, Effect.Debuff.Slow
 * - TargetTags: Status.Debuff.Slow
 */
UCLASS()
class DEMO03_BUFFDEBUFF_API UGE_Debuff_Slow : public UGameplayEffect
{
	GENERATED_BODY()
public:
	UGE_Debuff_Slow();
};

/** Instant GE: Grants +60 Shield (up to MaxShield) */
UCLASS()
class DEMO03_BUFFDEBUFF_API UGE_Buff_ShieldGrant : public UGameplayEffect
{
	GENERATED_BODY()
public:
	UGE_Buff_ShieldGrant();
};

/** Duration GE: +15 AttackPower for 8.0s, grants Status.Buff.Fury */
UCLASS()
class DEMO03_BUFFDEBUFF_API UGE_Buff_BattleFury : public UGameplayEffect
{
	GENERATED_BODY()
public:
	UGE_Buff_BattleFury();
};

/** Instant GE using UE 5.8 URemoveOtherGameplayEffectComponent: purges all active Effect.Debuff GEs */
UCLASS()
class DEMO03_BUFFDEBUFF_API UGE_CleanseDebuffs : public UGameplayEffect
{
	GENERATED_BODY()
public:
	UGE_CleanseDebuffs();
};

/** Duration GE using UE 5.8 UImmunityGameplayEffectComponent: blocks all incoming Effect.Debuff GEs for 4.0s */
UCLASS()
class DEMO03_BUFFDEBUFF_API UGE_DebuffImmunity : public UGameplayEffect
{
	GENERATED_BODY()
public:
	UGE_DebuffImmunity();
};

/** Infinite GE: State.Dead */
UCLASS()
class DEMO03_BUFFDEBUFF_API UGE_Demo03DeadState : public UGameplayEffect
{
	GENERATED_BODY()
public:
	UGE_Demo03DeadState();
};
