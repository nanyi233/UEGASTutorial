#include "Characters/AdvancedPlayerCharacter.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/AdvancedGameInstance.h"
#include "Core/AdvancedGameMode.h"
#include "Core/Demo08GameplayTags.h"
#include "Engine/LocalPlayer.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "GAS/CombatGASComponent.h"
#include "GAS/Effects/Demo08Effects.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Interaction/InteractableInterface.h"
#include "Kismet/GameplayStatics.h"
#include "World/VillageActors.h"

AAdvancedPlayerCharacter::AAdvancedPlayerCharacter()
{
	TeamId = 0;
	CharacterDisplayName = TEXT("Spellblade");
	BaseBodyColor = FLinearColor(0.15f, 0.58f, 0.98f, 1.f);
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->MaxWalkSpeed = 580.f;

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 540.f;
	CameraBoom->SocketOffset = FVector(0.f, 0.f, 130.f);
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
	ApplyPersistentVillageBuffs();
}

void AAdvancedPlayerCharacter::ApplyPersistentVillageBuffs()
{
	if (!AbilitySystemComponent) { return; }
	const UAdvancedGameInstance* GI = Cast<UAdvancedGameInstance>(GetGameInstance());
	if (!GI) { return; }

	// Apply any newly tempered Blacksmith Forge upgrade tiers as permanent GAS GameplayEffects!
	while (AppliedForgeTiers < GI->GetForgeUpgradeLevel())
	{
		FGameplayEffectSpecHandle Spec = AbilitySystemComponent->MakeOutgoingSpec(UGE_BlacksmithUpgrade::StaticClass(), 1.f, AbilitySystemComponent->MakeEffectContext());
		if (Spec.IsValid()) { AbilitySystemComponent->ApplyGameplayEffectSpecToSelf(*Spec.Data.Get()); }
		++AppliedForgeTiers;
	}

	// Apply Tavern Feast GAS Buff if active
	if (GI->HasTavernFeastBuff() && !bAppliedTavernBuff)
	{
		FGameplayEffectSpecHandle Spec = AbilitySystemComponent->MakeOutgoingSpec(UGE_TavernFeastBuff::StaticClass(), 1.f, AbilitySystemComponent->MakeEffectContext());
		if (Spec.IsValid()) { AbilitySystemComponent->ApplyGameplayEffectSpecToSelf(*Spec.Data.Get()); }
		bAppliedTavernBuff = true;
	}
}

AActor* AAdvancedPlayerCharacter::FindNearestInteractable() const
{
	if (!GetWorld()) { return nullptr; }
	AActor* Best = nullptr;
	float BestDistSq = 360.f * 360.f;
	const FVector MyLoc = GetActorLocation();

	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		AActor* Candidate = *It;
		if (!Candidate || Candidate == this || !Candidate->Implements<UInteractableInterface>()) { continue; }
		const float DistSq = FVector::DistSquared(MyLoc, Candidate->GetActorLocation());
		if (DistSq < BestDistSq)
		{
			BestDistSq = DistSq;
			Best = Candidate;
		}
	}
	return Best;
}

void AAdvancedPlayerCharacter::OpenNPCDialogue(AVillageNPCActor* NPC)
{
	ActiveDialogueNPC = NPC;
	DialogueFeedback.Empty();
}

void AAdvancedPlayerCharacter::CloseNPCDialogue()
{
	ActiveDialogueNPC.Reset();
	DialogueFeedback.Empty();
}

bool AAdvancedPlayerCharacter::UseHealthPotion()
{
	UAdvancedGameInstance* GI = Cast<UAdvancedGameInstance>(GetGameInstance());
	if (!GI || GI->GetHealthPotions() <= 0 || !AbilitySystemComponent || IsDead()) { return false; }
	GI->AddHealthPotions(-1);
	AbilitySystemComponent->ApplyGameplayEffectSpecToSelf(*AbilitySystemComponent->MakeOutgoingSpec(UGE_HealthPotion::StaticClass(), 1.f, AbilitySystemComponent->MakeEffectContext()).Data.Get());
	PushCombatLog(FString::Printf(TEXT("[POTION] Drank Health Draught (+60 HP GAS Heal) | Left: %d"), GI->GetHealthPotions()));
	return true;
}

bool AAdvancedPlayerCharacter::UseManaElixir()
{
	UAdvancedGameInstance* GI = Cast<UAdvancedGameInstance>(GetGameInstance());
	if (!GI || GI->GetManaElixirs() <= 0 || !AbilitySystemComponent || IsDead()) { return false; }
	GI->AddManaElixirs(-1);
	AbilitySystemComponent->ApplyGameplayEffectSpecToSelf(*AbilitySystemComponent->MakeOutgoingSpec(UGE_ManaElixir::StaticClass(), 1.f, AbilitySystemComponent->MakeEffectContext()).Data.Get());
	PushCombatLog(FString::Printf(TEXT("[ELIXIR] Drank Mana Elixir (+50 Mana GAS Restore) | Left: %d"), GI->GetManaElixirs()));
	return true;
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
	LoadOrMake(IA_Interact, TEXT("/Game/Input/IA_Interact.IA_Interact"), TEXT("RT_Interact"), EInputActionValueType::Boolean);
	LoadOrMake(IA_HealthPotion, TEXT("/Game/Input/IA_HealthPotion.IA_HealthPotion"), TEXT("RT_HPot"), EInputActionValueType::Boolean);
	LoadOrMake(IA_ManaElixir, TEXT("/Game/Input/IA_ManaElixir.IA_ManaElixir"), TEXT("RT_MPot"), EInputActionValueType::Boolean);
	LoadOrMake(IA_QuickSave, TEXT("/Game/Input/IA_QuickSave.IA_QuickSave"), TEXT("RT_Save"), EInputActionValueType::Boolean);
	LoadOrMake(IA_CloseDialogue, TEXT("/Game/Input/IA_CloseDialogue.IA_CloseDialogue"), TEXT("RT_CloseDlg"), EInputActionValueType::Boolean);

	if (!DefaultIMC)
	{
		DefaultIMC = NewObject<UInputMappingContext>(this, TEXT("RT_IMC_Demo08_Village"));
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
		DefaultIMC->MapKey(IA_Interact, EKeys::F);
		DefaultIMC->MapKey(IA_HealthPotion, EKeys::H);
		DefaultIMC->MapKey(IA_ManaElixir, EKeys::G);
		DefaultIMC->MapKey(IA_QuickSave, EKeys::F5);
		DefaultIMC->MapKey(IA_CloseDialogue, EKeys::Escape);
		DefaultIMC->MapKey(IA_CloseDialogue, EKeys::X);
	}
}

