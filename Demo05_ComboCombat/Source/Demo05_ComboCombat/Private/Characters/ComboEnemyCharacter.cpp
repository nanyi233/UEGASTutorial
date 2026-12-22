#include "Characters/ComboEnemyCharacter.h"
#include "AbilitySystemComponent.h"
#include "Characters/ComboPlayerCharacter.h"
#include "Core/Demo05GameplayTags.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GAS/Abilities/Demo05Abilities.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

AComboEnemyCharacter::AComboEnemyCharacter()
{
	TeamId = 1;
	CharacterDisplayName = TEXT("Bruiser");
	BaseBodyColor = FLinearColor(0.88f, 0.28f, 0.18f, 1.f);
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	GetCharacterMovement()->MaxWalkSpeed = 300.f;
}

void AComboEnemyCharacter::SetEnemyIndex(int32 InIndex) { CharacterDisplayName = FString::Printf(TEXT("Bruiser #%d"), InIndex); }

void AComboEnemyCharacter::GrantAbilities()
{
	if (!HasAuthority() || !AbilitySystemComponent) { return; }
	AbilitySystemComponent->GiveAbility(FGameplayAbilitySpec(UGA_ComboMelee::StaticClass(), 1, INDEX_NONE, this));
	AbilitySystemComponent->GiveAbility(FGameplayAbilitySpec(UGA_HitReact::StaticClass(), 1, INDEX_NONE, this));
}

void AComboEnemyCharacter::BeginPlay()
{
	Super::BeginPlay();
	if (UWorld* W = GetWorld()) { W->GetTimerManager().SetTimer(AITimerHandle, this, &AComboEnemyCharacter::UpdateAI, 0.15f, true, 0.6f); }
}

void AComboEnemyCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* W = GetWorld()) { W->GetTimerManager().ClearTimer(AITimerHandle); }
	Super::EndPlay(EndPlayReason);
}

void AComboEnemyCharacter::HandleOutOfHealth(AActor* KillerActor)
{
	if (UWorld* W = GetWorld()) { W->GetTimerManager().ClearTimer(AITimerHandle); }
	Super::HandleOutOfHealth(KillerActor);
}

void AComboEnemyCharacter::UpdateAI()
{
	if (IsDead() || !GetWorld() || (AbilitySystemComponent && AbilitySystemComponent->HasMatchingGameplayTag(Demo05Tags::State_HitStun))) { return; }
	AComboPlayerCharacter* Player = Cast<AComboPlayerCharacter>(UGameplayStatics::GetPlayerCharacter(GetWorld(), 0));
	if (!Player || Player->IsDead()) { return; }

	FVector Flat = Player->GetActorLocation() - GetActorLocation();
	Flat.Z = 0.f;
	const float Dist = Flat.Size();
	if (Dist > 1600.f) { return; }
	const FVector Dir = Flat.GetSafeNormal();
	if (!Dir.IsNearlyZero()) { SetActorRotation(Dir.Rotation()); }

	if (Dist > 180.f) { AddMovementInput(Dir, 1.f); }
	else if (GetWorld()->GetTimeSeconds() - LastAttackTime >= 2.0f)
	{
		if (TryActivateSkillByTag(Demo05Tags::Ability_Combat_Melee)) { LastAttackTime = GetWorld()->GetTimeSeconds(); }
	}
}
