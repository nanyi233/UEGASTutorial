#include "Characters/AdvancedPlayerCharacter.h"
#include "Camera/CameraComponent.h"
#include "Core/AdvancedGameMode.h"
#include "Core/Demo08GameplayTags.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "GAS/CombatGASComponent.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"

AAdvancedPlayerCharacter::AAdvancedPlayerCharacter()
{
	TeamId = 0;
	CharacterDisplayName = TEXT("Spellblade");
	BaseBodyColor = FLinearColor(0.15f, 0.58f, 0.98f, 1.f);
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 580.f;
	CameraBoom->SocketOffset = FVector(0.f, 0.f, 140.f);
	CameraBoom->bUsePawnControlRotation = true;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
}

void AAdvancedPlayerCharacter::SetupCharacterGAS()
{
	if (!AbilitySetAsset)
	{
		AbilitySetAsset = LoadObject<UAbilitySetDataAsset>(nullptr, TEXT("/Game/Data/DA_PlayerLoadout.DA_PlayerLoadout"));
		if (!AbilitySetAsset || AbilitySetAsset->GrantedAbilities.Num() == 0)
		{
			AbilitySetAsset = UBossPhaseDataAsset::CreateDefaultPlayerAbilitySet(this);
		}
	}
	if (AbilitySetAsset && AbilitySystemComponent)
	{
		AbilitySetAsset->GiveToAbilitySystem(AbilitySystemComponent, &GrantedHandles, this);
	}
}

void AAdvancedPlayerCharacter::EnsureInputAssets()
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
	LoadOrMake(IA_LightCombo, TEXT("/Game/Input/IA_LightCombo.IA_LightCombo"), TEXT("RT_Combo"), EInputActionValueType::Boolean);
	LoadOrMake(IA_FireBurst, TEXT("/Game/Input/IA_FireBurst.IA_FireBurst"), TEXT("RT_Fire"), EInputActionValueType::Boolean);
	LoadOrMake(IA_FrostWave, TEXT("/Game/Input/IA_FrostWave.IA_FrostWave"), TEXT("RT_Frost"), EInputActionValueType::Boolean);
	LoadOrMake(IA_StormStrike, TEXT("/Game/Input/IA_StormStrike.IA_StormStrike"), TEXT("RT_Storm"), EInputActionValueType::Boolean);
	LoadOrMake(IA_DodgeShield, TEXT("/Game/Input/IA_DodgeShield.IA_DodgeShield"), TEXT("RT_Dodge"), EInputActionValueType::Boolean);
	LoadOrMake(IA_Restart, TEXT("/Game/Input/IA_Restart.IA_Restart"), TEXT("RT_Restart"), EInputActionValueType::Boolean);

	if (!DefaultIMC)
	{
		DefaultIMC = LoadObject<UInputMappingContext>(nullptr, TEXT("/Game/Input/IMC_Demo08.IMC_Demo08"));
		if (!DefaultIMC)
		{
			DefaultIMC = NewObject<UInputMappingContext>(this, TEXT("RT_IMC_Demo08"));
			FEnhancedActionKeyMapping& MW = DefaultIMC->MapKey(IA_Move, EKeys::W);
			UInputModifierSwizzleAxis* SW = NewObject<UInputModifierSwizzleAxis>(DefaultIMC); SW->Order = EInputAxisSwizzle::YXZ; MW.Modifiers.Add(SW);
			FEnhancedActionKeyMapping& MS = DefaultIMC->MapKey(IA_Move, EKeys::S);
			UInputModifierSwizzleAxis* SS = NewObject<UInputModifierSwizzleAxis>(DefaultIMC); SS->Order = EInputAxisSwizzle::YXZ; MS.Modifiers.Add(SS); MS.Modifiers.Add(NewObject<UInputModifierNegate>(DefaultIMC));
			DefaultIMC->MapKey(IA_Move, EKeys::D);
			DefaultIMC->MapKey(IA_Move, EKeys::A).Modifiers.Add(NewObject<UInputModifierNegate>(DefaultIMC));
			FEnhancedActionKeyMapping& ML = DefaultIMC->MapKey(IA_Look, EKeys::Mouse2D);
			UInputModifierNegate* NY = NewObject<UInputModifierNegate>(DefaultIMC); NY->bX = false; NY->bY = true; NY->bZ = false; ML.Modifiers.Add(NY);
			DefaultIMC->MapKey(IA_LightCombo, EKeys::LeftMouseButton); DefaultIMC->MapKey(IA_LightCombo, EKeys::One);
			DefaultIMC->MapKey(IA_FireBurst, EKeys::RightMouseButton); DefaultIMC->MapKey(IA_FireBurst, EKeys::Two);
			DefaultIMC->MapKey(IA_FrostWave, EKeys::Q); DefaultIMC->MapKey(IA_FrostWave, EKeys::Three);
			DefaultIMC->MapKey(IA_StormStrike, EKeys::E); DefaultIMC->MapKey(IA_StormStrike, EKeys::Four);
			DefaultIMC->MapKey(IA_DodgeShield, EKeys::LeftShift); DefaultIMC->MapKey(IA_DodgeShield, EKeys::Five);
			DefaultIMC->MapKey(IA_Restart, EKeys::R);
		}
	}
}

