#include "GAS/CostCooldownASC.h"
#include "Core/Demo02GameplayTags.h"
#include "Demo02_AbilityCostCooldown.h"

FGameplayAbilitySpecHandle UCostCooldownASC::GiveAbilityWithInputTag(
	TSubclassOf<UGameplayAbility> AbilityClass,
	const FGameplayTag& InputTag,
	int32 Level)
{
	if (!AbilityClass)
	{
		return FGameplayAbilitySpecHandle();
	}

	FGameplayAbilitySpec Spec(AbilityClass, Level, INDEX_NONE, GetAvatarActor());
	if (InputTag.IsValid())
	{
		Spec.GetDynamicSpecSourceTags().AddTag(InputTag);
	}
	return GiveAbility(Spec);
}

bool UCostCooldownASC::AbilityInputTagPressed(const FGameplayTag& InputTag)
{
	if (!InputTag.IsValid())
	{
		return false;
	}

	FScopedAbilityListLock ActiveScopeLock(*this);
	for (FGameplayAbilitySpec& Spec : GetActivatableAbilities())
	{
		if (Spec.Ability && Spec.GetDynamicSpecSourceTags().HasTagExact(InputTag))
		{
			AbilitySpecInputPressed(Spec);
			if (Spec.IsActive())
			{
				OnAbilityActivationRejected.Broadcast(InputTag, TEXT("Already Active"));
				return false;
			}

			// Diagnose why activation may fail before calling TryActivateAbility
			const FGameplayAbilityActorInfo* Info = AbilityActorInfo.Get();
			if (Info)
			{
				const UGameplayAbility* AbilityCDO = Spec.Ability;
				float CooldownRem = 0.f;
				float CooldownTotal = 0.f;
				if (!AbilityCDO->CheckCooldown(Spec.Handle, Info))
				{
					AbilityCDO->GetCooldownTimeRemainingAndDuration(Spec.Handle, Info, CooldownRem, CooldownTotal);
					OnAbilityActivationRejected.Broadcast(InputTag, FString::Printf(TEXT("On Cooldown (%.1fs left)"), CooldownRem));
					return false;
				}
				if (!AbilityCDO->CheckCost(Spec.Handle, Info))
				{
					OnAbilityActivationRejected.Broadcast(InputTag, TEXT("Insufficient Resource (Mana/Stamina)"));
					return false;
				}
			}

			const bool bSuccess = TryActivateAbility(Spec.Handle);
			if (!bSuccess)
			{
				const FString Reason = HasMatchingGameplayTag(Demo02Tags::State_Dead)
					? TEXT("Blocked by State.Dead")
					: TEXT("Blocked by Activation Tags");
				OnAbilityActivationRejected.Broadcast(InputTag, Reason);
			}
			return bSuccess;
		}
	}

	return false;
}

void UCostCooldownASC::CancelAbilitiesByAbilityTag(const FGameplayTag& AbilityTag)
{
	if (!AbilityTag.IsValid())
	{
		return;
	}
	FGameplayTagContainer CancelTags;
	CancelTags.AddTag(AbilityTag);
	CancelAbilities(&CancelTags);
}

bool UCostCooldownASC::GetCooldownRemainingByTag(
	const FGameplayTag& CooldownTag,
	float& OutTimeRemaining,
	float& OutTotalDuration) const
{
	OutTimeRemaining = 0.f;
	OutTotalDuration = 0.f;

	if (!CooldownTag.IsValid())
	{
		return false;
	}

	const FGameplayEffectQuery Query = FGameplayEffectQuery::MakeQuery_MatchAnyOwningTags(FGameplayTagContainer(CooldownTag));
	const TArray<TPair<float, float>> Pairs = GetActiveEffectsTimeRemainingAndDuration(Query);
	if (Pairs.Num() == 0)
	{
		return false;
	}

	float LongestRemaining = 0.f;
	float MatchingDuration = 0.f;
	for (const TPair<float, float>& Pair : Pairs)
	{
		if (Pair.Key > LongestRemaining)
		{
			LongestRemaining = Pair.Key;
			MatchingDuration = Pair.Value;
		}
	}

	OutTimeRemaining = LongestRemaining;
	OutTotalDuration = MatchingDuration;
	return OutTimeRemaining > 0.f;
}
