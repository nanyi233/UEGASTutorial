#include "Core/ComboCombatGameMode.h"
#include "Characters/ComboEnemyCharacter.h"
#include "Characters/ComboPlayerCharacter.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "UI/ComboHUD.h"

AComboCombatGameMode::AComboCombatGameMode()
{
	DefaultPawnClass = AComboPlayerCharacter::StaticClass();
	HUDClass = AComboHUD::StaticClass();
}

void AComboCombatGameMode::BeginPlay()
{
	Super::BeginPlay();
	MatchState = EDemo05MatchState::InProgress;
	EnsureEnemies();
	AddCombatLogEntry(FString::Printf(TEXT("[MATCH] Chain 3-hit combos, Heavy Branches & Dodge Cancels vs %d Bruisers!"), TotalEnemies));
}

void AComboCombatGameMode::EnsureEnemies()
{
	TrackedEnemies.Empty();
	UWorld* W = GetWorld();
	if (!W) { return; }

	int32 Idx = 1;
	for (TActorIterator<AComboEnemyCharacter> It(W); It; ++It)
	{
		if (IsValid(*It)) { (*It)->SetEnemyIndex(Idx++); TrackedEnemies.Add(*It); }
	}
	if (TrackedEnemies.Num() == 0)
	{
		const TArray<FVector> Spawns = { FVector(520.f, -320.f, 100.f), FVector(680.f, 0.f, 100.f), FVector(520.f, 320.f, 100.f) };
		for (int32 i = 0; i < Spawns.Num(); ++i)
		{
			FActorSpawnParameters P; P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
			if (AComboEnemyCharacter* E = W->SpawnActor<AComboEnemyCharacter>(AComboEnemyCharacter::StaticClass(), Spawns[i], FRotator(0.f, 180.f, 0.f), P))
			{
				E->SetEnemyIndex(i + 1);
				TrackedEnemies.Add(E);
			}
		}
	}
	TotalEnemies = TrackedEnemies.Num();
	AliveEnemies = TotalEnemies;
}

void AComboCombatGameMode::NotifyCharacterDied(AComboCharacterBase* DeadChar)
{
	if (!DeadChar || MatchState != EDemo05MatchState::InProgress) { return; }
	if (DeadChar->IsA<AComboPlayerCharacter>()) { MatchState = EDemo05MatchState::Defeat; return; }

	int32 Alive = 0;
	for (const auto& Ptr : TrackedEnemies) { if (Ptr.IsValid() && !Ptr->IsDead()) { Alive++; } }
	AliveEnemies = Alive;
	if (TotalEnemies > 0 && AliveEnemies <= 0)
	{
		MatchState = EDemo05MatchState::Victory;
		AddCombatLogEntry(TEXT("[MATCH] VICTORY! All Bruisers defeated!"));
	}
}

void AComboCombatGameMode::AddCombatLogEntry(const FString& Entry)
{
	CombatLog.Add(Entry);
	if (CombatLog.Num() > 7) { CombatLog.RemoveAt(0, CombatLog.Num() - 7); }
}

void AComboCombatGameMode::RestartCombat()
{
	if (UWorld* W = GetWorld()) { UGameplayStatics::OpenLevel(W, FName(*UGameplayStatics::GetCurrentLevelName(W, true))); }
}
