#include "Characters/CostCooldownCharacterBase.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/CostCooldownGameMode.h"
#include "Core/Demo02GameplayTags.h"
#include "Demo02_AbilityCostCooldown.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GAS/Attributes/CostCooldownAttributeSet.h"
#include "GAS/CostCooldownASC.h"
#include "GAS/Effects/Demo02Effects.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

ACostCooldownCharacterBase::ACostCooldownCharacterBase()
{
	PrimaryActorTick.bCanEverTick = false;

	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.f);
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->MaxWalkSpeed = 520.f;

	AbilitySystemComponent = CreateDefaultSubobject<UCostCooldownASC>(TEXT("AbilitySystemComponent"));
	AbilitySystemComponent->SetIsReplicated(true);
	AbilitySystemComponent->SetReplicationMode(EGameplayEffectReplicationMode::Minimal);

	AttributeSet = CreateDefaultSubobject<UCostCooldownAttributeSet>(TEXT("AttributeSet"));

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

	WeaponMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WeaponMesh"));
	WeaponMesh->SetupAttachment(RootComponent);
	WeaponMesh->SetRelativeLocation(FVector(45.f, 32.f, 5.f));
	WeaponMesh->SetRelativeScale3D(FVector(0.85f, 0.14f, 0.14f));
	WeaponMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cyl(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (Cyl.Succeeded()) { BodyMesh->SetStaticMesh(Cyl.Object); }
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sph(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (Sph.Succeeded()) { HeadMesh->SetStaticMesh(Sph.Object); }
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cub(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (Cub.Succeeded()) { WeaponMesh->SetStaticMesh(Cub.Object); }
}

UAbilitySystemComponent* ACostCooldownCharacterBase::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

void ACostCooldownCharacterBase::BeginPlay()
{
	Super::BeginPlay();

	if (UMaterialInterface* BaseMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")))
	{
		BodyDynamicMat = UMaterialInstanceDynamic::Create(BaseMat, this);
		BodyDynamicMat->SetVectorParameterValue(TEXT("Color"), BaseBodyColor);
		BodyMesh->SetMaterial(0, BodyDynamicMat);
		HeadMesh->SetMaterial(0, BodyDynamicMat);

		WeaponDynamicMat = UMaterialInstanceDynamic::Create(BaseMat, this);
		WeaponDynamicMat->SetVectorParameterValue(TEXT("Color"), BaseWeaponColor);
		WeaponMesh->SetMaterial(0, WeaponDynamicMat);
	}

	InitializeGAS();
}

void ACostCooldownCharacterBase::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
	InitializeGAS();
}

void ACostCooldownCharacterBase::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(HitFlashTimerHandle);
	}
	Super::EndPlay(EndPlayReason);
}

void ACostCooldownCharacterBase::InitializeGAS()
{
	if (bGASInitialized || !AbilitySystemComponent)
	{
		return;
	}
	bGASInitialized = true;

	AbilitySystemComponent->InitAbilityActorInfo(this, this);

	// Initialize Attributes via GE
	FGameplayEffectContextHandle Ctx = AbilitySystemComponent->MakeEffectContext();
	Ctx.AddSourceObject(this);
	FGameplayEffectSpecHandle InitSpec = AbilitySystemComponent->MakeOutgoingSpec(UGE_Demo02InitAttributes::StaticClass(), 1.f, Ctx);
	if (InitSpec.IsValid())
	{
		InitSpec.Data->SetSetByCallerMagnitude(Demo02Tags::Data_Init_MaxHealth, DefaultMaxHealth);
		InitSpec.Data->SetSetByCallerMagnitude(Demo02Tags::Data_Init_MaxMana, DefaultMaxMana);
		InitSpec.Data->SetSetByCallerMagnitude(Demo02Tags::Data_Init_MaxStamina, DefaultMaxStamina);
		InitSpec.Data->SetSetByCallerMagnitude(Demo02Tags::Data_Init_AttackPower, DefaultAttackPower);
		AbilitySystemComponent->ApplyGameplayEffectSpecToSelf(*InitSpec.Data.Get());
	}

	// Apply Passive Regen GE
	FGameplayEffectSpecHandle RegenSpec = AbilitySystemComponent->MakeOutgoingSpec(UGE_Demo02PassiveRegen::StaticClass(), 1.f, Ctx);
	if (RegenSpec.IsValid())
	{
		AbilitySystemComponent->ApplyGameplayEffectSpecToSelf(*RegenSpec.Data.Get());
	}

	GrantCharacterAbilities();

	AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(
		UCostCooldownAttributeSet::GetHealthAttribute()).AddUObject(this, &ACostCooldownCharacterBase::HandleHealthChanged);
	AbilitySystemComponent->OnAbilityActivationRejected.AddUObject(this, &ACostCooldownCharacterBase::HandleAbilityRejected);

	if (AttributeSet)
	{
		AttributeSet->OnDamageTaken.AddUObject(this, &ACostCooldownCharacterBase::HandleDamageTaken);
		AttributeSet->OnOutOfHealth.AddUObject(this, &ACostCooldownCharacterBase::HandleOutOfHealth);
	}
}

