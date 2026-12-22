#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "Demo02Effects.generated.h"

UCLASS()
class DEMO02_ABILITYCOSTCOOLDOWN_API UGE_Demo02InitAttributes : public UGameplayEffect
{
	GENERATED_BODY()
public:
	UGE_Demo02InitAttributes();
};

UCLASS()
class DEMO02_ABILITYCOSTCOOLDOWN_API UGE_Demo02Damage : public UGameplayEffect
{
	GENERATED_BODY()
public:
	UGE_Demo02Damage();
};

UCLASS()
class DEMO02_ABILITYCOSTCOOLDOWN_API UGE_Demo02Heal : public UGameplayEffect
{
	GENERATED_BODY()
public:
	UGE_Demo02Heal();
};

UCLASS()
class DEMO02_ABILITYCOSTCOOLDOWN_API UGE_Demo02ManaRestore : public UGameplayEffect
{
	GENERATED_BODY()
public:
	UGE_Demo02ManaRestore();
};

UCLASS()
class DEMO02_ABILITYCOSTCOOLDOWN_API UGE_Demo02DeadState : public UGameplayEffect
{
	GENERATED_BODY()
public:
	UGE_Demo02DeadState();
};

/** Infinite Periodic GE: restores +6 Stamina and +2 Mana every 0.5s */
UCLASS()
class DEMO02_ABILITYCOSTCOOLDOWN_API UGE_Demo02PassiveRegen : public UGameplayEffect
{
	GENERATED_BODY()
public:
	UGE_Demo02PassiveRegen();
};

/** Cost GE: -30 Mana */
UCLASS()
class DEMO02_ABILITYCOSTCOOLDOWN_API UGE_Cost_HeavyCleave : public UGameplayEffect
{
	GENERATED_BODY()
public:
	UGE_Cost_HeavyCleave();
};

/** Cost GE: -25 Stamina */
UCLASS()
class DEMO02_ABILITYCOSTCOOLDOWN_API UGE_Cost_Dash : public UGameplayEffect
{
	GENERATED_BODY()
public:
	UGE_Cost_Dash();
};

/** Cost GE: -25 Mana */
UCLASS()
class DEMO02_ABILITYCOSTCOOLDOWN_API UGE_Cost_Heal : public UGameplayEffect
{
	GENERATED_BODY()
public:
	UGE_Cost_Heal();
};

/** Cooldown GE: 0.35s Cooldown.Skill.LightSlash */
UCLASS()
class DEMO02_ABILITYCOSTCOOLDOWN_API UGE_Cooldown_LightSlash : public UGameplayEffect
{
	GENERATED_BODY()
public:
	UGE_Cooldown_LightSlash();
};

/** Cooldown GE: 4.0s Cooldown.Skill.HeavyCleave */
UCLASS()
class DEMO02_ABILITYCOSTCOOLDOWN_API UGE_Cooldown_HeavyCleave : public UGameplayEffect
{
	GENERATED_BODY()
public:
	UGE_Cooldown_HeavyCleave();
};

/** Cooldown GE: 2.5s Cooldown.Skill.Dash */
UCLASS()
class DEMO02_ABILITYCOSTCOOLDOWN_API UGE_Cooldown_Dash : public UGameplayEffect
{
	GENERATED_BODY()
public:
	UGE_Cooldown_Dash();
};

/** Cooldown GE: 6.0s Cooldown.Skill.Heal */
UCLASS()
class DEMO02_ABILITYCOSTCOOLDOWN_API UGE_Cooldown_Heal : public UGameplayEffect
{
	GENERATED_BODY()
public:
	UGE_Cooldown_Heal();
};
