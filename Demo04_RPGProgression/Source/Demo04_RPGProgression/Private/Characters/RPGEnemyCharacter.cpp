#include "Characters/RPGEnemyCharacter.h"
#include "AbilitySystemComponent.h"
#include "Characters/RPGPlayerCharacter.h"
#include "Core/Demo04GameplayTags.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GAS/Abilities/Demo04Abilities.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

ARPGEnemyCharacter::ARPGEnemyCharacter()
{
	TeamId = 1;
	CharacterDisplayName = TEXT("Scout");
	BaseBodyColor = FLinearColor(0.86f, 0.25f, 0.22f, 1.f);
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	GetCharacterMovement()->MaxWalkSpeed = 300.f;
}

void ARPGEnemyCharacter::GrantAbilities()
{
	if (HasAuthority() && AbilitySystemComponent)
	{
		AbilitySystemComponent->GiveAbility(FGameplayAbilitySpec(UGA_RPGStrike::StaticClass(), 1, INDEX_NONE, this));
	}
}

void ARPGEnemyCharacter::BeginPlay()
{
	Super::BeginPlay();
	if (UWorld* W = GetWorld()) { W->GetTimerManager().SetTimer(AITimerHandle, this, &ARPGEnemyCharacter::UpdateAI, 0.16f, true, 0.6f); }
}

void ARPGEnemyCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* W = GetWorld()) { W->GetTimerManager().ClearTimer(AITimerHandle); }
	Super::EndPlay(EndPlayReason);
}

void ARPGEnemyCharacter::HandleOutOfHealth(AActor* KillerActor)
{
	if (UWorld* W = GetWorld()) { W->GetTimerManager().ClearTimer(AITimerHandle); }
	Super::HandleOutOfHealth(KillerActor);
}

void ARPGEnemyCharacter::UpdateAI()
{
	if (IsDead() || !GetWorld()) { return; }
	ARPGPlayerCharacter* Player = Cast<ARPGPlayerCharacter>(UGameplayStatics::GetPlayerCharacter(GetWorld(), 0));
	if (!Player || Player->IsDead()) { return; }

	FVector Flat = Player->GetActorLocation() - GetActorLocation();
	Flat.Z = 0.f;
	const float Dist = Flat.Size();
	if (Dist > 1600.f) { return; }
	const FVector Dir = Flat.GetSafeNormal();
	if (!Dir.IsNearlyZero()) { SetActorRotation(Dir.Rotation()); }

	if (Dist > 180.f) { AddMovementInput(Dir, 1.f); }
	else if (GetWorld()->GetTimeSeconds() - LastAttackTime >= 1.9f)
	{
		if (TryActivateSkillByTag(Demo04Tags::Ability_Skill_Strike)) { LastAttackTime = GetWorld()->GetTimeSeconds(); }
	}
}