void AAdvancedPlayerCharacter::BeginPlay()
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

void AAdvancedPlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	EnsureInputAssets();
	if (UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		EIC->BindAction(IA_Move, ETriggerEvent::Triggered, this, &AAdvancedPlayerCharacter::Input_Move);
		EIC->BindAction(IA_Look, ETriggerEvent::Triggered, this, &AAdvancedPlayerCharacter::Input_Look);
		EIC->BindAction(IA_LightCombo, ETriggerEvent::Started, this, &AAdvancedPlayerCharacter::Input_LightCombo);
		EIC->BindAction(IA_FireBurst, ETriggerEvent::Started, this, &AAdvancedPlayerCharacter::Input_FireBurst);
		EIC->BindAction(IA_FrostWave, ETriggerEvent::Started, this, &AAdvancedPlayerCharacter::Input_FrostWave);
		EIC->BindAction(IA_StormStrike, ETriggerEvent::Started, this, &AAdvancedPlayerCharacter::Input_StormStrike);
		EIC->BindAction(IA_DodgeShield, ETriggerEvent::Started, this, &AAdvancedPlayerCharacter::Input_DodgeShield);
		EIC->BindAction(IA_Restart, ETriggerEvent::Started, this, &AAdvancedPlayerCharacter::Input_Restart);
	}
}

void AAdvancedPlayerCharacter::Input_Move(const FInputActionValue& Value)
{
	if (IsDead() || !Controller) { return; }
	const FVector2D V = Value.Get<FVector2D>();
	const FRotator Yaw(0.f, Controller->GetControlRotation().Yaw, 0.f);
	AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::X), V.Y);
	AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y), V.X);
}
void AAdvancedPlayerCharacter::Input_Look(const FInputActionValue& Value)
{
	const FVector2D V = Value.Get<FVector2D>();
	if (Controller) { AddControllerYawInput(V.X); AddControllerPitchInput(V.Y); }
}
void AAdvancedPlayerCharacter::Input_LightCombo() { if (AbilitySystemComponent) { AbilitySystemComponent->AbilityInputTagPressed(Demo08Tags::InputTag_Adv_LightCombo); } }
void AAdvancedPlayerCharacter::Input_FireBurst() { if (AbilitySystemComponent) { AbilitySystemComponent->AbilityInputTagPressed(Demo08Tags::InputTag_Adv_FireBurst); } }
void AAdvancedPlayerCharacter::Input_FrostWave() { if (AbilitySystemComponent) { AbilitySystemComponent->AbilityInputTagPressed(Demo08Tags::InputTag_Adv_FrostWave); } }
void AAdvancedPlayerCharacter::Input_StormStrike() { if (AbilitySystemComponent) { AbilitySystemComponent->AbilityInputTagPressed(Demo08Tags::InputTag_Adv_StormStrike); } }
void AAdvancedPlayerCharacter::Input_DodgeShield() { if (AbilitySystemComponent) { AbilitySystemComponent->AbilityInputTagPressed(Demo08Tags::InputTag_Adv_DodgeShield); } }
void AAdvancedPlayerCharacter::Input_Restart()
{
	if (AAdvancedGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<AAdvancedGameMode>() : nullptr) { GM->RestartCombat(); }
}
