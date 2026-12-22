#include "Characters/CostCooldownEnemyCharacter.h"
#include "Characters/CostCooldownPlayerCharacter.h"
#include "Core/Demo02GameplayTags.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GAS/Abilities/Demo02Abilities.h"
#include "GAS/CostCooldownASC.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

ACostCooldownEnemyCharacter::ACostCooldownEnemyCharacter()
{
	TeamId = 1;
	CharacterDisplayName = TEXT("Arena Guard");
	DefaultMaxHealth = 95.f;
	DefaultAttackPower = 14.f;
	BaseBodyColor = FLinearColor(0.86f, 0.22f, 0.24f, 1.f);
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	GetCharacterMovement()->MaxWalkSpeed = 310.f;
}

void ACostCooldownEnemyCharacter::SetEnemyIndex(int32 InIndex)
{
	CharacterDisplayName = FString::Printf(TEXT("Guard #%d"), InIndex);
}

void ACostCooldownEnemyCharacter::GrantCharacterAbilities()
{
	if (HasAuthority() && AbilitySystemComponent)
	{
		AbilitySystemComponent->GiveAbilityWithInputTag(UGA_LightSlash::StaticClass(), Demo02Tags::InputTag_Skill_LightSlash);
	}
}

void ACostCooldownEnemyCharacter::BeginPlay()
{
	Super::BeginPlay();
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(AITimerHandle, this, &ACostCooldownEnemyCharacter::UpdateAI, 0.14f, true, 0.5f);
	}
}

void ACostCooldownEnemyCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld()) { World->GetTimerManager().ClearTimer(AITimerHandle); }
	Super::EndPlay(EndPlayReason);
}

void ACostCooldownEnemyCharacter::HandleOutOfHealth(AActor* KillerActor)
{
	if (UWorld* World = GetWorld()) { World->GetTimerManager().ClearTimer(AITimerHandle); }
	Super::HandleOutOfHealth(KillerActor);
}

void ACostCooldownEnemyCharacter::UpdateAI()
{
	if (IsDead() || !GetWorld()) { return; }
	ACostCooldownPlayerCharacter* Player = Cast<ACostCooldownPlayerCharacter>(UGameplayStatics::GetPlayerCharacter(GetWorld(), 0));
	if (!Player || Player->IsDead()) { return; }

	FVector Flat = Player->GetActorLocation() - GetActorLocation();
	Flat.Z = 0.f;
	const float Dist = Flat.Size();
	if (Dist > 1600.f) { return; }

	const FVector Dir = Flat.GetSafeNormal();
	if (!Dir.IsNearlyZero()) { SetActorRotation(Dir.Rotation()); }

	if (Dist > 175.f)
	{
		AddMovementInput(Dir, 1.f);
	}
	else if (GetWorld()->GetTimeSeconds() - LastAttackTime >= 1.7f)
	{
		if (AbilitySystemComponent && AbilitySystemComponent->AbilityInputTagPressed(Demo02Tags::InputTag_Skill_LightSlash))
		{
			LastAttackTime = GetWorld()->GetTimeSeconds();
		}
	}
}
