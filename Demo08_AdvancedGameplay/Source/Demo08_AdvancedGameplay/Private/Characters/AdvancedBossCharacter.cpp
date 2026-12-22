#include "Characters/AdvancedBossCharacter.h"
#include "Characters/AdvancedPlayerCharacter.h"
#include "Core/AdvancedGameMode.h"
#include "Core/Demo08GameplayTags.h"
#include "Demo08_AdvancedGameplay.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GAS/Abilities/Demo08Abilities.h"
#include "GAS/Attributes/AdvancedAttributeSet.h"
#include "GAS/CombatGASComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "TimerManager.h"

AAdvancedBossCharacter::AAdvancedBossCharacter()
{
	TeamId = 1;
	CharacterDisplayName = TEXT("Archon of the Elements");
	BaseBodyColor = FLinearColor(0.25f, 0.72f, 0.95f, 1.f);
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	GetCharacterMovement()->MaxWalkSpeed = 300.f;

	// Larger imposing Boss silhouette
	BodyMesh->SetRelativeScale3D(FVector(1.15f, 1.15f, 1.75f));
	HeadMesh->SetRelativeLocation(FVector(0.f, 0.f, 70.f));
}

void AAdvancedBossCharacter::SetupCharacterGAS()
{
	if (!BossConfigAsset)
	{
		BossConfigAsset = LoadObject<UBossPhaseDataAsset>(nullptr, TEXT("/Game/Data/DA_BossConfig.DA_BossConfig"));
		if (!BossConfigAsset || BossConfigAsset->Phases.Num() == 0)
		{
			BossConfigAsset = UBossPhaseDataAsset::CreateDefaultBossConfig(this);
		}
	}

	if (BossConfigAsset && AttributeSet)
	{
		CharacterDisplayName = BossConfigAsset->BossName;
		AttributeSet->SetMaxHealth(BossConfigAsset->BossMaxHealth);
		AttributeSet->SetHealth(BossConfigAsset->BossMaxHealth);
		AttributeSet->SetMaxStaggerGauge(BossConfigAsset->MaxStaggerGauge);
		AttributeSet->SetStaggerGauge(0.f);
		AttributeSet->OnStaggerBreak.AddUObject(this, &AAdvancedBossCharacter::HandleStaggerBreak);

		if (BossConfigAsset->Phases.Num() > 0)
		{
			EnterPhase(BossConfigAsset->Phases[0]);
		}
	}

	if (HasAuthority() && AbilitySystemComponent)
	{
		AbilitySystemComponent->GiveAbility(FGameplayAbilitySpec(UGA_BossStrike::StaticClass(), 1, INDEX_NONE, this));
		AbilitySystemComponent->GiveAbility(FGameplayAbilitySpec(UGA_BossStaggered::StaticClass(), 1, INDEX_NONE, this));
	}
}

void AAdvancedBossCharacter::BeginPlay()
{
	Super::BeginPlay();
	if (UStaticMesh* BossMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/MedievalVillage/Meshes/SM_CorruptedSentinel.SM_CorruptedSentinel")))
	{
		BodyMesh->SetStaticMesh(BossMesh);
		BodyMesh->SetRelativeLocation(FVector(0.f, 0.f, -96.f));
		BodyMesh->SetRelativeScale3D(FVector(1.55f));
		HeadMesh->SetVisibility(false);
	}
	if (UWorld* W = GetWorld()) { W->GetTimerManager().SetTimer(AITimerHandle, this, &AAdvancedBossCharacter::UpdateBossAI, 0.16f, true, 0.8f); }
}

void AAdvancedBossCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* W = GetWorld()) { W->GetTimerManager().ClearTimer(AITimerHandle); }
	Super::EndPlay(EndPlayReason);
}

