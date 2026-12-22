#include "Characters/BasicCombatEnemyCharacter.h"
#include "Characters/BasicCombatPlayerCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

ABasicCombatEnemyCharacter::ABasicCombatEnemyCharacter()
{
	TeamId = 1;
	CharacterDisplayName = TEXT("Training Raider");
	DefaultMaxHealth = 80.f;
	DefaultAttackPower = 15.f;
	BaseBodyColor = FLinearColor(0.85f, 0.2f, 0.22f, 1.f);
	BaseWeaponColor = FLinearColor(0.3f, 0.3f, 0.35f, 1.f);

	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	GetCharacterMovement()->MaxWalkSpeed = 300.f;
}

void ABasicCombatEnemyCharacter::SetEnemyIndex(int32 InIndex)
{
	CharacterDisplayName = FString::Printf(TEXT("Raider #%d"), InIndex);
}

void ABasicCombatEnemyCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(
			AIUpdateTimerHandle,
			this,
			&ABasicCombatEnemyCharacter::UpdateEnemyAI,
			0.12f,
			true,
			0.4f);
	}
}

void ABasicCombatEnemyCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(AIUpdateTimerHandle);
	}
	Super::EndPlay(EndPlayReason);
}

void ABasicCombatEnemyCharacter::HandleOutOfHealth(AActor* KillerActor)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(AIUpdateTimerHandle);
	}
	Super::HandleOutOfHealth(KillerActor);
}

void ABasicCombatEnemyCharacter::UpdateEnemyAI()
{
	if (IsDead())
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	ABasicCombatPlayerCharacter* PlayerChar = Cast<ABasicCombatPlayerCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0));
	if (!PlayerChar || PlayerChar->IsDead())
	{
		return;
	}

	const FVector ToPlayer = PlayerChar->GetActorLocation() - GetActorLocation();
	const FVector FlatToPlayer(ToPlayer.X, ToPlayer.Y, 0.f);
	const float Distance = FlatToPlayer.Size();

	if (Distance > AggroRange)
	{
		return;
	}

	const FVector Direction = FlatToPlayer.GetSafeNormal();
	if (!Direction.IsNearlyZero())
	{
		SetActorRotation(Direction.Rotation());
	}

	if (Distance > PreferredAttackDistance)
	{
		AddMovementInput(Direction, 1.f);
	}
	else
	{
		const float Now = World->GetTimeSeconds();
		if (Now - LastAttackTime >= AttackInterval)
		{
			if (TryActivateMeleeAttack())
			{
				LastAttackTime = Now;
			}
		}
	}
}
