#include "Characters/BasicCombatPlayerCharacter.h"
#include "Camera/CameraComponent.h"
#include "Core/BasicCombatGameMode.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"

ABasicCombatPlayerCharacter::ABasicCombatPlayerCharacter()
{
	TeamId = 0;
	CharacterDisplayName = TEXT("Player");
	DefaultMaxHealth = 120.f;
	DefaultAttackPower = 30.f;
	BaseBodyColor = FLinearColor(0.14f, 0.56f, 0.96f, 1.f);
	BaseWeaponColor = FLinearColor(0.88f, 0.92f, 1.f, 1.f);

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->MaxWalkSpeed = 540.f;
	GetCharacterMovement()->JumpZVelocity = 620.f;

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 520.f;
	CameraBoom->SocketOffset = FVector(0.f, 0.f, 120.f);
	CameraBoom->bUsePawnControlRotation = true;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;
}

void ABasicCombatPlayerCharacter::EnsureInputAssets()
{
	if (!MoveAction)
	{
		MoveAction = LoadObject<UInputAction>(nullptr, TEXT("/Game/Input/IA_Move.IA_Move"));
		if (!MoveAction)
		{
			MoveAction = NewObject<UInputAction>(this, TEXT("Runtime_IA_Move"));
			MoveAction->ValueType = EInputActionValueType::Axis2D;
		}
	}
	if (!LookAction)
	{
		LookAction = LoadObject<UInputAction>(nullptr, TEXT("/Game/Input/IA_Look.IA_Look"));
		if (!LookAction)
		{
			LookAction = NewObject<UInputAction>(this, TEXT("Runtime_IA_Look"));
			LookAction->ValueType = EInputActionValueType::Axis2D;
		}
	}
	if (!JumpAction)
	{
		JumpAction = LoadObject<UInputAction>(nullptr, TEXT("/Game/Input/IA_Jump.IA_Jump"));
		if (!JumpAction)
		{
			JumpAction = NewObject<UInputAction>(this, TEXT("Runtime_IA_Jump"));
			JumpAction->ValueType = EInputActionValueType::Boolean;
		}
	}
	if (!AttackAction)
	{
		AttackAction = LoadObject<UInputAction>(nullptr, TEXT("/Game/Input/IA_BasicAttack.IA_BasicAttack"));
		if (!AttackAction)
		{
			AttackAction = NewObject<UInputAction>(this, TEXT("Runtime_IA_BasicAttack"));
			AttackAction->ValueType = EInputActionValueType::Boolean;
		}
	}
	if (!RestartAction)
	{
		RestartAction = LoadObject<UInputAction>(nullptr, TEXT("/Game/Input/IA_Restart.IA_Restart"));
		if (!RestartAction)
		{
			RestartAction = NewObject<UInputAction>(this, TEXT("Runtime_IA_Restart"));
			RestartAction->ValueType = EInputActionValueType::Boolean;
		}
	}

	if (!DefaultMappingContext)
	{
		DefaultMappingContext = LoadObject<UInputMappingContext>(nullptr, TEXT("/Game/Input/IMC_Demo01.IMC_Demo01"));
		if (!DefaultMappingContext)
		{
			DefaultMappingContext = NewObject<UInputMappingContext>(this, TEXT("Runtime_IMC_Demo01"));

			// WASD Movement
			{
				FEnhancedActionKeyMapping& MapW = DefaultMappingContext->MapKey(MoveAction, EKeys::W);
				UInputModifierSwizzleAxis* SwizzleW = NewObject<UInputModifierSwizzleAxis>(DefaultMappingContext);
				SwizzleW->Order = EInputAxisSwizzle::YXZ;
				MapW.Modifiers.Add(SwizzleW);

				FEnhancedActionKeyMapping& MapS = DefaultMappingContext->MapKey(MoveAction, EKeys::S);
				UInputModifierSwizzleAxis* SwizzleS = NewObject<UInputModifierSwizzleAxis>(DefaultMappingContext);
				SwizzleS->Order = EInputAxisSwizzle::YXZ;
				UInputModifierNegate* NegateS = NewObject<UInputModifierNegate>(DefaultMappingContext);
				MapS.Modifiers.Add(SwizzleS);
				MapS.Modifiers.Add(NegateS);

				DefaultMappingContext->MapKey(MoveAction, EKeys::D);

				FEnhancedActionKeyMapping& MapA = DefaultMappingContext->MapKey(MoveAction, EKeys::A);
				UInputModifierNegate* NegateA = NewObject<UInputModifierNegate>(DefaultMappingContext);
				MapA.Modifiers.Add(NegateA);
			}

			// Mouse Look
			{
				FEnhancedActionKeyMapping& MapLook = DefaultMappingContext->MapKey(LookAction, EKeys::Mouse2D);
				UInputModifierNegate* NegateY = NewObject<UInputModifierNegate>(DefaultMappingContext);
				NegateY->bX = false;
				NegateY->bY = true;
				NegateY->bZ = false;
				MapLook.Modifiers.Add(NegateY);
			}

			DefaultMappingContext->MapKey(JumpAction, EKeys::SpaceBar);
			DefaultMappingContext->MapKey(AttackAction, EKeys::LeftMouseButton);
			DefaultMappingContext->MapKey(AttackAction, EKeys::J);
			DefaultMappingContext->MapKey(RestartAction, EKeys::R);
		}
	}
}

void ABasicCombatPlayerCharacter::BeginPlay()
{
	Super::BeginPlay();
	EnsureInputAssets();

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		{
			if (DefaultMappingContext)
			{
				Subsystem->AddMappingContext(DefaultMappingContext, 0);
			}
		}
	}
}

void ABasicCombatPlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	EnsureInputAssets();

	if (UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		EnhancedInput->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ABasicCombatPlayerCharacter::Input_Move);
		EnhancedInput->BindAction(LookAction, ETriggerEvent::Triggered, this, &ABasicCombatPlayerCharacter::Input_Look);
		EnhancedInput->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
		EnhancedInput->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
		EnhancedInput->BindAction(AttackAction, ETriggerEvent::Started, this, &ABasicCombatPlayerCharacter::Input_Attack);
		EnhancedInput->BindAction(RestartAction, ETriggerEvent::Started, this, &ABasicCombatPlayerCharacter::Input_Restart);
	}
}

void ABasicCombatPlayerCharacter::Input_Move(const FInputActionValue& Value)
{
	if (IsDead() || !Controller)
	{
		return;
	}

	const FVector2D MovementVector = Value.Get<FVector2D>();
	const FRotator YawRotation(0.f, Controller->GetControlRotation().Yaw, 0.f);
	const FVector ForwardDir = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
	const FVector RightDir = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

	AddMovementInput(ForwardDir, MovementVector.Y);
	AddMovementInput(RightDir, MovementVector.X);
}

void ABasicCombatPlayerCharacter::Input_Look(const FInputActionValue& Value)
{
	const FVector2D LookVector = Value.Get<FVector2D>();
	if (Controller)
	{
		AddControllerYawInput(LookVector.X);
		AddControllerPitchInput(LookVector.Y);
	}
}

void ABasicCombatPlayerCharacter::Input_Attack()
{
	TryActivateMeleeAttack();
}

void ABasicCombatPlayerCharacter::Input_Restart()
{
	if (UWorld* World = GetWorld())
	{
		if (ABasicCombatGameMode* GM = World->GetAuthGameMode<ABasicCombatGameMode>())
		{
			GM->RestartCombat();
		}
	}
}
