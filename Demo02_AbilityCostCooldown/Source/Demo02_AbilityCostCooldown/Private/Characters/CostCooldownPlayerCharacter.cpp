#include "Characters/CostCooldownPlayerCharacter.h"
#include "Camera/CameraComponent.h"
#include "Core/CostCooldownGameMode.h"
#include "Core/Demo02GameplayTags.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "GAS/Abilities/Demo02Abilities.h"
#include "GAS/CostCooldownASC.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"

ACostCooldownPlayerCharacter::ACostCooldownPlayerCharacter()
{
	TeamId = 0;
	CharacterDisplayName = TEXT("MageBlade");
	DefaultMaxHealth = 120.f;
	DefaultMaxMana = 100.f;
	DefaultMaxStamina = 100.f;
	DefaultAttackPower = 22.f;
	BaseBodyColor = FLinearColor(0.14f, 0.56f, 0.96f, 1.f);

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 540.f;
	CameraBoom->SocketOffset = FVector(0.f, 0.f, 125.f);
	CameraBoom->bUsePawnControlRotation = true;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;
}

void ACostCooldownPlayerCharacter::GrantCharacterAbilities()
{
	if (!HasAuthority() || !AbilitySystemComponent)
	{
		return;
	}

	AbilitySystemComponent->GiveAbilityWithInputTag(UGA_LightSlash::StaticClass(), Demo02Tags::InputTag_Skill_LightSlash);
	AbilitySystemComponent->GiveAbilityWithInputTag(UGA_HeavyCleave::StaticClass(), Demo02Tags::InputTag_Skill_HeavyCleave);
	AbilitySystemComponent->GiveAbilityWithInputTag(UGA_Dash::StaticClass(), Demo02Tags::InputTag_Skill_Dash);
	AbilitySystemComponent->GiveAbilityWithInputTag(UGA_ChannelHeal::StaticClass(), Demo02Tags::InputTag_Skill_Heal);
}

void ACostCooldownPlayerCharacter::EnsureInputAssets()
{
	auto LoadOrMake = [this](TObjectPtr<UInputAction>& Slot, const TCHAR* Path, const TCHAR* FallbackName, EInputActionValueType Type)
	{
		if (!Slot)
		{
			Slot = LoadObject<UInputAction>(nullptr, Path);
			if (!Slot)
			{
				Slot = NewObject<UInputAction>(this, FallbackName);
				Slot->ValueType = Type;
			}
		}
	};

	LoadOrMake(IA_Move, TEXT("/Game/Input/IA_Move.IA_Move"), TEXT("RT_IA_Move"), EInputActionValueType::Axis2D);
	LoadOrMake(IA_Look, TEXT("/Game/Input/IA_Look.IA_Look"), TEXT("RT_IA_Look"), EInputActionValueType::Axis2D);
	LoadOrMake(IA_Jump, TEXT("/Game/Input/IA_Jump.IA_Jump"), TEXT("RT_IA_Jump"), EInputActionValueType::Boolean);
	LoadOrMake(IA_LightSlash, TEXT("/Game/Input/IA_LightSlash.IA_LightSlash"), TEXT("RT_IA_LightSlash"), EInputActionValueType::Boolean);
	LoadOrMake(IA_HeavyCleave, TEXT("/Game/Input/IA_HeavyCleave.IA_HeavyCleave"), TEXT("RT_IA_HeavyCleave"), EInputActionValueType::Boolean);
	LoadOrMake(IA_Dash, TEXT("/Game/Input/IA_Dash.IA_Dash"), TEXT("RT_IA_Dash"), EInputActionValueType::Boolean);
	LoadOrMake(IA_Heal, TEXT("/Game/Input/IA_Heal.IA_Heal"), TEXT("RT_IA_Heal"), EInputActionValueType::Boolean);
	LoadOrMake(IA_Cancel, TEXT("/Game/Input/IA_Cancel.IA_Cancel"), TEXT("RT_IA_Cancel"), EInputActionValueType::Boolean);
	LoadOrMake(IA_Restart, TEXT("/Game/Input/IA_Restart.IA_Restart"), TEXT("RT_IA_Restart"), EInputActionValueType::Boolean);

	if (!DefaultIMC)
	{
		DefaultIMC = LoadObject<UInputMappingContext>(nullptr, TEXT("/Game/Input/IMC_Demo02.IMC_Demo02"));
		if (!DefaultIMC)
		{
			DefaultIMC = NewObject<UInputMappingContext>(this, TEXT("RT_IMC_Demo02"));
			FEnhancedActionKeyMapping& MW = DefaultIMC->MapKey(IA_Move, EKeys::W);
			UInputModifierSwizzleAxis* SW = NewObject<UInputModifierSwizzleAxis>(DefaultIMC);
			SW->Order = EInputAxisSwizzle::YXZ;
			MW.Modifiers.Add(SW);

			FEnhancedActionKeyMapping& MS = DefaultIMC->MapKey(IA_Move, EKeys::S);
			UInputModifierSwizzleAxis* SS = NewObject<UInputModifierSwizzleAxis>(DefaultIMC);
			SS->Order = EInputAxisSwizzle::YXZ;
			MS.Modifiers.Add(SS);
			MS.Modifiers.Add(NewObject<UInputModifierNegate>(DefaultIMC));

			DefaultIMC->MapKey(IA_Move, EKeys::D);
			FEnhancedActionKeyMapping& MA = DefaultIMC->MapKey(IA_Move, EKeys::A);
			MA.Modifiers.Add(NewObject<UInputModifierNegate>(DefaultIMC));

			FEnhancedActionKeyMapping& ML = DefaultIMC->MapKey(IA_Look, EKeys::Mouse2D);
			UInputModifierNegate* NY = NewObject<UInputModifierNegate>(DefaultIMC);
			NY->bX = false; NY->bY = true; NY->bZ = false;
			ML.Modifiers.Add(NY);

			DefaultIMC->MapKey(IA_Jump, EKeys::SpaceBar);
			DefaultIMC->MapKey(IA_LightSlash, EKeys::LeftMouseButton);
			DefaultIMC->MapKey(IA_LightSlash, EKeys::One);
			DefaultIMC->MapKey(IA_HeavyCleave, EKeys::RightMouseButton);
			DefaultIMC->MapKey(IA_HeavyCleave, EKeys::Two);
			DefaultIMC->MapKey(IA_Dash, EKeys::LeftShift);
			DefaultIMC->MapKey(IA_Dash, EKeys::Three);
			DefaultIMC->MapKey(IA_Heal, EKeys::Q);
			DefaultIMC->MapKey(IA_Heal, EKeys::Four);
			DefaultIMC->MapKey(IA_Cancel, EKeys::E);
			DefaultIMC->MapKey(IA_Restart, EKeys::R);
		}
	}
}

