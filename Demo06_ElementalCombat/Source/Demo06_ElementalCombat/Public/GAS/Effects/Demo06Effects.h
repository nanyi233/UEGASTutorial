#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "Demo06Effects.generated.h"

UCLASS()
class DEMO06_ELEMENTALCOMBAT_API UGE_ElementalDamageExec : public UGameplayEffect
{
	GENERATED_BODY()
public:
	UGE_ElementalDamageExec();
};

UCLASS()
class DEMO06_ELEMENTALCOMBAT_API UGE_Status_Burning : public UGameplayEffect
{
	GENERATED_BODY()
public:
	UGE_Status_Burning();
};

UCLASS()
class DEMO06_ELEMENTALCOMBAT_API UGE_Status_Frozen : public UGameplayEffect
{
	GENERATED_BODY()
public:
	UGE_Status_Frozen();
};

UCLASS()
class DEMO06_ELEMENTALCOMBAT_API UGE_Status_Shocked : public UGameplayEffect
{
	GENERATED_BODY()
public:
	UGE_Status_Shocked();
};

UCLASS()
class DEMO06_ELEMENTALCOMBAT_API UGE_Debuff_ResShred : public UGameplayEffect
{
	GENERATED_BODY()
public:
	UGE_Debuff_ResShred();
};

UCLASS()
class DEMO06_ELEMENTALCOMBAT_API UGE_Demo06DeadState : public UGameplayEffect
{
	GENERATED_BODY()
public:
	UGE_Demo06DeadState();
};
