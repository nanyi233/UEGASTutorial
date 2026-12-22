#include "Characters/BuffDebuffPlayerCharacter.h"
#include "AbilitySystemComponent.h"
#include "Camera/CameraComponent.h"
#include "Core/BuffDebuffGameMode.h"
#include "Core/Demo03GameplayTags.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "GAS/Abilities/Demo03Abilities.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"

ABuffDebuffPlayerCharacter::ABuffDebuffPlayerCharacter()
{
	TeamId = 0;
	CharacterDisplayName = TEXT("Alchemist");
	BaseBodyColor = FLinearColor(0.16f, 0.56f, 0.96f, 1.f);
	bApplyInfiniteVigor = true;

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

void ABuffDebuffPlayerCharacter::GrantAbilities()
{
	if (!HasAuthority() || !AbilitySystemComponent) { return; }
	AbilitySystemComponent->GiveAbility(FGameplayAbilitySpec(UGA_PoisonStrike::StaticClass(), 1, INDEX_NONE, this));
	AbilitySystemComponent->GiveAbility(FGameplayAbilitySpec(UGA_FrostSlow::StaticClass(), 1, INDEX_NONE, this));
	AbilitySystemComponent->GiveAbility(FGameplayAbilitySpec(UGA_ArcaneShield::StaticClass(), 1, INDEX_NONE, this));
	AbilitySystemComponent->GiveAbility(FGameplayAbilitySpec(UGA_CleanseWard::StaticClass(), 1, INDEX_NONE, this));
}

void ABuffDebuffPlayerCharacter::EnsureInputAssets()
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
	LoadOrMake(IA_PoisonStrike, TEXT("/Game/Input/IA_PoisonStrike.IA_PoisonStrike"), TEXT("RT_Poison"), EInputActionValueType::Boolean);
	LoadOrMake(IA_FrostSlow, TEXT("/Game/Input/IA_FrostSlow.IA_FrostSlow"), TEXT("RT_Slow"), EInputActionValueType::Boolean);
	LoadOrMake(IA_ArcaneShield, TEXT("/Game/Input/IA_ArcaneShield.IA_ArcaneShield"), TEXT("RT_Shield"), EInputActionValueType::Boolean);
	LoadOrMake(IA_CleanseWard, TEXT("/Game/Input/IA_CleanseWard.IA_CleanseWard"), TEXT("RT_Cleanse"), EInputActionValueType::Boolean);
	LoadOrMake(IA_Restart, TEXT("/Game/Input/IA_Restart.IA_Restart"), TEXT("RT_Restart"), EInputActionValueType::Boolean);

	if (!DefaultIMC)
	{
		DefaultIMC = LoadObject<UInputMappingContext>(nullptr, TEXT("/Game/Input/IMC_Demo03.IMC_Demo03"));
		if (!DefaultIMC)
		{
			DefaultIMC = NewObject<UInputMappingContext>(this, TEXT("RT_IMC_Demo03"));
			FEnhancedActionKeyMapping& MW = DefaultIMC->MapKey(IA_Move, EKeys::W);
			UInputModifierSwizzleAxis* SW = NewObject<UInputModifierSwizzleAxis>(DefaultIMC); SW->Order = EInputAxisSwizzle::YXZ; MW.Modifiers.Add(SW);
			FEnhancedActionKeyMapping& MS = DefaultIMC->MapKey(IA_Move, EKeys::S);
			UInputModifierSwizzleAxis* SS = NewObject<UInputModifierSwizzleAxis>(DefaultIMC); SS->Order = EInputAxisSwizzle::YXZ; MS.Modifiers.Add(SS); MS.Modifiers.Add(NewObject<UInputModifierNegate>(DefaultIMC));
			DefaultIMC->MapKey(IA_Move, EKeys::D);
			DefaultIMC->MapKey(IA_Move, EKeys::A).Modifiers.Add(NewObject<UInputModifierNegate>(DefaultIMC));
			FEnhancedActionKeyMapping& ML = DefaultIMC->MapKey(IA_Look, EKeys::Mouse2D);
			UInputModifierNegate* NY = NewObject<UInputModifierNegate>(DefaultIMC); NY->bX = false; NY->bY = true; NY->bZ = false; ML.Modifiers.Add(NY);
			DefaultIMC->MapKey(IA_Jump, EKeys::SpaceBar);
			DefaultIMC->MapKey(IA_PoisonStrike, EKeys::LeftMouseButton);
			DefaultIMC->MapKey(IA_PoisonStrike, EKeys::One);
			DefaultIMC->MapKey(IA_FrostSlow, EKeys::RightMouseButton);
			DefaultIMC->MapKey(IA_FrostSlow, EKeys::Two);
			DefaultIMC->MapKey(IA_ArcaneShield, EKeys::Q);
			DefaultIMC->MapKey(IA_ArcaneShield, EKeys::Three);
			DefaultIMC->MapKey(IA_CleanseWard, EKeys::E);
			DefaultIMC->MapKey(IA_CleanseWard, EKeys::Four);
			DefaultIMC->MapKey(IA_Restart, EKeys::R);
		}
	}
}

