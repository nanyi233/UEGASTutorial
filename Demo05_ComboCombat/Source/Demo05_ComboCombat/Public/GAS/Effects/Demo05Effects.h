#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "Demo05Effects.generated.h"

UCLASS()
class DEMO05_COMBOCOMBAT_API UGE_ComboDamage : public UGameplayEffect
{
	GENERATED_BODY()
public:
	UGE_ComboDamage();
};

UCLASS()
class DEMO05_COMBOCOMBAT_API UGE_ComboWindowState : public UGameplayEffect
{
	GENERATED_BODY()
public:
	UGE_ComboWindowState();
};

UCLASS()
class DEMO05_COMBOCOMBAT_API UGE_InvulnerableState : public UGameplayEffect
{
	GENERATED_BODY()
public:
	UGE_InvulnerableState();
};

UCLASS()
class DEMO05_COMBOCOMBAT_API UGE_Demo05DeadState : public UGameplayEffect
{
	GENERATED_BODY()
public:
	UGE_Demo05DeadState();
};