void ACostCooldownCharacterBase::GrantCharacterAbilities()
{
}

bool ACostCooldownCharacterBase::IsDead() const
{
	return bDeathHandled || (AbilitySystemComponent && AbilitySystemComponent->HasMatchingGameplayTag(Demo02Tags::State_Dead));
}

void ACostCooldownCharacterBase::PlayActionTint(const FLinearColor& Tint)
{
	if (WeaponDynamicMat) { WeaponDynamicMat->SetVectorParameterValue(TEXT("Color"), Tint); }
}

void ACostCooldownCharacterBase::ResetActionTint()
{
	if (WeaponDynamicMat) { WeaponDynamicMat->SetVectorParameterValue(TEXT("Color"), BaseWeaponColor); }
}

void ACostCooldownCharacterBase::PushCombatLog(const FString& Message)
{
	if (UWorld* World = GetWorld())
	{
		if (ACostCooldownGameMode* GM = World->GetAuthGameMode<ACostCooldownGameMode>())
		{
			GM->AddCombatLogEntry(Message);
		}
	}
}

void ACostCooldownCharacterBase::HandleHealthChanged(const FOnAttributeChangeData& Data)
{
	if (Data.NewValue < Data.OldValue)
	{
		TriggerHitFlash();
	}
}

void ACostCooldownCharacterBase::HandleDamageTaken(AActor* InstigatorActor, float DamageAmount, float RemainingHP)
{
	const ACostCooldownCharacterBase* Attacker = Cast<ACostCooldownCharacterBase>(InstigatorActor);
	PushCombatLog(FString::Printf(TEXT("[DMG] %s -> %s: -%.0f HP (%.0f left)"),
		Attacker ? *Attacker->GetDisplayName() : TEXT("Unknown"), *CharacterDisplayName, DamageAmount, RemainingHP));
}

void ACostCooldownCharacterBase::HandleAbilityRejected(FGameplayTag InputTag, FString Reason)
{
	PushCombatLog(FString::Printf(TEXT("[REJECTED] %s: %s"), *InputTag.ToString(), *Reason));
	UE_LOG(LogDemo02GAS, Log, TEXT("[Rejected] %s -> %s (%s)"), *CharacterDisplayName, *InputTag.ToString(), *Reason);
}

void ACostCooldownCharacterBase::HandleOutOfHealth(AActor* KillerActor)
{
	if (bDeathHandled) { return; }
	bDeathHandled = true;

	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->CancelAllAbilities();
		FGameplayEffectContextHandle Ctx = AbilitySystemComponent->MakeEffectContext();
		Ctx.AddSourceObject(this);
		FGameplayEffectSpecHandle DeadSpec = AbilitySystemComponent->MakeOutgoingSpec(UGE_Demo02DeadState::StaticClass(), 1.f, Ctx);
		if (DeadSpec.IsValid())
		{
			AbilitySystemComponent->ApplyGameplayEffectSpecToSelf(*DeadSpec.Data.Get());
		}
	}

	GetCharacterMovement()->DisableMovement();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BodyMesh->SetRelativeRotation(FRotator(0.f, 0.f, 82.f));
	BodyMesh->SetRelativeLocation(FVector(0.f, 0.f, -65.f));
	if (BodyDynamicMat) { BodyDynamicMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.22f, 0.22f, 0.25f, 1.f)); }

	if (UWorld* World = GetWorld())
	{
		if (ACostCooldownGameMode* GM = World->GetAuthGameMode<ACostCooldownGameMode>())
		{
			GM->NotifyCharacterDied(this);
		}
	}
}

void ACostCooldownCharacterBase::TriggerHitFlash()
{
	if (bDeathHandled || !BodyDynamicMat) { return; }
	BodyDynamicMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(1.f, 0.95f, 0.85f, 1.f));
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(HitFlashTimerHandle, this, &ACostCooldownCharacterBase::ClearHitFlash, 0.12f, false);
	}
}

void ACostCooldownCharacterBase::ClearHitFlash()
{
	if (!bDeathHandled && BodyDynamicMat)
	{
		BodyDynamicMat->SetVectorParameterValue(TEXT("Color"), BaseBodyColor);
	}
}
