#include "Characters/CorruptedSentinelCharacter.h"
#include "Characters/AdvancedPlayerCharacter.h"
#include "Components/StaticMeshComponent.h"
#include "Core/AdvancedGameInstance.h"
#include "Core/Demo08GameplayTags.h"
#include "Demo08_AdvancedGameplay.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GAS/Abilities/Demo08Abilities.h"
#include "GAS/Attributes/AdvancedAttributeSet.h"
#include "GAS/CombatGASComponent.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

ACorruptedSentinelCharacter::ACorruptedSentinelCharacter()
{
	TeamId = 1;
	CharacterDisplayName = TEXT("Corrupted Sentinel");
	BaseBodyColor = FLinearColor(0.32f, 0.14f, 0.42f, 1.f);
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	GetCharacterMovement()->MaxWalkSpeed = 310.f;
}

void ACorruptedSentinelCharacter::BeginPlay()
{
	if (UStaticMesh* SentinelMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/MedievalVillage/Meshes/SM_CorruptedSentinel.SM_CorruptedSentinel")))
	{
		BodyMesh->SetStaticMesh(SentinelMesh);
		BodyMesh->SetRelativeLocation(FVector(0.f, 0.f, -92.f));
		BodyMesh->SetRelativeScale3D(FVector(1.05f));
		HeadMesh->SetVisibility(false);
	}

	Super::BeginPlay();
	HomeLocation = GetActorLocation();

	if (UWorld* W = GetWorld())
	{
		W->GetTimerManager().SetTimer(SentinelAITimer, this, &ACorruptedSentinelCharacter::UpdatePatrolAI, 0.18f, true, 0.6f);
	}
}

void ACorruptedSentinelCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* W = GetWorld()) { W->GetTimerManager().ClearTimer(SentinelAITimer); }
	Super::EndPlay(EndPlayReason);
}

void ACorruptedSentinelCharacter::SetupCharacterGAS()
{
	if (AttributeSet)
	{
		AttributeSet->SetMaxHealth(180.f);
		AttributeSet->SetHealth(180.f);
		AttributeSet->SetAttackPower(16.f);
		AttributeSet->SetArmor(14.f);
		AttributeSet->SetMaxStaggerGauge(60.f);
		AttributeSet->SetStaggerGauge(0.f);
	}
	if (HasAuthority() && AbilitySystemComponent)
	{
		AbilitySystemComponent->GiveAbility(FGameplayAbilitySpec(UGA_BossStrike::StaticClass(), 1, INDEX_NONE, this));
	}
}

void ACorruptedSentinelCharacter::HandleOutOfHealth(AActor* KillerActor)
{
	if (UWorld* W = GetWorld()) { W->GetTimerManager().ClearTimer(SentinelAITimer); }
	if (UAdvancedGameInstance* GI = Cast<UAdvancedGameInstance>(GetGameInstance()))
	{
		GI->RecordSentinelDefeated();
		PushCombatLog(FString::Printf(TEXT("[BOUNTY] Corrupted Sentinel slain! +35 Gold (Castle Road %d/3)"), GI->GetSentinelsDefeated()));
	}
	Super::HandleOutOfHealth(KillerActor);
}

void ACorruptedSentinelCharacter::UpdatePatrolAI()
{
	if (IsDead() || !GetWorld()) { return; }
	AAdvancedPlayerCharacter* Player = Cast<AAdvancedPlayerCharacter>(UGameplayStatics::GetPlayerCharacter(GetWorld(), 0));
	if (!Player || Player->IsDead()) { return; }

	const float DistToPlayer = FVector::Dist2D(GetActorLocation(), Player->GetActorLocation());
	const float DistFromHome = FVector::Dist2D(GetActorLocation(), HomeLocation);
	if (DistToPlayer > 1150.f || DistFromHome > 1650.f) { return; }

	FVector Dir = Player->GetActorLocation() - GetActorLocation();
	Dir.Z = 0.f;
	Dir = Dir.GetSafeNormal();
	if (!Dir.IsNearlyZero()) { SetActorRotation(Dir.Rotation()); }

	if (DistToPlayer > 210.f)
	{
		AddMovementInput(Dir, 1.f);
	}
	else if (GetWorld()->GetTimeSeconds() - LastAttackTime >= 2.2f)
	{
		if (AbilitySystemComponent && AbilitySystemComponent->TryActivateAbilitiesByTag(FGameplayTagContainer(Demo08Tags::Ability_Boss_Strike)))
		{
			LastAttackTime = GetWorld()->GetTimeSeconds();
		}
	}
}
