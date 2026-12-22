#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemGlobals.h"
#include "GameplayEffectTypes.h"
#include "AdvancedEffectContext.generated.h"

USTRUCT(BlueprintType)
struct DEMO08_ADVANCEDGAMEPLAY_API FAdvancedEffectContext : public FGameplayEffectContext
{
	GENERATED_BODY()

public:
	FGameplayTag GetElementTag() const { return ElementTag; }
	void SetElementTag(const FGameplayTag& InTag) { ElementTag = InTag; }

	FGameplayTag GetReactionTag() const { return ReactionTag; }
	void SetReactionTag(const FGameplayTag& InTag) { ReactionTag = InTag; }

	bool DidHitWeakness() const { return bHitWeakness; }
	void SetHitWeakness(bool bVal) { bHitWeakness = bVal; }

	virtual UScriptStruct* GetScriptStruct() const override { return FAdvancedEffectContext::StaticStruct(); }
	virtual FGameplayEffectContext* Duplicate() const override
	{
		FAdvancedEffectContext* Copy = new FAdvancedEffectContext();
		*Copy = *this;
		if (GetHitResult()) { Copy->AddHitResult(*GetHitResult(), true); }
		return Copy;
	}
	virtual bool NetSerialize(FArchive& Ar, UPackageMap* Map, bool& bOutSuccess) override;

protected:
	UPROPERTY() FGameplayTag ElementTag;
	UPROPERTY() FGameplayTag ReactionTag;
	UPROPERTY() bool bHitWeakness = false;
};

template<>
struct TStructOpsTypeTraits<FAdvancedEffectContext> : public TStructOpsTypeTraitsBase2<FAdvancedEffectContext>
{
	enum { WithNetSerializer = true, WithCopy = true };
};

UCLASS()
class DEMO08_ADVANCEDGAMEPLAY_API UAdvancedAbilitySystemGlobals : public UAbilitySystemGlobals
{
	GENERATED_BODY()
public:
	virtual FGameplayEffectContext* AllocGameplayEffectContext() const override { return new FAdvancedEffectContext(); }
};
