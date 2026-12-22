#include "GAS/Effects/GE_DeadState.h"
#include "Core/BasicCombatGameplayTags.h"
#include "GameplayEffectComponents/TargetTagsGameplayEffectComponent.h"

UGE_DeadState::UGE_DeadState()
{
	DurationPolicy = EGameplayEffectDurationType::Infinite;

	UTargetTagsGameplayEffectComponent* TargetTagsComponent =
		CreateDefaultSubobject<UTargetTagsGameplayEffectComponent>(TEXT("TargetTagsComponent"));
	GEComponents.Add(TargetTagsComponent);

	FInheritedTagContainer TagChanges;
	TagChanges.Added.AddTag(Demo01Tags::State_Dead);
	TargetTagsComponent->SetAndApplyTargetTagChanges(TagChanges);
}
