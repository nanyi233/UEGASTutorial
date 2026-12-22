#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemGlobals.h"
#include "GameplayEffectTypes.h"
#include "ElementalEffectContext.generated.h"

/**
 * Custom FGameplayEffectContext carrying Elemental Attack & Reaction metadata
 * across Ability -> GameplayEffectSpec -> ExecCalc -> AttributeSet -> UI!
 */
USTRUCT(BlueprintType)
struct DEMO06_ELEMENTALCOMBAT_API FElementalGameplayEffectContext : public FGameplayEffectContext
{
	GENERATED_BODY()

public:
	FGameplayTag GetElementTag() const { return ElementTag; }
	void SetElementTag(const FGameplayTag& InTag) { ElementTag = InTag; }

	FGameplayTag GetReactionTag() const { return ReactionTag; }
	void SetReactionTag(const FGameplayTag& InTag) { ReactionTag = InTag; }

	bool DidTriggerReaction() const { return bTriggeredReaction; }
	void SetTriggeredReaction(bool bInTriggered) { bTriggeredReaction = bInTriggered; }

	virtual UScriptStruct* GetScriptStruct() const override
	{
		return FElementalGameplayEffectContext::StaticStruct();
	}

	virtual FGameplayEffectContext* Duplicate() const override
	{
		FElementalGameplayEffectContext* NewContext = new FElementalGameplayEffectContext();
		*NewContext = *this;
		if (GetHitResult())
		{
			NewContext->AddHitResult(*GetHitResult(), true);
		}
		return NewContext;
	}

	virtual bool NetSerialize(FArchive& Ar, UPackageMap* Map, bool& bOutSuccess) override;

protected:
	UPROPERTY() FGameplayTag ElementTag;
	UPROPERTY() FGameplayTag ReactionTag;
	UPROPERTY() bool bTriggeredReaction = false;
};

template<>
struct TStructOpsTypeTraits<FElementalGameplayEffectContext> : public TStructOpsTypeTraitsBase2<FElementalGameplayEffectContext>
{
	enum
	{
		WithNetSerializer = true,
		WithCopy = true
	};
};

/**
 * Custom AbilitySystemGlobals registered in Config/DefaultEngine.ini so every
 * ASC->MakeEffectContext() allocates FElementalGameplayEffectContext automatically!
 */
UCLASS()
class DEMO06_ELEMENTALCOMBAT_API UElementalAbilitySystemGlobals : public UAbilitySystemGlobals
{
	GENERATED_BODY()

public:
	virtual FGameplayEffectContext* AllocGameplayEffectContext() const override
	{
		return new FElementalGameplayEffectContext();
	}
};