void AAdvancedPlayerCharacter::BeginPlay()
{
	// Upgrade visual silhouette BEFORE Super::BeginPlay() so Base does not overwrite custom armor materials!
	if (UStaticMesh* HeroMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/MedievalVillage/Meshes/SM_HeroSpellblade.SM_HeroSpellblade")))
	{
		BodyMesh->SetStaticMesh(HeroMesh);
		BodyMesh->SetRelativeLocation(FVector(0.f, 0.f, -92.f));
		BodyMesh->SetRelativeRotation(FRotator(0.f, 90.f, 0.f));
		BodyMesh->SetRelativeScale3D(FVector(1.0f));
		HeadMesh->SetVisibility(false);
	}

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
		EIC->BindAction(IA_Interact, ETriggerEvent::Started, this, &AAdvancedPlayerCharacter::Input_Interact);
		EIC->BindAction(IA_HealthPotion, ETriggerEvent::Started, this, &AAdvancedPlayerCharacter::Input_HealthPotion);
		EIC->BindAction(IA_ManaElixir, ETriggerEvent::Started, this, &AAdvancedPlayerCharacter::Input_ManaElixir);
		EIC->BindAction(IA_QuickSave, ETriggerEvent::Started, this, &AAdvancedPlayerCharacter::Input_QuickSave);
		EIC->BindAction(IA_CloseDialogue, ETriggerEvent::Started, this, &AAdvancedPlayerCharacter::Input_CloseDialogue);
	}
}

void AAdvancedPlayerCharacter::Input_Move(const FInputActionValue& Value)
{
	if (IsDead() || !Controller) { return; }
	if (ActiveDialogueNPC.IsValid() && FVector::DistSquared(GetActorLocation(), ActiveDialogueNPC->GetActorLocation()) > 450.f * 450.f)
	{
		CloseNPCDialogue();
	}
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

void AAdvancedPlayerCharacter::Input_LightCombo()
{
	if (ActiveDialogueNPC.IsValid())
	{
		DialogueFeedback = ActiveDialogueNPC->ExecuteDialogueOption(this, 1);
		return;
	}
	if (AbilitySystemComponent) { AbilitySystemComponent->AbilityInputTagPressed(Demo08Tags::InputTag_Adv_LightCombo); }
}

void AAdvancedPlayerCharacter::Input_FireBurst()
{
	if (ActiveDialogueNPC.IsValid())
	{
		DialogueFeedback = ActiveDialogueNPC->ExecuteDialogueOption(this, 2);
		return;
	}
	if (AbilitySystemComponent) { AbilitySystemComponent->AbilityInputTagPressed(Demo08Tags::InputTag_Adv_FireBurst); }
}

void AAdvancedPlayerCharacter::Input_FrostWave() { if (AbilitySystemComponent) { AbilitySystemComponent->AbilityInputTagPressed(Demo08Tags::InputTag_Adv_FrostWave); } }
void AAdvancedPlayerCharacter::Input_StormStrike() { if (AbilitySystemComponent) { AbilitySystemComponent->AbilityInputTagPressed(Demo08Tags::InputTag_Adv_StormStrike); } }
void AAdvancedPlayerCharacter::Input_DodgeShield() { if (AbilitySystemComponent) { AbilitySystemComponent->AbilityInputTagPressed(Demo08Tags::InputTag_Adv_DodgeShield); } }

void AAdvancedPlayerCharacter::Input_Restart()
{
	if (AAdvancedGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<AAdvancedGameMode>() : nullptr) { GM->RestartCombat(); }
}

void AAdvancedPlayerCharacter::Input_Interact()
{
	if (ActiveDialogueNPC.IsValid())
	{
		CloseNPCDialogue();
		return;
	}
	if (AActor* Target = FindNearestInteractable())
	{
		if (IInteractableInterface* Interactable = Cast<IInteractableInterface>(Target))
		{
			Interactable->Interact(this);
		}
	}
}

void AAdvancedPlayerCharacter::Input_HealthPotion() { UseHealthPotion(); }
void AAdvancedPlayerCharacter::Input_ManaElixir() { UseManaElixir(); }
void AAdvancedPlayerCharacter::Input_QuickSave()
{
	if (UAdvancedGameInstance* GI = Cast<UAdvancedGameInstance>(GetGameInstance()))
	{
		if (GI->SaveProgress(UGameplayStatics::GetCurrentLevelName(GetWorld(), true)))
		{
			PushCombatLog(TEXT("[QUICK SAVE] Game progress saved to disk!"));
		}
	}
}
void AAdvancedPlayerCharacter::Input_CloseDialogue() { CloseNPCDialogue(); }
