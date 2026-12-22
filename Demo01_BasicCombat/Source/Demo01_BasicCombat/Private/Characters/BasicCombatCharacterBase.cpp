#include "Characters/BasicCombatCharacterBase.h"
#include "AbilitySystemComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/BasicCombatGameMode.h"
#include "Core/BasicCombatGameplayTags.h"
#include "Demo01_BasicCombat.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GAS/Abilities/GA_BasicMeleeAttack.h"
#include "GAS/Attributes/BasicCombatAttributeSet.h"
#include "GAS/Effects/GE_DeadState.h"
#include "GAS/Effects/GE_InitAttributes.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

ABasicCombatCharacterBase::ABasicCombatCharacterBase()
{
	PrimaryActorTick.bCanEverTick = false;

	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.f);
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.f, 540.f, 0.f);
	GetCharacterMovement()->MaxWalkSpeed = 480.f;

	AbilitySystemComponent = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
	AbilitySystemComponent->SetIsReplicated(true);
	AbilitySystemComponent->SetReplicationMode(EGameplayEffectReplicationMode::Minimal);

	AttributeSet = CreateDefaultSubobject<UBasicCombatAttributeSet>(TEXT("AttributeSet"));

	InitAttributesEffectClass = UGE_InitAttributes::StaticClass();
	DeadStateEffectClass = UGE_DeadState::StaticClass();
	StartupAbilities.Add(UGA_BasicMeleeAttack::StaticClass());

	// Procedural BasicShape visual body (zero external asset dependency)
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
	WeaponMesh->SetRelativeRotation(FRotator(0.f, 0.f, 0.f));
	WeaponMesh->SetRelativeScale3D(FVector(0.85f, 0.12f, 0.14f));
	WeaponMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderAsset(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (CylinderAsset.Succeeded())
	{
		BodyMesh->SetStaticMesh(CylinderAsset.Object);
	}

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereAsset(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereAsset.Succeeded())
	{
		HeadMesh->SetStaticMesh(SphereAsset.Object);
	}

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeAsset(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeAsset.Succeeded())
	{
		WeaponMesh->SetStaticMesh(CubeAsset.Object);
	}
}

UAbilitySystemComponent* ABasicCombatCharacterBase::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

void ABasicCombatCharacterBase::BeginPlay()
{
	Super::BeginPlay();

	SetupVisualAppearance(BaseBodyColor, BaseWeaponColor);
	InitializeAbilitySystem();
}

void ABasicCombatCharacterBase::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
	InitializeAbilitySystem();
}

void ABasicCombatCharacterBase::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(HitFlashTimerHandle);
	}
	Super::EndPlay(EndPlayReason);
}

void ABasicCombatCharacterBase::SetupVisualAppearance(const FLinearColor& BodyColor, const FLinearColor& WeaponColor)
{
	UMaterialInterface* BaseMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (BaseMat)
	{
		BodyDynamicMat = UMaterialInstanceDynamic::Create(BaseMat, this);
		BodyDynamicMat->SetVectorParameterValue(TEXT("Color"), BodyColor);
		BodyMesh->SetMaterial(0, BodyDynamicMat);
		HeadMesh->SetMaterial(0, BodyDynamicMat);

		WeaponDynamicMat = UMaterialInstanceDynamic::Create(BaseMat, this);
		WeaponDynamicMat->SetVectorParameterValue(TEXT("Color"), WeaponColor);
		WeaponMesh->SetMaterial(0, WeaponDynamicMat);
	}
}

void ABasicCombatCharacterBase::InitializeAbilitySystem()
{
	if (bGASInitialized || !AbilitySystemComponent)
	{
		return;
	}

	bGASInitialized = true;
	AbilitySystemComponent->InitAbilityActorInfo(this, this);

	ApplyStartupAttributes();
	GrantStartupAbilities();

	AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(
		UBasicCombatAttributeSet::GetHealthAttribute()).AddUObject(this, &ABasicCombatCharacterBase::HandleHealthChanged);

	if (AttributeSet)
	{
		AttributeSet->OnDamageTaken.AddUObject(this, &ABasicCombatCharacterBase::HandleDamageTaken);
		AttributeSet->OnOutOfHealth.AddUObject(this, &ABasicCombatCharacterBase::HandleOutOfHealth);
	}

	UE_LOG(LogDemo01GAS, Log, TEXT("[ASC Init] %s initialized (HP=%.0f/%.0f, ATK=%.0f)"),
		*CharacterDisplayName,
		AttributeSet ? AttributeSet->GetHealth() : 0.f,
		AttributeSet ? AttributeSet->GetMaxHealth() : 0.f,
		AttributeSet ? AttributeSet->GetAttackPower() : 0.f);
}

void ABasicCombatCharacterBase::ApplyStartupAttributes()
{
	if (!AbilitySystemComponent || !InitAttributesEffectClass)
	{
		return;
	}

	FGameplayEffectContextHandle Context = AbilitySystemComponent->MakeEffectContext();
	Context.AddSourceObject(this);

	FGameplayEffectSpecHandle SpecHandle = AbilitySystemComponent->MakeOutgoingSpec(InitAttributesEffectClass, 1.f, Context);
	if (SpecHandle.IsValid())
	{
		SpecHandle.Data->SetSetByCallerMagnitude(Demo01Tags::Data_Init_MaxHealth, DefaultMaxHealth);
		SpecHandle.Data->SetSetByCallerMagnitude(Demo01Tags::Data_Init_AttackPower, DefaultAttackPower);
		AbilitySystemComponent->ApplyGameplayEffectSpecToSelf(*SpecHandle.Data.Get());
	}
}