void AAdvancedBossCharacter::EnterPhase(const FBossPhaseConfig& PhaseCfg)
{
	if (CurrentPhaseTag.IsValid() && AbilitySystemComponent)
	{
		AbilitySystemComponent->RemoveLooseGameplayTag(CurrentPhaseTag);
	}

	CurrentPhaseIndex = PhaseCfg.PhaseIndex;
	CurrentPhaseTitle = PhaseCfg.PhaseTitle;
	CurrentWeakElement = PhaseCfg.WeakElementTag;
	CurrentPhaseTag = PhaseCfg.PhaseTag;

	if (CurrentPhaseTag.IsValid() && AbilitySystemComponent)
	{
		AbilitySystemComponent->AddLooseGameplayTag(CurrentPhaseTag);
	}

	if (AttributeSet)
	{
		AttributeSet->SetAttackPower(PhaseCfg.AttackPowerValue);
		AttributeSet->SetArmor(PhaseCfg.ArmorValue);
		if (PhaseCfg.BonusShieldOnEnter > 0.f)
		{
			AttributeSet->SetShield(FMath::Min(PhaseCfg.BonusShieldOnEnter, AttributeSet->GetMaxShield()));
		}
	}

	// Shift Boss visual color per phase!
	if (CurrentPhaseIndex == 1) { BaseBodyColor = FLinearColor(0.25f, 0.72f, 0.95f, 1.f); }
	else if (CurrentPhaseIndex == 2) { BaseBodyColor = FLinearColor(0.65f, 0.25f, 0.95f, 1.f); }
	else { BaseBodyColor = FLinearColor(0.95f, 0.22f, 0.12f, 1.f); }
	if (BodyDynamicMat) { BodyDynamicMat->SetVectorParameterValue(TEXT("Color"), BaseBodyColor); }

	UE_LOG(LogDemo08GAS, Log, TEXT("[Boss Phase %d] %s | Shield=%.0f ATK=%.0f Armor=%.0f Weak=%s"),
		CurrentPhaseIndex, *CurrentPhaseTitle, PhaseCfg.BonusShieldOnEnter, PhaseCfg.AttackPowerValue, PhaseCfg.ArmorValue, *CurrentWeakElement.ToString());
	PushCombatLog(FString::Printf(TEXT("[BOSS PHASE %d] %s!"), CurrentPhaseIndex, *CurrentPhaseTitle));
}

void AAdvancedBossCharacter::EvaluatePhaseTransition()
{
	if (!BossConfigAsset || !AttributeSet || IsDead()) { return; }
	const float Pct = AttributeSet->GetHealth() / FMath::Max(AttributeSet->GetMaxHealth(), 1.f);

	for (int32 i = BossConfigAsset->Phases.Num() - 1; i >= 0; --i)
	{
		const FBossPhaseConfig& Cfg = BossConfigAsset->Phases[i];
		if (Pct <= Cfg.HealthThresholdPct && Cfg.PhaseIndex > CurrentPhaseIndex)
		{
			EnterPhase(Cfg);
			break;
		}
	}
}

void AAdvancedBossCharacter::HandleDamageResolved(AActor* InstigatorActor, float TotalDmg, FGameplayTag ReactionTag, bool bHitWeakness, float RemainingHP)
{
	Super::HandleDamageResolved(InstigatorActor, TotalDmg, ReactionTag, bHitWeakness, RemainingHP);
	EvaluatePhaseTransition();
}

void AAdvancedBossCharacter::HandleStaggerBreak()
{
	if (AAdvancedGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<AAdvancedGameMode>() : nullptr)
	{
		GM->RecordBossStaggerBreak();
	}
}

void AAdvancedBossCharacter::HandleOutOfHealth(AActor* KillerActor)
{
	if (UWorld* W = GetWorld()) { W->GetTimerManager().ClearTimer(AITimerHandle); }
	Super::HandleOutOfHealth(KillerActor);
}

void AAdvancedBossCharacter::UpdateBossAI()
{
	if (IsDead() || !GetWorld() || (AbilitySystemComponent && AbilitySystemComponent->HasMatchingGameplayTag(Demo08Tags::State_Boss_Staggered))) { return; }
	AAdvancedPlayerCharacter* Player = Cast<AAdvancedPlayerCharacter>(UGameplayStatics::GetPlayerCharacter(GetWorld(), 0));
	if (!Player || Player->IsDead()) { return; }

	FVector Flat = Player->GetActorLocation() - GetActorLocation();
	Flat.Z = 0.f;
	const float Dist = Flat.Size();
	const FVector Dir = Flat.GetSafeNormal();
	if (!Dir.IsNearlyZero()) { SetActorRotation(Dir.Rotation()); }

	if (Dist > 240.f) { AddMovementInput(Dir, 1.f); }
	else
	{
		const float Interval = (CurrentPhaseIndex >= 3) ? 1.5f : ((CurrentPhaseIndex == 2) ? 1.9f : 2.3f);
		if (GetWorld()->GetTimeSeconds() - LastStrikeTime >= Interval)
		{
			if (AbilitySystemComponent && AbilitySystemComponent->TryActivateAbilitiesByTag(FGameplayTagContainer(Demo08Tags::Ability_Boss_Strike)))
			{
				LastStrikeTime = GetWorld()->GetTimeSeconds();
			}
		}
	}
}
