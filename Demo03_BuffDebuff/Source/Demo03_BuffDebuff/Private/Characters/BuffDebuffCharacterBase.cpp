#include "Characters/BuffDebuffCharacterBase.h"
#include "AbilitySystemComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/BuffDebuffGameMode.h"
#include "Core/Demo03GameplayTags.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GAS/Attributes/BuffDebuffAttributeSet.h"
#include "GAS/Effects/Demo03Effects.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

ABuffDebuffCharacterBase::ABuffDebuffCharacterBase()
{
	PrimaryActorTick.bCanEverTick = false;
	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.f);
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->MaxWalkSpeed = 500.f;

	AbilitySystemComponent = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
	AbilitySystemComponent->SetIsReplicated(true);
	AbilitySystemComponent->SetReplicationMode(EGameplayEffectReplicationMode::Minimal);
	AttributeSet = CreateDefaultSubobject<UBuffDebuffAttributeSet>(TEXT("AttributeSet"));

	BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyMesh"));
	BodyMesh->SetupAttachment(RootComponent);
	BodyMesh->SetRelativeLocation(FVector(0.f, 0.f, -15.f));
	BodyMesh->SetRelativeScale3D(FVector(0.65f, 0.65f, 1.15f));
	BodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	HeadMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HeadMesh"));
	HeadMesh->SetupAttachment(BodyMesh);
	HeadMesh->SetRelativeLocation(FVector(0.f, 0.f, 65.f));
	HeadMesh->SetRelativeScale3D(FVector(0.65f, 0.65f, 0.42f));
	HeadMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cyl(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (Cyl.Succeeded()) { BodyMesh->SetStaticMesh(Cyl.Object); }
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sph(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (Sph.Succeeded()) { HeadMesh->SetStaticMesh(Sph.Object); }
}

UAbilitySystemComponent* ABuffDebuffCharacterBase::GetAbilitySystemComponent() const { return AbilitySystemComponent; }

void ABuffDebuffCharacterBase::BeginPlay()
{
	Super::BeginPlay();
	if (UMaterialInterface* BaseMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")))
	{
		BodyDynamicMat = UMaterialInstanceDynamic::Create(BaseMat, this);
		BodyDynamicMat->SetVectorParameterValue(TEXT("Color"), BaseBodyColor);
		BodyMesh->SetMaterial(0, BodyDynamicMat);
		HeadMesh->SetMaterial(0, BodyDynamicMat);
	}
	InitializeGAS();
}

void ABuffDebuffCharacterBase::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
	InitializeGAS();
}

void ABuffDebuffCharacterBase::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* W = GetWorld()) { W->GetTimerManager().ClearTimer(CueFlashTimerHandle); }
	Super::EndPlay(EndPlayReason);
}

void ABuffDebuffCharacterBase::InitializeGAS()
{
	if (bGASInitialized || !AbilitySystemComponent) { return; }
	bGASInitialized = true;

	AbilitySystemComponent->InitAbilityActorInfo(this, this);
	GrantAbilities();

	if (bApplyInfiniteVigor)
	{
		FGameplayEffectContextHandle Ctx = AbilitySystemComponent->MakeEffectContext();
		Ctx.AddSourceObject(this);
		AbilitySystemComponent->ApplyGameplayEffectSpecToSelf(*AbilitySystemComponent->MakeOutgoingSpec(UGE_InfiniteAura_Vigor::StaticClass(), 1.f, Ctx).Data.Get());
		AttributeSet->SetHealth(AttributeSet->GetMaxHealth());
	}

	AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(
		UBuffDebuffAttributeSet::GetMoveSpeedAttribute()).AddUObject(this, &ABuffDebuffCharacterBase::HandleMoveSpeedChanged);
	GetCharacterMovement()->MaxWalkSpeed = AttributeSet->GetMoveSpeed();

	AttributeSet->OnDamageResolved.AddUObject(this, &ABuffDebuffCharacterBase::HandleDamageResolved);
	AttributeSet->OnOutOfHealth.AddUObject(this, &ABuffDebuffCharacterBase::HandleOutOfHealth);
}

void ABuffDebuffCharacterBase::GrantAbilities() {}