void ABasicCombatCharacterBase::GrantStartupAbilities()
{
	if (!HasAuthority() || !AbilitySystemComponent)
	{
		return;
	}

	for (const TSubclassOf<UGameplayAbility>& AbilityClass : StartupAbilities)
	{
		if (AbilityClass)
		{
			AbilitySystemComponent->GiveAbility(FGameplayAbilitySpec(AbilityClass, 1, INDEX_NONE, this));
		}
	}
}

bool ABasicCombatCharacterBase::IsDead() const
{
	return bDeathHandled || (AbilitySystemComponent && AbilitySystemComponent->HasMatchingGameplayTag(Demo01Tags::State_Dead));
}

bool ABasicCombatCharacterBase::TryActivateMeleeAttack()
{
	if (!AbilitySystemComponent)
	{
		return false;
	}

	FGameplayTagContainer AttackTags;
	AttackTags.AddTag(Demo01Tags::Ability_Attack_Melee);
	return AbilitySystemComponent->TryActivateAbilitiesByTag(AttackTags);
}

void ABasicCombatCharacterBase::PlayMeleeSwingVisual()
{
	if (WeaponMesh)
	{
		WeaponMesh->SetRelativeLocation(FVector(78.f, 0.f, 10.f));
		WeaponMesh->SetRelativeRotation(FRotator(0.f, -55.f, 0.f));
	}
	if (WeaponDynamicMat)
	{
		WeaponDynamicMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(1.f, 0.72f, 0.1f, 1.f));
	}
}

void ABasicCombatCharacterBase::ResetMeleeSwingVisual()
{
	if (WeaponMesh)
	{
		WeaponMesh->SetRelativeLocation(FVector(45.f, 32.f, 5.f));
		WeaponMesh->SetRelativeRotation(FRotator::ZeroRotator);
	}
	if (WeaponDynamicMat)
	{
		WeaponDynamicMat->SetVectorParameterValue(TEXT("Color"), BaseWeaponColor);
	}
}

void ABasicCombatCharacterBase::PushCombatLog(const FString& Message)
{
	if (UWorld* World = GetWorld())
	{
		if (ABasicCombatGameMode* GM = World->GetAuthGameMode<ABasicCombatGameMode>())
		{
			GM->AddCombatLogEntry(Message);
		}
	}
}

void ABasicCombatCharacterBase::HandleHealthChanged(const FOnAttributeChangeData& Data)
{
	if (Data.NewValue < Data.OldValue)
	{
		TriggerHitFlash();
	}
}

void ABasicCombatCharacterBase::HandleDamageTaken(AActor* InstigatorActor, float DamageAmount, float RemainingHealth)
{
	const ABasicCombatCharacterBase* Attacker = Cast<ABasicCombatCharacterBase>(InstigatorActor);
	const FString AttackerName = Attacker ? Attacker->GetDisplayName() : GetNameSafe(InstigatorActor);

	PushCombatLog(FString::Printf(TEXT("[GE->AS] %s hit %s for %.0f dmg (HP: %.0f/%.0f)"),
		*AttackerName, *CharacterDisplayName, DamageAmount, RemainingHealth,
		AttributeSet ? AttributeSet->GetMaxHealth() : 0.f));
}

void ABasicCombatCharacterBase::HandleOutOfHealth(AActor* KillerActor)
{
	if (bDeathHandled)
	{
		return;
	}
	bDeathHandled = true;

	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->CancelAllAbilities();

		if (DeadStateEffectClass)
		{
			FGameplayEffectContextHandle Context = AbilitySystemComponent->MakeEffectContext();
			Context.AddSourceObject(this);
			FGameplayEffectSpecHandle SpecHandle = AbilitySystemComponent->MakeOutgoingSpec(DeadStateEffectClass, 1.f, Context);
			if (SpecHandle.IsValid())
			{
				AbilitySystemComponent->ApplyGameplayEffectSpecToSelf(*SpecHandle.Data.Get());
			}
		}
	}

	GetCharacterMovement()->DisableMovement();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// Tilt body to indicate defeated state
	BodyMesh->SetRelativeRotation(FRotator(0.f, 0.f, 82.f));
	BodyMesh->SetRelativeLocation(FVector(0.f, 0.f, -65.f));
	if (BodyDynamicMat)
	{
		BodyDynamicMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.22f, 0.22f, 0.25f, 1.f));
	}

	PushCombatLog(FString::Printf(TEXT("[DEATH] %s defeated! Applied State.Dead"), *CharacterDisplayName));
	UE_LOG(LogDemo01GAS, Log, TEXT("[Death] %s defeated by %s"), *CharacterDisplayName, *GetNameSafe(KillerActor));

	if (UWorld* World = GetWorld())
	{
		if (ABasicCombatGameMode* GM = World->GetAuthGameMode<ABasicCombatGameMode>())
		{
			GM->NotifyCharacterDied(this);
		}
	}
}

void ABasicCombatCharacterBase::TriggerHitFlash()
{
	if (bDeathHandled || !BodyDynamicMat)
	{
		return;
	}

	BodyDynamicMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(1.f, 0.95f, 0.85f, 1.f));
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(HitFlashTimerHandle, this, &ABasicCombatCharacterBase::ClearHitFlash, 0.12f, false);
	}
}

void ABasicCombatCharacterBase::ClearHitFlash()
{
	if (!bDeathHandled && BodyDynamicMat)
	{
		BodyDynamicMat->SetVectorParameterValue(TEXT("Color"), BaseBodyColor);
	}
}