void ABuffDebuffPlayerCharacter::BeginPlay()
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

void ABuffDebuffPlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	EnsureInputAssets();
	if (UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		EIC->BindAction(IA_Move, ETriggerEvent::Triggered, this, &ABuffDebuffPlayerCharacter::Input_Move);
		EIC->BindAction(IA_Look, ETriggerEvent::Triggered, this, &ABuffDebuffPlayerCharacter::Input_Look);
		EIC->BindAction(IA_Jump, ETriggerEvent::Started, this, &ACharacter::Jump);
		EIC->BindAction(IA_Jump, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
		EIC->BindAction(IA_PoisonStrike, ETriggerEvent::Started, this, &ABuffDebuffPlayerCharacter::Input_PoisonStrike);
		EIC->BindAction(IA_FrostSlow, ETriggerEvent::Started, this, &ABuffDebuffPlayerCharacter::Input_FrostSlow);
		EIC->BindAction(IA_ArcaneShield, ETriggerEvent::Started, this, &ABuffDebuffPlayerCharacter::Input_ArcaneShield);
		EIC->BindAction(IA_CleanseWard, ETriggerEvent::Started, this, &ABuffDebuffPlayerCharacter::Input_CleanseWard);
		EIC->BindAction(IA_Restart, ETriggerEvent::Started, this, &ABuffDebuffPlayerCharacter::Input_Restart);
	}
}

void ABuffDebuffPlayerCharacter::Input_Move(const FInputActionValue& Value)
{
	if (IsDead() || !Controller) { return; }
	const FVector2D V = Value.Get<FVector2D>();
	const FRotator Yaw(0.f, Controller->GetControlRotation().Yaw, 0.f);
	AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::X), V.Y);
	AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y), V.X);
}
void ABuffDebuffPlayerCharacter::Input_Look(const FInputActionValue& Value)
{
	const FVector2D V = Value.Get<FVector2D>();
	if (Controller) { AddControllerYawInput(V.X); AddControllerPitchInput(V.Y); }
}
void ABuffDebuffPlayerCharacter::Input_PoisonStrike() { TryActivateSkillByTag(Demo03Tags::Ability_Skill_PoisonStrike); }
void ABuffDebuffPlayerCharacter::Input_FrostSlow() { TryActivateSkillByTag(Demo03Tags::Ability_Skill_FrostSlow); }
void ABuffDebuffPlayerCharacter::Input_ArcaneShield() { TryActivateSkillByTag(Demo03Tags::Ability_Skill_ArcaneShield); }
void ABuffDebuffPlayerCharacter::Input_CleanseWard() { TryActivateSkillByTag(Demo03Tags::Ability_Skill_CleanseWard); }
void ABuffDebuffPlayerCharacter::Input_Restart()
{
	if (ABuffDebuffGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<ABuffDebuffGameMode>() : nullptr) { GM->RestartCombat(); }
}
