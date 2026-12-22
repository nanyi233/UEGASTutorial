#include "Core/MPCombatGameMode.h"
#include "Characters/MPCombatCharacter.h"
#include "Core/MPCombatGameState.h"
#include "Core/MPCombatPlayerState.h"
#include "Demo07_MultiplayerCombat.h"
#include "GameFramework/Controller.h"
#include "TimerManager.h"
#include "UI/MPCombatHUD.h"

AMPCombatGameMode::AMPCombatGameMode()
{
	DefaultPawnClass = AMPCombatCharacter::StaticClass();
	PlayerStateClass = AMPCombatPlayerState::StaticClass();
	GameStateClass = AMPCombatGameState::StaticClass();
	HUDClass = AMPCombatHUD::StaticClass();
}

void AMPCombatGameMode::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);
	const int32 PlayerCount = GameState ? GameState->PlayerArray.Num() : 1;
	UE_LOG(LogDemo07GAS, Log, TEXT("[Server PostLogin] Player connected: %s (Total Players=%d)"),
		*GetNameSafe(NewPlayer), PlayerCount);
	if (AMPCombatGameState* GS = GetGameState<AMPCombatGameState>())
	{
		GS->LastServerEvent = FString::Printf(TEXT("Player connected! Active players: %d"), PlayerCount);
	}
}

void AMPCombatGameMode::ServerHandlePlayerKilled(AMPCombatCharacter* Victim, AActor* Killer)
{
	if (!HasAuthority() || !Victim) { return; }

	AMPCombatPlayerState* VictimPS = Victim->GetPlayerState<AMPCombatPlayerState>();
	AMPCombatPlayerState* KillerPS = nullptr;
	if (const APawn* KillerPawn = Cast<APawn>(Killer))
	{
		KillerPS = KillerPawn->GetPlayerState<AMPCombatPlayerState>();
	}

	if (VictimPS) { VictimPS->ServerAddDeath(); }
	if (KillerPS && KillerPS != VictimPS) { KillerPS->ServerAddKill(); }

	AMPCombatGameState* GS = GetGameState<AMPCombatGameState>();
	if (GS)
	{
		const FString KName = KillerPS ? KillerPS->GetPlayerName() : GetNameSafe(Killer);
		const FString VName = VictimPS ? VictimPS->GetPlayerName() : GetNameSafe(Victim);
		GS->LastServerEvent = FString::Printf(TEXT("[SERVER] %s eliminated %s!"), *KName, *VName);

		if (KillerPS && KillerPS->GetKillCount() >= GS->TargetKills)
		{
			GS->CombatMatchState = EDemo07MatchState::MatchOver;
			GS->WinningPlayerName = KName;
			UE_LOG(LogDemo07GAS, Log, TEXT("[Server MatchOver] Winner: %s (%d kills)"), *KName, KillerPS->GetKillCount());
			return;
		}
	}

	// Schedule respawn after 2.5s (PlayerState + ASC + KillCount survive respawn!)
	AController* VictimCtrl = Victim->GetController();
	if (VictimCtrl && GetWorld())
	{
		FTimerHandle RespawnHandle;
		TWeakObjectPtr<AController> WeakCtrl(VictimCtrl);
		GetWorld()->GetTimerManager().SetTimer(RespawnHandle, [this, WeakCtrl]()
		{
			if (WeakCtrl.IsValid()) { ServerRespawnPlayer(WeakCtrl.Get()); }
		}, 2.5f, false);
	}
}

void AMPCombatGameMode::ServerRespawnPlayer(AController* ControllerToRespawn)
{
	if (!HasAuthority() || !ControllerToRespawn) { return; }
	if (APawn* OldPawn = ControllerToRespawn->GetPawn())
	{
		OldPawn->Destroy();
	}
	RestartPlayer(ControllerToRespawn);
}
