#include "Characters/AdvancedCharacterBase.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/AdvancedGameMode.h"
#include "Core/Demo08GameplayTags.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GAS/Attributes/AdvancedAttributeSet.h"
#include "GAS/CombatGASComponent.h"
#include "GAS/Effects/Demo08Effects.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

AAdvancedCharacterBase::AAdvancedCharacterBase()
{
	PrimaryActorTick.bCanEverTick = false;
	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.f);
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->MaxWalkSpeed = 540.f;

	AbilitySystemComponent = CreateDefaultSubobject<UCombatGASComponent>(TEXT("AbilitySystemComponent"));
	AbilitySystemComponent->SetIsReplicated(true);
	AbilitySystemComponent->SetReplicationMode(EGameplayEffectReplicationMode::Minimal);
	AttributeSet = CreateDefaultSubobject<UAdvancedAttributeSet>(TEXT("AttributeSet"));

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

UAbilitySystemComponent* AAdvancedCharacterBase::GetAbilitySystemComponent() const { return AbilitySystemComponent; }

void AAdvancedCharacterBase::BeginPlay()
{
	Super::BeginPlay();
	// Only tint placeholder basic-shape meshes; preserve custom multi-material medieval armor meshes!
	if (BodyMesh && BodyMesh->GetStaticMesh() && BodyMesh->GetStaticMesh()->GetName().Contains(TEXT("Cylinder")))
	{
		if (UMaterialInterface* BaseMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")))
		{
			BodyDynamicMat = UMaterialInstanceDynamic::Create(BaseMat, this);
			BodyDynamicMat->SetVectorParameterValue(TEXT("Color"), BaseBodyColor);
			BodyMesh->SetMaterial(0, BodyDynamicMat);
			HeadMesh->SetMaterial(0, BodyDynamicMat);
		}
	}
	InitializeGAS();
}

void AAdvancedCharacterBase::PossessedBy(AController* NewController) { Super::PossessedBy(NewController); InitializeGAS(); }

void AAdvancedCharacterBase::InitializeGAS()
{
	if (bGASInitialized || !AbilitySystemComponent) { return; }
	bGASInitialized = true;
	AbilitySystemComponent->InitAbilityActorInfo(this, this);
	SetupCharacterGAS();

	if (AttributeSet)
	{
		AttributeSet->OnDamageResolved.AddUObject(this, &AAdvancedCharacterBase::HandleDamageResolved);
		AttributeSet->OnOutOfHealth.AddUObject(this, &AAdvancedCharacterBase::HandleOutOfHealth);
	}
}

void AAdvancedCharacterBase::SetupCharacterGAS() {}

bool AAdvancedCharacterBase::IsDead() const
{
	return bDeathHandled || (AbilitySystemComponent && AbilitySystemComponent->HasMatchingGameplayTag(Demo08Tags::State_Dead));
}

void AAdvancedCharacterBase::PushCombatLog(const FString& Msg)
{
	if (AAdvancedGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<AAdvancedGameMode>() : nullptr) { GM->AddCombatLogEntry(Msg); }
}

void AAdvancedCharacterBase::HandleDamageResolved(AActor* InstigatorActor, float TotalDmg, FGameplayTag ReactionTag, bool bHitWeakness, float RemainingHP)
{
	if (AAdvancedGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<AAdvancedGameMode>() : nullptr)
	{
		if (TeamId == 1) { GM->RecordPlayerDamage(TotalDmg, ReactionTag.IsValid(), bHitWeakness); }
	}
	FString Suffix;
	if (bHitWeakness) { Suffix += TEXT(" [WEAKNESS!]"); }
	if (ReactionTag.IsValid()) { Suffix += FString::Printf(TEXT(" [%s!]"), *ReactionTag.ToString()); }
	PushCombatLog(FString::Printf(TEXT("[HIT] %s took %.0f dmg (HP=%.0f)%s"), *CharacterDisplayName, TotalDmg, RemainingHP, *Suffix));
}

void AAdvancedCharacterBase::HandleOutOfHealth(AActor* KillerActor)
{
	if (bDeathHandled) { return; }
	bDeathHandled = true;
	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->CancelAllAbilities();
		FGameplayEffectContextHandle Ctx = AbilitySystemComponent->MakeEffectContext();
		AbilitySystemComponent->ApplyGameplayEffectSpecToSelf(*AbilitySystemComponent->MakeOutgoingSpec(UGE_AdvDeadState::StaticClass(), 1.f, Ctx).Data.Get());
	}
	GetCharacterMovement()->DisableMovement();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BodyMesh->SetRelativeRotation(FRotator(0.f, 0.f, 82.f));
	if (BodyDynamicMat) { BodyDynamicMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.22f, 0.22f, 0.25f, 1.f)); }

	if (AAdvancedGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<AAdvancedGameMode>() : nullptr)
	{
		GM->NotifyCharacterDied(this);
	}
}