void ACostCooldownPlayerCharacter::BeginPlay()
{
	Super::BeginPlay();
	EnsureInputAssets();

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Sub = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		{
			if (DefaultIMC) { Sub->AddMappingContext(DefaultIMC, 0); }
		}
	}
}

void ACostCooldownPlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	EnsureInputAssets();

	if (UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		EIC->BindAction(IA_Move, ETriggerEvent::Triggered, this, &ACostCooldownPlayerCharacter::Input_Move);
		EIC->BindAction(IA_Look, ETriggerEvent::Triggered, this, &ACostCooldownPlayerCharacter::Input_Look);
		EIC->BindAction(IA_Jump, ETriggerEvent::Started, this, &ACharacter::Jump);
		EIC->BindAction(IA_Jump, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
		EIC->BindAction(IA_LightSlash, ETriggerEvent::Started, this, &ACostCooldownPlayerCharacter::Input_LightSlash);
		EIC->BindAction(IA_HeavyCleave, ETriggerEvent::Started, this, &ACostCooldownPlayerCharacter::Input_HeavyCleave);
		EIC->BindAction(IA_Dash, ETriggerEvent::Started, this, &ACostCooldownPlayerCharacter::Input_Dash);
		EIC->BindAction(IA_Heal, ETriggerEvent::Started, this, &ACostCooldownPlayerCharacter::Input_Heal);
		EIC->BindAction(IA_Cancel, ETriggerEvent::Started, this, &ACostCooldownPlayerCharacter::Input_CancelChannel);
		EIC->BindAction(IA_Restart, ETriggerEvent::Started, this, &ACostCooldownPlayerCharacter::Input_Restart);
	}
}

void ACostCooldownPlayerCharacter::Input_Move(const FInputActionValue& Value)
{
	if (IsDead() || !Controller) { return; }
	const FVector2D Vec = Value.Get<FVector2D>();
	const FRotator YawRot(0.f, Controller->GetControlRotation().Yaw, 0.f);
	AddMovementInput(FRotationMatrix(YawRot).GetUnitAxis(EAxis::X), Vec.Y);
	AddMovementInput(FRotationMatrix(YawRot).GetUnitAxis(EAxis::Y), Vec.X);
}

void ACostCooldownPlayerCharacter::Input_Look(const FInputActionValue& Value)
{
	const FVector2D Vec = Value.Get<FVector2D>();
	if (Controller) { AddControllerYawInput(Vec.X); AddControllerPitchInput(Vec.Y); }
}

void ACostCooldownPlayerCharacter::Input_LightSlash() { if (AbilitySystemComponent) { AbilitySystemComponent->AbilityInputTagPressed(Demo02Tags::InputTag_Skill_LightSlash); } }
void ACostCooldownPlayerCharacter::Input_HeavyCleave() { if (AbilitySystemComponent) { AbilitySystemComponent->AbilityInputTagPressed(Demo02Tags::InputTag_Skill_HeavyCleave); } }
void ACostCooldownPlayerCharacter::Input_Dash() { if (AbilitySystemComponent) { AbilitySystemComponent->AbilityInputTagPressed(Demo02Tags::InputTag_Skill_Dash); } }
void ACostCooldownPlayerCharacter::Input_Heal() { if (AbilitySystemComponent) { AbilitySystemComponent->AbilityInputTagPressed(Demo02Tags::InputTag_Skill_Heal); } }
void ACostCooldownPlayerCharacter::Input_CancelChannel() { if (AbilitySystemComponent) { AbilitySystemComponent->CancelAbilitiesByAbilityTag(Demo02Tags::Ability_Skill_Heal); } }
void ACostCooldownPlayerCharacter::Input_Restart()
{
	if (ACostCooldownGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<ACostCooldownGameMode>() : nullptr)
	{
		GM->RestartCombat();
	}
}
