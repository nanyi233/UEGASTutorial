#include "Characters/ElementalCharacterBase.h"
#include "AbilitySystemComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/Demo06GameplayTags.h"
#include "Core/ElementalGameMode.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GAS/Attributes/ElementalAttributeSet.h"
#include "GAS/Effects/Demo06Effects.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

AElementalCharacterBase::AElementalCharacterBase()
{
	PrimaryActorTick.bCanEverTick = false;
	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.f);
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->MaxWalkSpeed = 500.f;

	AbilitySystemComponent = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
	AbilitySystemComponent->SetIsReplicated(true);
	AbilitySystemComponent->SetReplicationMode(EGameplayEffectReplicationMode::Minimal);
	AttributeSet = CreateDefaultSubobject<UElementalAttributeSet>(TEXT("AttributeSet"));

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

UAbilitySystemComponent* AElementalCharacterBase::GetAbilitySystemComponent() const { return AbilitySystemComponent; }

void AElementalCharacterBase::BeginPlay()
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

void AElementalCharacterBase::PossessedBy(AController* NewController) { Super::PossessedBy(NewController); InitializeGAS(); }

void AElementalCharacterBase::InitializeGAS()
{
	if (bGASInitialized || !AbilitySystemComponent) { return; }
	bGASInitialized = true;
	AbilitySystemComponent->InitAbilityActorInfo(this, this);
	GrantAbilities();

	AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(
		UElementalAttributeSet::GetMoveSpeedAttribute()).AddUObject(this, &AElementalCharacterBase::HandleMoveSpeedChanged);
	if (AttributeSet)
	{
		AttributeSet->OnDamageResolved.AddUObject(this, &AElementalCharacterBase::HandleDamageResolved);
		AttributeSet->OnOutOfHealth.AddUObject(this, &AElementalCharacterBase::HandleOutOfHealth);
	}
}

void AElementalCharacterBase::GrantAbilities() {}

bool AElementalCharacterBase::IsDead() const
{
	return bDeathHandled || (AbilitySystemComponent && AbilitySystemComponent->HasMatchingGameplayTag(Demo06Tags::State_Dead));
}

bool AElementalCharacterBase::TryActivateSkillByTag(const FGameplayTag& Tag)
{
	return AbilitySystemComponent && AbilitySystemComponent->TryActivateAbilitiesByTag(FGameplayTagContainer(Tag));
}

void AElementalCharacterBase::PushCombatLog(const FString& Msg)
{
	if (AElementalGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<AElementalGameMode>() : nullptr) { GM->AddCombatLogEntry(Msg); }
}

void AElementalCharacterBase::HandleMoveSpeedChanged(const FOnAttributeChangeData& Data)
{
	GetCharacterMovement()->MaxWalkSpeed = Data.NewValue;
}

void AElementalCharacterBase::HandleDamageResolved(AActor* InstigatorActor, float Damage, FGameplayTag ElemTag, FGameplayTag ReactTag, float RemainingHP)
{
	LastDamageTaken = Damage;
	LastReactionTag = ReactTag;

	if (ReactTag.IsValid())
	{
		PushCombatLog(FString::Printf(TEXT("[REACTION %s!] %s took %.0f dmg (HP=%.0f)"), *ReactTag.ToString(), *CharacterDisplayName, Damage, RemainingHP));
	}
	else
	{
		PushCombatLog(FString::Printf(TEXT("[%s] %s took %.0f dmg (HP=%.0f)"), *ElemTag.ToString(), *CharacterDisplayName, Damage, RemainingHP));
	}
}

void AElementalCharacterBase::HandleOutOfHealth(AActor* KillerActor)
{
	if (bDeathHandled) { return; }
	bDeathHandled = true;
	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->CancelAllAbilities();
		FGameplayEffectContextHandle Ctx = AbilitySystemComponent->MakeEffectContext();
		AbilitySystemComponent->ApplyGameplayEffectSpecToSelf(*AbilitySystemComponent->MakeOutgoingSpec(UGE_Demo06DeadState::StaticClass(), 1.f, Ctx).Data.Get());
	}
	GetCharacterMovement()->DisableMovement();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BodyMesh->SetRelativeRotation(FRotator(0.f, 0.f, 82.f));
	if (BodyDynamicMat) { BodyDynamicMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.22f, 0.22f, 0.25f, 1.f)); }

	if (AElementalGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<AElementalGameMode>() : nullptr)
	{
		GM->NotifyCharacterDied(this);
	}
}
