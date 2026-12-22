#include "Characters/MPCombatCharacter.h"
#include "AbilitySystemComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/Demo07GameplayTags.h"
#include "Core/MPCombatGameMode.h"
#include "Core/MPCombatPlayerState.h"
#include "Demo07_MultiplayerCombat.h"
#include "Engine/LocalPlayer.h"
#include "Engine/StaticMesh.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "GAS/Abilities/Demo07Abilities.h"
#include "GAS/Attributes/MPCombatAttributeSet.h"
#include "GAS/Effects/Demo07Effects.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

AMPCombatCharacter::AMPCombatCharacter()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	SetReplicateMovement(true);

	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.f);
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->MaxWalkSpeed = 540.f;

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 540.f;
	CameraBoom->SocketOffset = FVector(0.f, 0.f, 125.f);
	CameraBoom->bUsePawnControlRotation = true;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);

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

void AMPCombatCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AMPCombatCharacter, bIsDead);
}

UAbilitySystemComponent* AMPCombatCharacter::GetAbilitySystemComponent() const
{
	const AMPCombatPlayerState* PS = GetPlayerState<AMPCombatPlayerState>();
	return PS ? PS->GetAbilitySystemComponent() : nullptr;
}

UMPCombatAttributeSet* AMPCombatCharacter::GetAttributeSet() const
{
	const AMPCombatPlayerState* PS = GetPlayerState<AMPCombatPlayerState>();
	return PS ? PS->GetAttributeSet() : nullptr;
}

void AMPCombatCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (UMaterialInterface* BaseMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")))
	{
		BodyDynamicMat = UMaterialInstanceDynamic::Create(BaseMat, this);
		const FLinearColor Col = IsLocallyControlled() ? FLinearColor(0.15f, 0.6f, 0.98f, 1.f) : FLinearColor(0.95f, 0.35f, 0.22f, 1.f);
		BodyDynamicMat->SetVectorParameterValue(TEXT("Color"), Col);
		BodyMesh->SetMaterial(0, BodyDynamicMat);
		HeadMesh->SetMaterial(0, BodyDynamicMat);
	}

	EnsureInputAssets();
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (PC->IsLocalController())
		{
			if (UEnhancedInputLocalPlayerSubsystem* Sub = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
			{
				if (DefaultIMC) { Sub->AddMappingContext(DefaultIMC, 0); }
			}
		}
	}
}

void AMPCombatCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
	// SERVER: Init ASC (Owner = PlayerState, Avatar = this Character) and grant abilities
	InitAbilityActorInfoFromPlayerState();
	ServerGrantStartupAbilitiesAndEffects();
}

void AMPCombatCharacter::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();
	// CLIENT: Init ASC (Owner = PlayerState, Avatar = this Character)
	InitAbilityActorInfoFromPlayerState();
}

void AMPCombatCharacter::InitAbilityActorInfoFromPlayerState()
{
	AMPCombatPlayerState* PS = GetPlayerState<AMPCombatPlayerState>();
	if (!PS || !PS->GetAbilitySystemComponent()) { return; }

	UAbilitySystemComponent* ASC = PS->GetAbilitySystemComponent();
	ASC->InitAbilityActorInfo(PS, this);

	UE_LOG(LogDemo07GAS, Log, TEXT("[ASC Init] Role=%d NetMode=%d Owner=%s Avatar=%s HP=%.0f Mana=%.0f"),
		static_cast<int32>(GetLocalRole()),
		static_cast<int32>(GetNetMode()),
		*GetNameSafe(PS),
		*GetNameSafe(this),
		PS->GetAttributeSet() ? PS->GetAttributeSet()->GetHealth() : 0.f,
		PS->GetAttributeSet() ? PS->GetAttributeSet()->GetMana() : 0.f);
}

