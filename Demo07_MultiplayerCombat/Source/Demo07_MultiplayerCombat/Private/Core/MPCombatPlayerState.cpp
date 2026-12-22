#include "Core/MPCombatPlayerState.h"
#include "AbilitySystemComponent.h"
#include "GAS/Attributes/MPCombatAttributeSet.h"
#include "Net/UnrealNetwork.h"

AMPCombatPlayerState::AMPCombatPlayerState()
{
	SetNetUpdateFrequency(100.f);

	AbilitySystemComponent = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
	AbilitySystemComponent->SetIsReplicated(true);
	// Mixed mode: full GE replication to Owning Client, minimal Tags/Cues to Simulated Proxies!
	AbilitySystemComponent->SetReplicationMode(EGameplayEffectReplicationMode::Mixed);

	AttributeSet = CreateDefaultSubobject<UMPCombatAttributeSet>(TEXT("AttributeSet"));
}

UAbilitySystemComponent* AMPCombatPlayerState::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

void AMPCombatPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AMPCombatPlayerState, KillCount);
	DOREPLIFETIME(AMPCombatPlayerState, DeathCount);
}

void AMPCombatPlayerState::ServerAddKill()
{
	if (HasAuthority()) { KillCount++; }
}

void AMPCombatPlayerState::ServerAddDeath()
{
	if (HasAuthority()) { DeathCount++; }
}
