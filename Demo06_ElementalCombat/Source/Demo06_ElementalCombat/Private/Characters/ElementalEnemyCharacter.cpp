#include "Characters/ElementalEnemyCharacter.h"
#include "AbilitySystemComponent.h"
#include "Characters/ElementalPlayerCharacter.h"
#include "Core/Demo06GameplayTags.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GAS/Abilities/Demo06Abilities.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

AElementalEnemyCharacter::AElementalEnemyCharacter()
{
	TeamId = 1;
	CharacterDisplayName = TEXT("Elemental Golem");
	BaseBodyColor = FLinearColor(0.82f, 0.3f, 0.25f, 1.f);
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	GetCharacterMovement()->MaxWalkSpeed = 280.f;
}

void AElementalEnemyCharacter::SetEnemyIndex(int32 Idx) { CharacterDisplayName = FString::Printf(TEXT("Golem #%d"), Idx); }

void AElementalEnemyCharacter::GrantAbilities()
{
	if (HasAuthority() && AbilitySystemComponent)
	{
		AbilitySystemComponent->GiveAbility(FGameplayAbilitySpec(UGA_FireballBurst::StaticClass(), 1, INDEX_NONE, this));
	}
}

void AElementalEnemyCharacter::BeginPlay()
{
	Super::BeginPlay();
	if (UWorld* W = GetWorld()) { W->GetTimerManager().SetTimer(AITimerHandle, this, &AElementalEnemyCharacter::UpdateAI, 0.16f, true, 0.7f); }
}

void AElementalEnemyCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* W = GetWorld()) { W->GetTimerManager().ClearTimer(AITimerHandle); }
	Super::EndPlay(EndPlayReason);
}

void AElementalEnemyCharacter::HandleOutOfHealth(AActor* KillerActor)
{
	if (UWorld* W = GetWorld()) { W->GetTimerManager().ClearTimer(AITimerHandle); }
	Super::HandleOutOfHealth(KillerActor);
}

void AElementalEnemyCharacter::UpdateAI()
{
	if (IsDead() || !GetWorld()) { return; }
	AElementalPlayerCharacter* Player = Cast<AElementalPlayerCharacter>(UGameplayStatics::GetPlayerCharacter(GetWorld(), 0));
	if (!Player || Player->IsDead()) { return; }

	FVector Flat = Player->GetActorLocation() - GetActorLocation();
	Flat.Z = 0.f;
	const float Dist = Flat.Size();
	if (Dist > 1600.f) { return; }
	const FVector Dir = Flat.GetSafeNormal();
	if (!Dir.IsNearlyZero()) { SetActorRotation(Dir.Rotation()); }

	if (Dist > 260.f) { AddMovementInput(Dir, 1.f); }
	else if (GetWorld()->GetTimeSeconds() - LastCastTime >= 2.6f)
	{
		if (TryActivateSkillByTag(Demo06Tags::Ability_Element_Fireball)) { LastCastTime = GetWorld()->GetTimeSeconds(); }
	}
}