bool ABuffDebuffCharacterBase::IsDead() const
{
	return bDeathHandled || (AbilitySystemComponent && AbilitySystemComponent->HasMatchingGameplayTag(Demo03Tags::State_Dead));
}

int32 ABuffDebuffCharacterBase::GetPoisonStackCount() const
{
	return AbilitySystemComponent ? AbilitySystemComponent->GetGameplayEffectCount(UGE_Debuff_Poison::StaticClass(), nullptr) : 0;
}

bool ABuffDebuffCharacterBase::TryActivateSkillByTag(const FGameplayTag& AbilityTag)
{
	return AbilitySystemComponent && AbilitySystemComponent->TryActivateAbilitiesByTag(FGameplayTagContainer(AbilityTag));
}

void ABuffDebuffCharacterBase::OnGameplayCueVisualFeedback(const FGameplayTag& CueTag)
{
	GameplayCueTriggerCount++;
	if (bDeathHandled || !BodyDynamicMat) { return; }

	FLinearColor FlashColor(1.f, 1.f, 1.f, 1.f);
	if (CueTag == Demo03Tags::GameplayCue_Status_Poison) { FlashColor = FLinearColor(0.2f, 0.95f, 0.25f, 1.f); }
	else if (CueTag == Demo03Tags::GameplayCue_Status_Slow) { FlashColor = FLinearColor(0.25f, 0.85f, 1.f, 1.f); }
	else if (CueTag == Demo03Tags::GameplayCue_Status_Shield) { FlashColor = FLinearColor(0.95f, 0.82f, 0.2f, 1.f); }
	else if (CueTag == Demo03Tags::GameplayCue_Status_Cleanse) { FlashColor = FLinearColor(0.95f, 0.95f, 1.f, 1.f); }

	BodyDynamicMat->SetVectorParameterValue(TEXT("Color"), FlashColor);
	if (UWorld* W = GetWorld())
	{
		W->GetTimerManager().SetTimer(CueFlashTimerHandle, this, &ABuffDebuffCharacterBase::RestoreBodyColor, 0.28f, false);
	}
}

void ABuffDebuffCharacterBase::RestoreBodyColor()
{
	if (!bDeathHandled && BodyDynamicMat) { BodyDynamicMat->SetVectorParameterValue(TEXT("Color"), BaseBodyColor); }
}

void ABuffDebuffCharacterBase::PushCombatLog(const FString& Msg)
{
	if (ABuffDebuffGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<ABuffDebuffGameMode>() : nullptr)
	{
		GM->AddCombatLogEntry(Msg);
	}
}

void ABuffDebuffCharacterBase::HandleMoveSpeedChanged(const FOnAttributeChangeData& Data)
{
	GetCharacterMovement()->MaxWalkSpeed = Data.NewValue;
}

void ABuffDebuffCharacterBase::HandleDamageResolved(AActor* InstigatorActor, float ShieldAbsorbed, float HealthDmg, float RemainingHP)
{
	PushCombatLog(FString::Printf(TEXT("[Resolve] %s: Shield -%.0f, HP -%.0f (HP=%.0f)"),
		*CharacterDisplayName, ShieldAbsorbed, HealthDmg, RemainingHP));
}

void ABuffDebuffCharacterBase::HandleOutOfHealth(AActor* KillerActor)
{
	if (bDeathHandled) { return; }
	bDeathHandled = true;
	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->CancelAllAbilities();
		FGameplayEffectContextHandle Ctx = AbilitySystemComponent->MakeEffectContext();
		AbilitySystemComponent->ApplyGameplayEffectSpecToSelf(*AbilitySystemComponent->MakeOutgoingSpec(UGE_Demo03DeadState::StaticClass(), 1.f, Ctx).Data.Get());
	}
	GetCharacterMovement()->DisableMovement();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BodyMesh->SetRelativeRotation(FRotator(0.f, 0.f, 82.f));
	if (BodyDynamicMat) { BodyDynamicMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.22f, 0.22f, 0.25f, 1.f)); }

	if (ABuffDebuffGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<ABuffDebuffGameMode>() : nullptr)
	{
		GM->NotifyCharacterDied(this);
	}
}
