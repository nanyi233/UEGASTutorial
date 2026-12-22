#include "Core/AdvancedGameMode.h"
#include "Characters/AdvancedBossCharacter.h"
#include "Characters/AdvancedPlayerCharacter.h"
#include "Demo08_AdvancedGameplay.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "UI/AdvancedHUD.h"

AAdvancedGameMode::AAdvancedGameMode()
{
	DefaultPawnClass = AAdvancedPlayerCharacter::StaticClass();
	HUDClass = AAdvancedHUD::StaticClass();
}

void AAdvancedGameMode::BeginPlay()
{
	Super::BeginPlay();
	MatchState = EAdvMatchState::InProgress;
	MatchStartTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	MatchEndTime = 0.f;
	TotalDamageDealt = 0.f;
	ReactionsTriggered = 0;
	WeaknessHits = 0;
	BossStaggerBreaks = 0;
	CombatLog.Empty();

	EnsureBossSpawned();
	AddCombatLogEntry(TEXT("=== DEMO08 BOSS ARENA: ARCHON OF THE ELEMENTS ==="));
	AddCombatLogEntry(TEXT("Match elemental weakness & stagger-break the Boss across 3 Phases!"));
}

void AAdvancedGameMode::EnsureBossSpawned()
{
	if (!GetWorld()) { return; }

	for (TActorIterator<AAdvancedBossCharacter> It(GetWorld()); It; ++It)
	{
		if (IsValid(*It))
		{
			ActiveBoss = *It;
			return;
		}
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	ActiveBoss = GetWorld()->SpawnActor<AAdvancedBossCharacter>(
		AAdvancedBossCharacter::StaticClass(),
		FVector(680.f, 0.f, 110.f),
		FRotator(0.f, 180.f, 0.f),
		Params);
}

AAdvancedBossCharacter* AAdvancedGameMode::GetActiveBoss() const
{
	if (ActiveBoss.IsValid()) { return ActiveBoss.Get(); }
	if (!GetWorld()) { return nullptr; }
	for (TActorIterator<AAdvancedBossCharacter> It(GetWorld()); It; ++It)
	{
		if (IsValid(*It)) { return *It; }
	}
	return nullptr;
}

void AAdvancedGameMode::AddCombatLogEntry(const FString& Entry)
{
	CombatLog.Add(Entry);
	if (CombatLog.Num() > 14) { CombatLog.RemoveAt(0); }
}

void AAdvancedGameMode::RecordPlayerDamage(float Amount, bool bTriggeredReaction, bool bHitWeakness)
{
	TotalDamageDealt += FMath::Max(0.f, Amount);
	if (bTriggeredReaction) { ++ReactionsTriggered; }
	if (bHitWeakness) { ++WeaknessHits; }
}

void AAdvancedGameMode::RecordBossStaggerBreak()
{
	++BossStaggerBreaks;
	UE_LOG(LogDemo08GAS, Log, TEXT("[GameMode] Boss Stagger Break #%d!"), BossStaggerBreaks);
	AddCombatLogEntry(FString::Printf(TEXT("[STAGGER BREAK #%d] Boss stunned for 4.0s (1.5x vuln)!"), BossStaggerBreaks));
}

void AAdvancedGameMode::NotifyCharacterDied(AAdvancedCharacterBase* DeadChar)
{
	if (!DeadChar || MatchState != EAdvMatchState::InProgress) { return; }

	MatchEndTime = GetWorld() ? GetWorld()->GetTimeSeconds() : MatchStartTime;
	if (DeadChar->GetTeamId() == 1)
	{
		MatchState = EAdvMatchState::Victory;
		UE_LOG(LogDemo08GAS, Log, TEXT("[Match] VICTORY! Boss defeated in %.1fs | TotalDmg=%.0f Reactions=%d Weakness=%d Staggers=%d"),
			GetBattleDuration(), TotalDamageDealt, ReactionsTriggered, WeaknessHits, BossStaggerBreaks);
		AddCombatLogEntry(TEXT("=== VICTORY! ARCHON OF THE ELEMENTS DEFEATED! ==="));
	}
	else if (DeadChar->GetTeamId() == 0)
	{
		MatchState = EAdvMatchState::Defeat;
		UE_LOG(LogDemo08GAS, Log, TEXT("[Match] DEFEAT! Player fell after %.1fs"), GetBattleDuration());
		AddCombatLogEntry(TEXT("=== DEFEAT! Press [R] to Retry Boss Challenge ==="));
	}
}

float AAdvancedGameMode::GetBattleDuration() const
{
	const float EndT = (MatchState == EAdvMatchState::InProgress && GetWorld()) ? GetWorld()->GetTimeSeconds() : MatchEndTime;
	return FMath::Max(0.f, EndT - MatchStartTime);
}

void AAdvancedGameMode::RestartCombat()
{
	if (!GetWorld()) { return; }
	const FString LevelName = UGameplayStatics::GetCurrentLevelName(GetWorld(), true);
	if (!LevelName.IsEmpty())
	{
		UGameplayStatics::OpenLevel(GetWorld(), FName(*LevelName));
	}
}
