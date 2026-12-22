#include "Characters/ComboPlayerCharacter.h"
#include "AbilitySystemComponent.h"
#include "Camera/CameraComponent.h"
#include "Core/ComboCombatGameMode.h"
#include "Core/Demo05GameplayTags.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "GAS/Abilities/Demo05Abilities.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"

AComboPlayerCharacter::AComboPlayerCharacter()
{
	TeamId = 0;
	CharacterDisplayName = TEXT("Blademaster");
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

void AComboPlayerCharacter::GrantAbilities()
{
	if (!HasAuthority() || !AbilitySystemComponent) { return; }
	AbilitySystemComponent->GiveAbility(FGameplayAbilitySpec(UGA_ComboMelee::StaticClass(), 1, INDEX_NONE, this));
	AbilitySystemComponent->GiveAbility(FGameplayAbilitySpec(UGA_HeavyBranch::StaticClass(), 1, INDEX_NONE, this));
	AbilitySystemComponent->GiveAbility(FGameplayAbilitySpec(UGA_DodgeCancel::StaticClass(), 1, INDEX_NONE, this));
	AbilitySystemComponent->GiveAbility(FGameplayAbilitySpec(UGA_HitReact::StaticClass(), 1, INDEX_NONE, this));
}

void AComboPlayerCharacter::EnsureInputAssets()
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
	LoadOrMake(IA_ComboAttack, TEXT("/Game/Input/IA_ComboAttack.IA_ComboAttack"), TEXT("RT_Combo"), EInputActionValueType::Boolean);
	LoadOrMake(IA_HeavyBranch, TEXT("/Game/Input/IA_HeavyBranch.IA_HeavyBranch"), TEXT("RT_Branch"), EInputActionValueType::Boolean);
	LoadOrMake(IA_Dodge, TEXT("/Game/Input/IA_Dodge.IA_Dodge"), TEXT("RT_Dodge"), EInputActionValueType::Boolean);
	LoadOrMake(IA_Restart, TEXT("/Game/Input/IA_Restart.IA_Restart"), TEXT("RT_Restart"), EInputActionValueType::Boolean);

	if (!DefaultIMC)
	{
		DefaultIMC = LoadObject<UInputMappingContext>(nullptr, TEXT("/Game/Input/IMC_Demo05.IMC_Demo05"));
		if (!DefaultIMC)
		{
			DefaultIMC = NewObject<UInputMappingContext>(this, TEXT("RT_IMC_Demo05"));
			FEnhancedActionKeyMapping& MW = DefaultIMC->MapKey(IA_Move, EKeys::W);
			UInputModifierSwizzleAxis* SW = NewObject<UInputModifierSwizzleAxis>(DefaultIMC); SW->Order = EInputAxisSwizzle::YXZ; MW.Modifiers.Add(SW);
			FEnhancedActionKeyMapping& MS = DefaultIMC->MapKey(IA_Move, EKeys::S);
			UInputModifierSwizzleAxis* SS = NewObject<UInputModifierSwizzleAxis>(DefaultIMC); SS->Order = EInputAxisSwizzle::YXZ; MS.Modifiers.Add(SS); MS.Modifiers.Add(NewObject<UInputModifierNegate>(DefaultIMC));
			DefaultIMC->MapKey(IA_Move, EKeys::D);
			DefaultIMC->MapKey(IA_Move, EKeys::A).Modifiers.Add(NewObject<UInputModifierNegate>(DefaultIMC));
			FEnhancedActionKeyMapping& ML = DefaultIMC->MapKey(IA_Look, EKeys::Mouse2D);
			UInputModifierNegate* NY = NewObject<UInputModifierNegate>(DefaultIMC); NY->bX = false; NY->bY = true; NY->bZ = false; ML.Modifiers.Add(NY);
			DefaultIMC->MapKey(IA_ComboAttack, EKeys::LeftMouseButton);
			DefaultIMC->MapKey(IA_ComboAttack, EKeys::One);
			DefaultIMC->MapKey(IA_HeavyBranch, EKeys::RightMouseButton);
			DefaultIMC->MapKey(IA_HeavyBranch, EKeys::Two);
			DefaultIMC->MapKey(IA_Dodge, EKeys::LeftShift);
			DefaultIMC->MapKey(IA_Dodge, EKeys::SpaceBar);
			DefaultIMC->MapKey(IA_Restart, EKeys::R);
		}
	}
}

void AComboPlayerCharacter::BeginPlay()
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

void AComboPlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	EnsureInputAssets();
	if (UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		EIC->BindAction(IA_Move, ETriggerEvent::Triggered, this, &AComboPlayerCharacter::Input_Move);
		EIC->BindAction(IA_Look, ETriggerEvent::Triggered, this, &AComboPlayerCharacter::Input_Look);
		EIC->BindAction(IA_ComboAttack, ETriggerEvent::Started, this, &AComboPlayerCharacter::Input_ComboAttack);
		EIC->BindAction(IA_HeavyBranch, ETriggerEvent::Started, this, &AComboPlayerCharacter::Input_HeavyBranch);
		EIC->BindAction(IA_Dodge, ETriggerEvent::Started, this, &AComboPlayerCharacter::Input_Dodge);
		EIC->BindAction(IA_Restart, ETriggerEvent::Started, this, &AComboPlayerCharacter::Input_Restart);
	}
}

void AComboPlayerCharacter::Input_Move(const FInputActionValue& Value)
{
	if (IsDead() || !Controller || (AbilitySystemComponent && AbilitySystemComponent->HasMatchingGameplayTag(Demo05Tags::State_HitStun))) { return; }
	const FVector2D V = Value.Get<FVector2D>();
	const FRotator Yaw(0.f, Controller->GetControlRotation().Yaw, 0.f);
	AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::X), V.Y);
	AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y), V.X);
}
void AComboPlayerCharacter::Input_Look(const FInputActionValue& Value)
{
	const FVector2D V = Value.Get<FVector2D>();
	if (Controller) { AddControllerYawInput(V.X); AddControllerPitchInput(V.Y); }
}
void AComboPlayerCharacter::Input_ComboAttack() { RequestMeleeComboInput(); }
void AComboPlayerCharacter::Input_HeavyBranch() { TryActivateSkillByTag(Demo05Tags::Ability_Combat_HeavyBranch); }
void AComboPlayerCharacter::Input_Dodge() { TryActivateSkillByTag(Demo05Tags::Ability_Combat_Dodge); }
void AComboPlayerCharacter::Input_Restart()
{
	if (AComboCombatGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<AComboCombatGameMode>() : nullptr) { GM->RestartCombat(); }
}
