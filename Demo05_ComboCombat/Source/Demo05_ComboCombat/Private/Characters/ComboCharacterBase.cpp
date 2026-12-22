#include "Characters/ComboCharacterBase.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/ComboCombatGameMode.h"
#include "Core/Demo05GameplayTags.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GAS/Abilities/Demo05Abilities.h"
#include "GAS/Attributes/ComboAttributeSet.h"
#include "GAS/Effects/Demo05Effects.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

AComboCharacterBase::AComboCharacterBase()
{
	PrimaryActorTick.bCanEverTick = false;
	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.f);
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->MaxWalkSpeed = 540.f;

	AbilitySystemComponent = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
	AbilitySystemComponent->SetIsReplicated(true);
	AbilitySystemComponent->SetReplicationMode(EGameplayEffectReplicationMode::Minimal);
	AttributeSet = CreateDefaultSubobject<UComboAttributeSet>(TEXT("AttributeSet"));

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

UAbilitySystemComponent* AComboCharacterBase::GetAbilitySystemComponent() const { return AbilitySystemComponent; }

void AComboCharacterBase::BeginPlay()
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

void AComboCharacterBase::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
	InitializeGAS();
}

void AComboCharacterBase::InitializeGAS()
{
	if (bGASInitialized || !AbilitySystemComponent) { return; }
	bGASInitialized = true;
	AbilitySystemComponent->InitAbilityActorInfo(this, this);
	GrantAbilities();
	if (AttributeSet) { AttributeSet->OnOutOfHealth.AddUObject(this, &AComboCharacterBase::HandleOutOfHealth); }
}

void AComboCharacterBase::GrantAbilities() {}

bool AComboCharacterBase::IsDead() const
{
	return bDeathHandled || (AbilitySystemComponent && AbilitySystemComponent->HasMatchingGameplayTag(Demo05Tags::State_Dead));
}

bool AComboCharacterBase::RequestMeleeComboInput()
{
	if (!AbilitySystemComponent || IsDead()) { return false; }

	if (AbilitySystemComponent->HasMatchingGameplayTag(Demo05Tags::State_ComboWindow))
	{
		// Combo window is open: send GameplayEvent to advance immediately
		FGameplayEventData Payload;
		Payload.EventTag = Demo05Tags::Event_Combo_Advance;
		Payload.Instigator = this;
		UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(this, Demo05Tags::Event_Combo_Advance, Payload);
		return true;
	}

	if (AbilitySystemComponent->HasMatchingGameplayTag(Demo05Tags::State_Attacking))
	{
		// Still in windup before window opens -> buffer input!
		bBufferedAttack = true;
		PushCombatLog(TEXT("[Input Buffer] Attack buffered during windup (waiting for ComboWindow)..."));
		return true;
	}

	return TryActivateSkillByTag(Demo05Tags::Ability_Combat_Melee);
}

bool AComboCharacterBase::TryActivateSkillByTag(const FGameplayTag& Tag)
{
	return AbilitySystemComponent && AbilitySystemComponent->TryActivateAbilitiesByTag(FGameplayTagContainer(Tag));
}

UGA_ComboMelee* AComboCharacterBase::GetActiveComboAbilityInstance() const
{
	if (!AbilitySystemComponent) { return nullptr; }
	for (const FGameplayAbilitySpec& Spec : AbilitySystemComponent->GetActivatableAbilities())
	{
		if (Spec.IsActive() && Spec.Ability && Spec.Ability->IsA<UGA_ComboMelee>())
		{
			return Cast<UGA_ComboMelee>(Spec.GetPrimaryInstance());
		}
	}
	return nullptr;
}

void AComboCharacterBase::PushCombatLog(const FString& Msg)
{
	if (AComboCombatGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<AComboCombatGameMode>() : nullptr) { GM->AddCombatLogEntry(Msg); }
}

void AComboCharacterBase::HandleOutOfHealth(AActor* KillerActor)
{
	if (bDeathHandled) { return; }
	bDeathHandled = true;
	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->CancelAllAbilities();
		FGameplayEffectContextHandle Ctx = AbilitySystemComponent->MakeEffectContext();
		AbilitySystemComponent->ApplyGameplayEffectSpecToSelf(*AbilitySystemComponent->MakeOutgoingSpec(UGE_Demo05DeadState::StaticClass(), 1.f, Ctx).Data.Get());
	}
	GetCharacterMovement()->DisableMovement();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BodyMesh->SetRelativeRotation(FRotator(0.f, 0.f, 82.f));
	if (BodyDynamicMat) { BodyDynamicMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.22f, 0.22f, 0.25f, 1.f)); }

	if (AComboCombatGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<AComboCombatGameMode>() : nullptr)
	{
		GM->NotifyCharacterDied(this);
	}
}