void AMPCombatCharacter::ServerGrantStartupAbilitiesAndEffects()
{
	if (!HasAuthority()) { return; }
	AMPCombatPlayerState* PS = GetPlayerState<AMPCombatPlayerState>();
	if (!PS || !PS->GetAbilitySystemComponent()) { return; }

	UAbilitySystemComponent* ASC = PS->GetAbilitySystemComponent();

	// Bind OutOfHealth delegate to current Avatar pawn (rebind cleanly on respawn!)
	if (UMPCombatAttributeSet* AS = PS->GetAttributeSet())
	{
		AS->OnOutOfHealth.RemoveAll(this);
		AS->OnOutOfHealth.AddUObject(this, &AMPCombatCharacter::HandleOutOfHealth);
		AS->ResetForRespawn();
	}

	// Remove any lingering State.Dead from previous life on respawn
	ASC->RemoveActiveEffectsWithGrantedTags(FGameplayTagContainer(Demo07Tags::State_Dead));

	// Only grant abilities once per PlayerState (they persist across respawn!)
	if (ASC->GetActivatableAbilities().Num() == 0)
	{
		ASC->GiveAbility(FGameplayAbilitySpec(UGA_MPPredictedBolt::StaticClass(), 1, INDEX_NONE, PS));
		ASC->GiveAbility(FGameplayAbilitySpec(UGA_MPPredictedDash::StaticClass(), 1, INDEX_NONE, PS));
		ASC->GiveAbility(FGameplayAbilitySpec(UGA_MPServerHeal::StaticClass(), 1, INDEX_NONE, PS));

		FGameplayEffectContextHandle Ctx = ASC->MakeEffectContext();
		ASC->ApplyGameplayEffectSpecToSelf(*ASC->MakeOutgoingSpec(UGE_MPPassiveRegen::StaticClass(), 1.f, Ctx).Data.Get());
	}
	bAbilitiesGrantedOnServer = true;
}

void AMPCombatCharacter::HandleOutOfHealth(AActor* KillerActor)
{
	if (!HasAuthority() || bIsDead) { return; }
	bIsDead = true;

	if (UAbilitySystemComponent* ASC = GetAbilitySystemComponent())
	{
		ASC->CancelAllAbilities();
		FGameplayEffectContextHandle Ctx = ASC->MakeEffectContext();
		ASC->ApplyGameplayEffectSpecToSelf(*ASC->MakeOutgoingSpec(UGE_MPDeadState::StaticClass(), 1.f, Ctx).Data.Get());
	}

	ApplyDeathVisuals();

	if (AMPCombatGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<AMPCombatGameMode>() : nullptr)
	{
		GM->ServerHandlePlayerKilled(this, KillerActor);
	}
}

void AMPCombatCharacter::OnRep_IsDead()
{
	if (bIsDead) { ApplyDeathVisuals(); }
}

void AMPCombatCharacter::ApplyDeathVisuals()
{
	GetCharacterMovement()->DisableMovement();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BodyMesh->SetRelativeRotation(FRotator(0.f, 0.f, 82.f));
	if (BodyDynamicMat) { BodyDynamicMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.22f, 0.22f, 0.25f, 1.f)); }
}

bool AMPCombatCharacter::TryActivateSkillByTag(const FGameplayTag& Tag)
{
	UAbilitySystemComponent* ASC = GetAbilitySystemComponent();
	return ASC && ASC->TryActivateAbilitiesByTag(FGameplayTagContainer(Tag));
}

