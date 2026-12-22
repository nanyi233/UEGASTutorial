#include "GAS/CombatGASComponent.h"

bool UCombatGASComponent::AbilityInputTagPressed(const FGameplayTag& InputTag)
{
	if (!InputTag.IsValid()) { return false; }
	FScopedAbilityListLock Lock(*this);
	for (FGameplayAbilitySpec& Spec : GetActivatableAbilities())
	{
		if (Spec.Ability && Spec.GetDynamicSpecSourceTags().HasTagExact(InputTag))
		{
			AbilitySpecInputPressed(Spec);
			if (!Spec.IsActive())
			{
				return TryActivateAbility(Spec.Handle);
			}
			return false;
		}
	}
	return false;
}

bool UCombatGASComponent::GetCooldownRemainingByTag(const FGameplayTag& CooldownTag, float& OutRemaining, float& OutTotal) const
{
	OutRemaining = 0.f;
	OutTotal = 0.f;
	if (!CooldownTag.IsValid()) { return false; }

	const FGameplayEffectQuery Query = FGameplayEffectQuery::MakeQuery_MatchAnyOwningTags(FGameplayTagContainer(CooldownTag));
	const TArray<TPair<float, float>> Pairs = GetActiveEffectsTimeRemainingAndDuration(Query);
	for (const auto& P : Pairs)
	{
		if (P.Key > OutRemaining) { OutRemaining = P.Key; OutTotal = P.Value; }
	}
	return OutRemaining > 0.f;
}
