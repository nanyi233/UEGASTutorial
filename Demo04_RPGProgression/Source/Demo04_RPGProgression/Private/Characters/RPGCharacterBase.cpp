#include "Characters/RPGCharacterBase.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/Demo04GameplayTags.h"
#include "Core/RPGGameMode.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GAS/Attributes/RPGAttributeSet.h"
#include "GAS/Effects/Demo04Effects.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

ARPGCharacterBase::ARPGCharacterBase()
{
	PrimaryActorTick.bCanEverTick = false;
	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.f);
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->MaxWalkSpeed = 520.f;

	AbilitySystemComponent = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
	AbilitySystemComponent->SetIsReplicated(true);
	AbilitySystemComponent->SetReplicationMode(EGameplayEffectReplicationMode::Minimal);
	AttributeSet = CreateDefaultSubobject<URPGAttributeSet>(TEXT("AttributeSet"));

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

UAbilitySystemComponent* ARPGCharacterBase::GetAbilitySystemComponent() const { return AbilitySystemComponent; }

void ARPGCharacterBase::BeginPlay()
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

void ARPGCharacterBase::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
	InitializeGAS();
}

void ARPGCharacterBase::InitializeGAS()
{
	if (bGASInitialized || !AbilitySystemComponent) { return; }
	bGASInitialized = true;

	AbilitySystemComponent->InitAbilityActorInfo(this, this);
	GrantAbilities();

	if (AttributeSet)
	{
		AttributeSet->OnDamageTaken.AddUObject(this, &ARPGCharacterBase::HandleDamageTaken);
		AttributeSet->OnOutOfHealth.AddUObject(this, &ARPGCharacterBase::HandleOutOfHealth);
		AttributeSet->OnLevelUp.AddUObject(this, &ARPGCharacterBase::HandleLevelUp);
	}
}

void ARPGCharacterBase::GrantAbilities() {}

void ARPGCharacterBase::ConfigureStats(int32 InLevel, float InMaxHP, float InATK, float InArmor, float InXPReward, const FString& InName, const FLinearColor& InColor)
{
	CharacterDisplayName = InName;
	XPRewardOnDeath = InXPReward;
	BaseBodyColor = InColor;
	if (BodyDynamicMat) { BodyDynamicMat->SetVectorParameterValue(TEXT("Color"), BaseBodyColor); }
	if (AttributeSet)
	{
		AttributeSet->SetLevel(static_cast<float>(InLevel));
		AttributeSet->SetMaxHealth(InMaxHP);
		AttributeSet->SetHealth(InMaxHP);
		AttributeSet->SetAttackPower(InATK);
		AttributeSet->SetArmor(InArmor);
	}
}

bool ARPGCharacterBase::IsDead() const
{
	return bDeathHandled || (AbilitySystemComponent && AbilitySystemComponent->HasMatchingGameplayTag(Demo04Tags::State_Dead));
}

bool ARPGCharacterBase::TryActivateSkillByTag(const FGameplayTag& Tag)
{
	return AbilitySystemComponent && AbilitySystemComponent->TryActivateAbilitiesByTag(FGameplayTagContainer(Tag));
}

void ARPGCharacterBase::PushCombatLog(const FString& Msg)
{
	if (ARPGGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<ARPGGameMode>() : nullptr) { GM->AddCombatLogEntry(Msg); }
}

void ARPGCharacterBase::HandleDamageTaken(AActor* InstigatorActor, float Damage, float RemainingHP)
{
	PushCombatLog(FString::Printf(TEXT("[ExecCalc] %s took %.1f dmg (HP: %.0f)"), *CharacterDisplayName, Damage, RemainingHP));
}

void ARPGCharacterBase::HandleLevelUp(int32 OldLvl, int32 NewLvl)
{
	PushCombatLog(FString::Printf(TEXT("[LEVEL UP!] %s reached Lv%d! Base STR/ATK/Armor/MaxHP increased & Full Heal!"), *CharacterDisplayName, NewLvl));
}

void ARPGCharacterBase::HandleOutOfHealth(AActor* KillerActor)
{
	if (bDeathHandled) { return; }
	bDeathHandled = true;

	// Award XP to Killer via UGE_XPReward (Meta Attribute IncomingXP)
	if (TeamId == 1 && KillerActor && XPRewardOnDeath > 0.f)
	{
		if (UAbilitySystemComponent* KillerASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(KillerActor))
		{
			FGameplayEffectContextHandle Ctx = AbilitySystemComponent->MakeEffectContext();
			Ctx.AddSourceObject(this);
			FGameplayEffectSpecHandle XPSpec = AbilitySystemComponent->MakeOutgoingSpec(UGE_XPReward::StaticClass(), 1.f, Ctx);
			if (XPSpec.IsValid())
			{
				XPSpec.Data->SetSetByCallerMagnitude(Demo04Tags::Data_XP, XPRewardOnDeath);
				AbilitySystemComponent->ApplyGameplayEffectSpecToTarget(*XPSpec.Data.Get(), KillerASC);
				PushCombatLog(FString::Printf(TEXT("[XP] %s defeated! Awarded +%.0f XP via UGE_XPReward"), *CharacterDisplayName, XPRewardOnDeath));
			}
		}
	}

	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->CancelAllAbilities();
		FGameplayEffectContextHandle Ctx = AbilitySystemComponent->MakeEffectContext();
		AbilitySystemComponent->ApplyGameplayEffectSpecToSelf(*AbilitySystemComponent->MakeOutgoingSpec(UGE_Demo04DeadState::StaticClass(), 1.f, Ctx).Data.Get());
	}

	GetCharacterMovement()->DisableMovement();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BodyMesh->SetRelativeRotation(FRotator(0.f, 0.f, 82.f));
	if (BodyDynamicMat) { BodyDynamicMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.22f, 0.22f, 0.25f, 1.f)); }

	if (ARPGGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<ARPGGameMode>() : nullptr)
	{
		GM->NotifyCharacterDied(this);
	}
}
