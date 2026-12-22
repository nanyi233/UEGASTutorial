#include "Characters/RPGPlayerCharacter.h"
#include "AbilitySystemComponent.h"
#include "Camera/CameraComponent.h"
#include "Core/Demo04GameplayTags.h"
#include "Core/RPGGameMode.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "GAS/Abilities/Demo04Abilities.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"

ARPGPlayerCharacter::ARPGPlayerCharacter()
{
	TeamId = 0;
	CharacterDisplayName = TEXT("RPG Hero");
	BaseBodyColor = FLinearColor(0.16f, 0.56f, 0.96f, 1.f);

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
}

void ARPGPlayerCharacter::GrantAbilities()
{
	if (!HasAuthority() || !AbilitySystemComponent) { return; }
	AbilitySystemComponent->GiveAbility(FGameplayAbilitySpec(UGA_RPGStrike::StaticClass(), 1, INDEX_NONE, this));
	AbilitySystemComponent->GiveAbility(FGameplayAbilitySpec(UGA_PowerSmash::StaticClass(), 1, INDEX_NONE, this));
	AbilitySystemComponent->GiveAbility(FGameplayAbilitySpec(UGA_WarCry::StaticClass(), 1, INDEX_NONE, this));
}

void ARPGPlayerCharacter::EnsureInputAssets()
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
	LoadOrMake(IA_Strike, TEXT("/Game/Input/IA_Strike.IA_Strike"), TEXT("RT_Strike"), EInputActionValueType::Boolean);
	LoadOrMake(IA_PowerSmash, TEXT("/Game/Input/IA_PowerSmash.IA_PowerSmash"), TEXT("RT_Smash"), EInputActionValueType::Boolean);
	LoadOrMake(IA_WarCry, TEXT("/Game/Input/IA_WarCry.IA_WarCry"), TEXT("RT_WarCry"), EInputActionValueType::Boolean);
	LoadOrMake(IA_Restart, TEXT("/Game/Input/IA_Restart.IA_Restart"), TEXT("RT_Restart"), EInputActionValueType::Boolean);

	if (!DefaultIMC)
	{
		DefaultIMC = LoadObject<UInputMappingContext>(nullptr, TEXT("/Game/Input/IMC_Demo04.IMC_Demo04"));
		if (!DefaultIMC)
		{
			DefaultIMC = NewObject<UInputMappingContext>(this, TEXT("RT_IMC_Demo04"));
			FEnhancedActionKeyMapping& MW = DefaultIMC->MapKey(IA_Move, EKeys::W);
			UInputModifierSwizzleAxis* SW = NewObject<UInputModifierSwizzleAxis>(DefaultIMC); SW->Order = EInputAxisSwizzle::YXZ; MW.Modifiers.Add(SW);
			FEnhancedActionKeyMapping& MS = DefaultIMC->MapKey(IA_Move, EKeys::S);
			UInputModifierSwizzleAxis* SS = NewObject<UInputModifierSwizzleAxis>(DefaultIMC); SS->Order = EInputAxisSwizzle::YXZ; MS.Modifiers.Add(SS); MS.Modifiers.Add(NewObject<UInputModifierNegate>(DefaultIMC));
			DefaultIMC->MapKey(IA_Move, EKeys::D);
			DefaultIMC->MapKey(IA_Move, EKeys::A).Modifiers.Add(NewObject<UInputModifierNegate>(DefaultIMC));
			FEnhancedActionKeyMapping& ML = DefaultIMC->MapKey(IA_Look, EKeys::Mouse2D);
			UInputModifierNegate* NY = NewObject<UInputModifierNegate>(DefaultIMC); NY->bX = false; NY->bY = true; NY->bZ = false; ML.Modifiers.Add(NY);
			DefaultIMC->MapKey(IA_Jump, EKeys::SpaceBar);
			DefaultIMC->MapKey(IA_Strike, EKeys::LeftMouseButton);
			DefaultIMC->MapKey(IA_Strike, EKeys::One);
			DefaultIMC->MapKey(IA_PowerSmash, EKeys::RightMouseButton);
			DefaultIMC->MapKey(IA_PowerSmash, EKeys::Two);
			DefaultIMC->MapKey(IA_WarCry, EKeys::Q);
			DefaultIMC->MapKey(IA_WarCry, EKeys::Three);
			DefaultIMC->MapKey(IA_Restart, EKeys::R);
		}
	}
}

void ARPGPlayerCharacter::BeginPlay()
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

void ARPGPlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	EnsureInputAssets();
	if (UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		EIC->BindAction(IA_Move, ETriggerEvent::Triggered, this, &ARPGPlayerCharacter::Input_Move);
		EIC->BindAction(IA_Look, ETriggerEvent::Triggered, this, &ARPGPlayerCharacter::Input_Look);
		EIC->BindAction(IA_Jump, ETriggerEvent::Started, this, &ACharacter::Jump);
		EIC->BindAction(IA_Jump, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
		EIC->BindAction(IA_Strike, ETriggerEvent::Started, this, &ARPGPlayerCharacter::Input_Strike);
		EIC->BindAction(IA_PowerSmash, ETriggerEvent::Started, this, &ARPGPlayerCharacter::Input_PowerSmash);
		EIC->BindAction(IA_WarCry, ETriggerEvent::Started, this, &ARPGPlayerCharacter::Input_WarCry);
		EIC->BindAction(IA_Restart, ETriggerEvent::Started, this, &ARPGPlayerCharacter::Input_Restart);
	}
}

void ARPGPlayerCharacter::Input_Move(const FInputActionValue& Value)
{
	if (IsDead() || !Controller) { return; }
	const FVector2D V = Value.Get<FVector2D>();
	const FRotator Yaw(0.f, Controller->GetControlRotation().Yaw, 0.f);
	AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::X), V.Y);
	AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y), V.X);
}
void ARPGPlayerCharacter::Input_Look(const FInputActionValue& Value)
{
	const FVector2D V = Value.Get<FVector2D>();
	if (Controller) { AddControllerYawInput(V.X); AddControllerPitchInput(V.Y); }
}
void ARPGPlayerCharacter::Input_Strike() { TryActivateSkillByTag(Demo04Tags::Ability_Skill_Strike); }
void ARPGPlayerCharacter::Input_PowerSmash() { TryActivateSkillByTag(Demo04Tags::Ability_Skill_PowerSmash); }
void ARPGPlayerCharacter::Input_WarCry() { TryActivateSkillByTag(Demo04Tags::Ability_Skill_WarCry); }
void ARPGPlayerCharacter::Input_Restart()
{
	if (ARPGGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<ARPGGameMode>() : nullptr) { GM->RestartCombat(); }
}
