#include "Characters/BuffDebuffEnemyCharacter.h"
#include "AbilitySystemComponent.h"
#include "Characters/BuffDebuffPlayerCharacter.h"
#include "Core/Demo03GameplayTags.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GAS/Abilities/Demo03Abilities.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

ABuffDebuffEnemyCharacter::ABuffDebuffEnemyCharacter()
{
	TeamId = 1;
	CharacterDisplayName = TEXT("Venom Warden");
	BaseBodyColor = FLinearColor(0.75f, 0.18f, 0.36f, 1.f);
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	GetCharacterMovement()->MaxWalkSpeed = 320.f;
}

void ABuffDebuffEnemyCharacter::SetEnemyIndex(int32 InIndex)
{
	CharacterDisplayName = FString::Printf(TEXT("Warden #%d"), InIndex);
}

void ABuffDebuffEnemyCharacter::GrantAbilities()
{
	if (!HasAuthority() || !AbilitySystemComponent) { return; }
	AbilitySystemComponent->GiveAbility(FGameplayAbilitySpec(UGA_PoisonStrike::StaticClass(), 1, INDEX_NONE, this));
	AbilitySystemComponent->GiveAbility(FGameplayAbilitySpec(UGA_ArcaneShield::StaticClass(), 1, INDEX_NONE, this));
}

void ABuffDebuffEnemyCharacter::BeginPlay()
{
	Super::BeginPlay();
	if (UWorld* W = GetWorld()) { W->GetTimerManager().SetTimer(AITimerHandle, this, &ABuffDebuffEnemyCharacter::UpdateAI, 0.16f, true, 0.6f); }
}

void ABuffDebuffEnemyCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* W = GetWorld()) { W->GetTimerManager().ClearTimer(AITimerHandle); }
	Super::EndPlay(EndPlayReason);
}

void ABuffDebuffEnemyCharacter::HandleOutOfHealth(AActor* KillerActor)
{
	if (UWorld* W = GetWorld()) { W->GetTimerManager().ClearTimer(AITimerHandle); }
	Super::HandleOutOfHealth(KillerActor);
}

void ABuffDebuffEnemyCharacter::UpdateAI()
{
	if (IsDead() || !GetWorld()) { return; }
	ABuffDebuffPlayerCharacter* Player = Cast<ABuffDebuffPlayerCharacter>(UGameplayStatics::GetPlayerCharacter(GetWorld(), 0));
	if (!Player || Player->IsDead()) { return; }

	FVector Flat = Player->GetActorLocation() - GetActorLocation();
	Flat.Z = 0.f;
	const float Dist = Flat.Size();
	if (Dist > 1600.f) { return; }

	const FVector Dir = Flat.GetSafeNormal();
	if (!Dir.IsNearlyZero()) { SetActorRotation(Dir.Rotation()); }

	if (Dist > 180.f)
	{
		AddMovementInput(Dir, 1.f);
	}
	else if (GetWorld()->GetTimeSeconds() - LastActionTime >= 2.2f)
	{
		LastActionTime = GetWorld()->GetTimeSeconds();
		ActionCycle++;
		if (ActionCycle % 3 == 0)
		{
			TryActivateSkillByTag(Demo03Tags::Ability_Skill_ArcaneShield);
		}
		else
		{
			TryActivateSkillByTag(Demo03Tags::Ability_Skill_PoisonStrike);
		}
	}
}