void AMPCombatCharacter::EnsureInputAssets()
{
	auto LoadOrMake = [this](TObjectPtr<UInputAction>& Slot, const TCHAR* Path, const TCHAR* Name, EInputActionValueType Type)
	{
		if (!Slot)
		{
			Slot = LoadObject<UInputAction>(nullptr, Path);
			if (!Slot) { Slot = NewObject<UInputAction>(this, Name); Slot->ValueType = Type; }
		}
	};
	LoadOrMake(IA_Move, TEXT("/Game/Input/IA_Move.IA_Move"), TEXT("RT_Move"), EInputActionValueType::Axis2D);
	LoadOrMake(IA_Look, TEXT("/Game/Input/IA_Look.IA_Look"), TEXT("RT_Look"), EInputActionValueType::Axis2D);
	LoadOrMake(IA_Jump, TEXT("/Game/Input/IA_Jump.IA_Jump"), TEXT("RT_Jump"), EInputActionValueType::Boolean);
	LoadOrMake(IA_Bolt, TEXT("/Game/Input/IA_Bolt.IA_Bolt"), TEXT("RT_Bolt"), EInputActionValueType::Boolean);
	LoadOrMake(IA_Dash, TEXT("/Game/Input/IA_Dash.IA_Dash"), TEXT("RT_Dash"), EInputActionValueType::Boolean);
	LoadOrMake(IA_Heal, TEXT("/Game/Input/IA_Heal.IA_Heal"), TEXT("RT_Heal"), EInputActionValueType::Boolean);

	if (!DefaultIMC)
	{
		DefaultIMC = LoadObject<UInputMappingContext>(nullptr, TEXT("/Game/Input/IMC_Demo07.IMC_Demo07"));
		if (!DefaultIMC)
		{
			DefaultIMC = NewObject<UInputMappingContext>(this, TEXT("RT_IMC_Demo07"));
			FEnhancedActionKeyMapping& MW = DefaultIMC->MapKey(IA_Move, EKeys::W);
			UInputModifierSwizzleAxis* SW = NewObject<UInputModifierSwizzleAxis>(DefaultIMC); SW->Order = EInputAxisSwizzle::YXZ; MW.Modifiers.Add(SW);
			FEnhancedActionKeyMapping& MS = DefaultIMC->MapKey(IA_Move, EKeys::S);
			UInputModifierSwizzleAxis* SS = NewObject<UInputModifierSwizzleAxis>(DefaultIMC); SS->Order = EInputAxisSwizzle::YXZ; MS.Modifiers.Add(SS); MS.Modifiers.Add(NewObject<UInputModifierNegate>(DefaultIMC));
			DefaultIMC->MapKey(IA_Move, EKeys::D);
			DefaultIMC->MapKey(IA_Move, EKeys::A).Modifiers.Add(NewObject<UInputModifierNegate>(DefaultIMC));
			FEnhancedActionKeyMapping& ML = DefaultIMC->MapKey(IA_Look, EKeys::Mouse2D);
			UInputModifierNegate* NY = NewObject<UInputModifierNegate>(DefaultIMC); NY->bX = false; NY->bY = true; NY->bZ = false; ML.Modifiers.Add(NY);
			DefaultIMC->MapKey(IA_Jump, EKeys::SpaceBar);
			DefaultIMC->MapKey(IA_Bolt, EKeys::LeftMouseButton);
			DefaultIMC->MapKey(IA_Bolt, EKeys::One);
			DefaultIMC->MapKey(IA_Dash, EKeys::LeftShift);
			DefaultIMC->MapKey(IA_Dash, EKeys::Two);
			DefaultIMC->MapKey(IA_Heal, EKeys::Q);
			DefaultIMC->MapKey(IA_Heal, EKeys::Three);
		}
	}
}

void AMPCombatCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	EnsureInputAssets();
	if (UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		EIC->BindAction(IA_Move, ETriggerEvent::Triggered, this, &AMPCombatCharacter::Input_Move);
		EIC->BindAction(IA_Look, ETriggerEvent::Triggered, this, &AMPCombatCharacter::Input_Look);
		EIC->BindAction(IA_Jump, ETriggerEvent::Started, this, &ACharacter::Jump);
		EIC->BindAction(IA_Jump, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
		EIC->BindAction(IA_Bolt, ETriggerEvent::Started, this, &AMPCombatCharacter::Input_Bolt);
		EIC->BindAction(IA_Dash, ETriggerEvent::Started, this, &AMPCombatCharacter::Input_Dash);
		EIC->BindAction(IA_Heal, ETriggerEvent::Started, this, &AMPCombatCharacter::Input_Heal);
	}
}

void AMPCombatCharacter::Input_Move(const FInputActionValue& Value)
{
	if (bIsDead || !Controller) { return; }
	const FVector2D V = Value.Get<FVector2D>();
	const FRotator Yaw(0.f, Controller->GetControlRotation().Yaw, 0.f);
	AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::X), V.Y);
	AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y), V.X);
}
void AMPCombatCharacter::Input_Look(const FInputActionValue& Value)
{
	const FVector2D V = Value.Get<FVector2D>();
	if (Controller) { AddControllerYawInput(V.X); AddControllerPitchInput(V.Y); }
}
void AMPCombatCharacter::Input_Bolt() { TryActivateSkillByTag(Demo07Tags::Ability_MP_PredictedBolt); }
void AMPCombatCharacter::Input_Dash() { TryActivateSkillByTag(Demo07Tags::Ability_MP_PredictedDash); }
void AMPCombatCharacter::Input_Heal() { TryActivateSkillByTag(Demo07Tags::Ability_MP_ServerHeal); }
