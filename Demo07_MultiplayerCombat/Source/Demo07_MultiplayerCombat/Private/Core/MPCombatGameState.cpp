#include "Core/MPCombatGameState.h"
#include "Net/UnrealNetwork.h"

AMPCombatGameState::AMPCombatGameState()
{
	bReplicates = true;
}

void AMPCombatGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AMPCombatGameState, CombatMatchState);
	DOREPLIFETIME(AMPCombatGameState, TargetKills);
	DOREPLIFETIME(AMPCombatGameState, WinningPlayerName);
	DOREPLIFETIME(AMPCombatGameState, LastServerEvent);
}
