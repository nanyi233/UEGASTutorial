#include "Characters/ElementalPlayerCharacter.h"
#include "AbilitySystemComponent.h"
#include "Camera/CameraComponent.h"
#include "Core/Demo06GameplayTags.h"
#include "Core/ElementalGameMode.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "GAS/Abilities/Demo06Abilities.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"

AElementalPlayerCharacter::AElementalPlayerCharacter()
{
	TeamId = 0;
	CharacterDisplayName = TEXT("Archmage");
	BaseBodyColor = FLinearColor(0.2f, 0.55f, 0.98f, 1.f);
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 560.f;
	CameraBoom->SocketOffset = FVector(0.f, 0.f, 130.f);
	CameraBoom->bUsePawnControlRotation = true;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
}

void AElementalPlayerCharacter::GrantAbilities()
{
	if (!HasAuthority() || !AbilitySystemComponent) { return; }
	AbilitySystemComponent->GiveAbility(FGameplayAbilitySpec(UGA_FireballBurst::StaticClass(), 1, INDEX_NONE, this));
	AbilitySystemComponent->GiveAbility(FGameplayAbilitySpec(UGA_FrostNova::StaticClass(), 1, INDEX_NONE, this));
	AbilitySystemComponent->GiveAbility(FGameplayAbilitySpec(UGA_ChainLightning::StaticClass(), 1, INDEX_NONE, this));
}

void AElementalPlayerCharacter::EnsureInputAssets()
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
	LoadOrMake(IA_Fireball, TEXT("/Game/Input/IA_Fireball.IA_Fireball"), TEXT("RT_Fire"), EInputActionValueType::Boolean);
	LoadOrMake(IA_FrostNova, TEXT("/Game/Input/IA_FrostNova.IA_FrostNova"), TEXT("RT_Frost"), EInputActionValueType::Boolean);
	LoadOrMake(IA_ChainLightning, TEXT("/Game/Input/IA_ChainLightning.IA_ChainLightning"), TEXT("RT_Light"), EInputActionValueType::Boolean);
	LoadOrMake(IA_Restart, TEXT("/Game/Input/IA_Restart.IA_Restart"), TEXT("RT_Restart"), EInputActionValueType::Boolean);

	if (!DefaultIMC)
	{
		DefaultIMC = LoadObject<UInputMappingContext>(nullptr, TEXT("/Game/Input/IMC_Demo06.IMC_Demo06"));
		if (!DefaultIMC)
		{
			DefaultIMC = NewObject<UInputMappingContext>(this, TEXT("RT_IMC_Demo06"));
			FEnhancedActionKeyMapping& MW = DefaultIMC->MapKey(IA_Move, EKeys::W);
			UInputModifierSwizzleAxis* SW = NewObject<UInputModifierSwizzleAxis>(DefaultIMC); SW->Order = EInputAxisSwizzle::YXZ; MW.Modifiers.Add(SW);
			FEnhancedActionKeyMapping& MS = DefaultIMC->MapKey(IA_Move, EKeys::S);
			UInputModifierSwizzleAxis* SS = NewObject<UInputModifierSwizzleAxis>(DefaultIMC); SS->Order = EInputAxisSwizzle::YXZ; MS.Modifiers.Add(SS); MS.Modifiers.Add(NewObject<UInputModifierNegate>(DefaultIMC));
			DefaultIMC->MapKey(IA_Move, EKeys::D);
			DefaultIMC->MapKey(IA_Move, EKeys::A).Modifiers.Add(NewObject<UInputModifierNegate>(DefaultIMC));
			FEnhancedActionKeyMapping& ML = DefaultIMC->MapKey(IA_Look, EKeys::Mouse2D);
			UInputModifierNegate* NY = NewObject<UInputModifierNegate>(DefaultIMC); NY->bX = false; NY->bY = true; NY->bZ = false; ML.Modifiers.Add(NY);
			DefaultIMC->MapKey(IA_Fireball, EKeys::LeftMouseButton);
			DefaultIMC->MapKey(IA_Fireball, EKeys::One);
			DefaultIMC->MapKey(IA_FrostNova, EKeys::RightMouseButton);
			DefaultIMC->MapKey(IA_FrostNova, EKeys::Two);
			DefaultIMC->MapKey(IA_ChainLightning, EKeys::Q);
			DefaultIMC->MapKey(IA_ChainLightning, EKeys::Three);
			DefaultIMC->MapKey(IA_Restart, EKeys::R);
		}
	}
}

void AElementalPlayerCharacter::BeginPlay()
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

void AElementalPlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	EnsureInputAssets();
	if (UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		EIC->BindAction(IA_Move, ETriggerEvent::Triggered, this, &AElementalPlayerCharacter::Input_Move);
		EIC->BindAction(IA_Look, ETriggerEvent::Triggered, this, &AElementalPlayerCharacter::Input_Look);
		EIC->BindAction(IA_Fireball, ETriggerEvent::Started, this, &AElementalPlayerCharacter::Input_Fireball);
		EIC->BindAction(IA_FrostNova, ETriggerEvent::Started, this, &AElementalPlayerCharacter::Input_FrostNova);
		EIC->BindAction(IA_ChainLightning, ETriggerEvent::Started, this, &AElementalPlayerCharacter::Input_ChainLightning);
		EIC->BindAction(IA_Restart, ETriggerEvent::Started, this, &AElementalPlayerCharacter::Input_Restart);
	}
}

void AElementalPlayerCharacter::Input_Move(const FInputActionValue& Value)
{
	if (IsDead() || !Controller) { return; }
	const FVector2D V = Value.Get<FVector2D>();
	const FRotator Yaw(0.f, Controller->GetControlRotation().Yaw, 0.f);
	AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::X), V.Y);
	AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y), V.X);
}
void AElementalPlayerCharacter::Input_Look(const FInputActionValue& Value)
{
	const FVector2D V = Value.Get<FVector2D>();
	if (Controller) { AddControllerYawInput(V.X); AddControllerPitchInput(V.Y); }
}
void AElementalPlayerCharacter::Input_Fireball() { TryActivateSkillByTag(Demo06Tags::Ability_Element_Fireball); }
void AElementalPlayerCharacter::Input_FrostNova() { TryActivateSkillByTag(Demo06Tags::Ability_Element_FrostNova); }
void AElementalPlayerCharacter::Input_ChainLightning() { TryActivateSkillByTag(Demo06Tags::Ability_Element_ChainLightning); }
void AElementalPlayerCharacter::Input_Restart()
{
	if (AElementalGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<AElementalGameMode>() : nullptr) { GM->RestartCombat(); }
}
