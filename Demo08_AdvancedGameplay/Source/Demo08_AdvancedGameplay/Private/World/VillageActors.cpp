#include "World/VillageActors.h"
#include "Characters/AdvancedPlayerCharacter.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/AdvancedGameInstance.h"
#include "Core/AdvancedGameMode.h"
#include "Demo08_AdvancedGameplay.h"
#include "Engine/StaticMesh.h"
#include "GAS/CombatGASComponent.h"
#include "GAS/Effects/Demo08Effects.h"
#include "Kismet/GameplayStatics.h"

// ============================================================================
// AVillageNPCActor
// ============================================================================

AVillageNPCActor::AVillageNPCActor()
{
	PrimaryActorTick.bCanEverTick = false;

	NPCMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("NPCMesh"));
	RootComponent = NPCMesh;
	NPCMesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));

	InteractSphere = CreateDefaultSubobject<USphereComponent>(TEXT("InteractSphere"));
	InteractSphere->SetupAttachment(RootComponent);
	InteractSphere->InitSphereRadius(240.f);
	InteractSphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AVillageNPCActor::BeginPlay()
{
	Super::BeginPlay();
	if (!NPCMesh->GetStaticMesh())
	{
		if (UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/MedievalVillage/Meshes/SM_VillagerNPC.SM_VillagerNPC")))
		{
			NPCMesh->SetStaticMesh(Mesh);
		}
		else if (UStaticMesh* Fallback = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder")))
		{
			NPCMesh->SetStaticMesh(Fallback);
		}
	}
}

FString AVillageNPCActor::GetInteractPrompt() const
{
	return FString::Printf(TEXT("[F] Speak with %s (%s)"), *NPCName, *NPCTitle);
}

void AVillageNPCActor::Interact(AAdvancedPlayerCharacter* Interactor)
{
	if (!Interactor) { return; }
	if (UAdvancedGameInstance* GI = Cast<UAdvancedGameInstance>(GetGameInstance()))
	{
		if (NPCRole == EVillageNPCRole::Innkeeper)
		{
			GI->MarkTalkedToInnkeeper();
		}
		else if (NPCRole == EVillageNPCRole::GuardCaptain)
		{
			GI->AcceptCastleRoadQuest();
		}
	}
	Interactor->OpenNPCDialogue(this);
}

FNPCDialogueView AVillageNPCActor::BuildDialogueView(AAdvancedPlayerCharacter* Player) const
{
	FNPCDialogueView View;
	View.SpeakerName = NPCName;
	View.RoleTitle = NPCTitle;
	const UAdvancedGameInstance* GI = Cast<UAdvancedGameInstance>(GetGameInstance());
	const int32 Gold = GI ? GI->GetGold() : 0;

	switch (NPCRole)
	{
	case EVillageNPCRole::Innkeeper:
		View.GreetingLine = TEXT("Welcome to The Golden Griffin! The Archon atop the Citadel shifts elements: Phase 1 weak to FIRE, Phase 2 ICE, Phase 3 LIGHTNING.");
		View.Option1Label = (GI && GI->HasTavernFeastBuff())
			? TEXT("[1] Rest & Refill Vitality (Tavern Feast Active — Free)")
			: TEXT("[1] Order Tavern Feast (+30 MaxHP & +6 ATK GAS Buff — 20 Gold)");
		View.Option2Label = TEXT("[2] Save Adventure Progress at Inn (Free)");
		break;

	case EVillageNPCRole::Blacksmith:
	{
		const int32 Tier = GI ? GI->GetForgeUpgradeLevel() : 0;
		const int32 Crystals = GI ? GI->GetForgeCrystals() : 0;
		const int32 NextCost = (Crystals > 0) ? 25 : (50 + Tier * 25);
		View.GreetingLine = FString::Printf(
			TEXT("Ironheart Forge burns hot! Bring me hidden Forge Crystals from the valley to temper your Runeblade. (Current Tier: +%d | Crystals: %d)"),
			Tier, Crystals);
		View.Option1Label = (Tier >= 3)
			? TEXT("[1] Runeblade Max Masterwork Reached (+24 ATK / +18 Armor)")
			: FString::Printf(TEXT("[1] Temper Runeblade (+8 ATK, +6 Armor Permanent GAS — %d Gold%s)"), NextCost, Crystals > 0 ? TEXT(" + 1 Crystal") : TEXT(""));
		View.Option2Label = TEXT("[2] Ask about Hidden Forge Crystals in Elderbrook");
		break;
	}

	case EVillageNPCRole::Merchant:
		View.GreetingLine = FString::Printf(TEXT("Finest alchemical brews in the valley! Press [H] for Health Draught or [G] for Mana Elixir in combat. (Your Gold: %d)"), Gold);
		View.Option1Label = TEXT("[1] Buy Health Draught (+60 HP GAS Heal — 25 Gold)");
		View.Option2Label = TEXT("[2] Buy Mana Elixir (+50 Mana GAS Restore — 20 Gold)");
		break;

	case EVillageNPCRole::GuardCaptain:
	{
		const int32 Kills = GI ? GI->GetSentinelsDefeated() : 0;
		const bool bRewarded = GI && GI->IsCastleRoadQuestRewarded();
		View.GreetingLine = (Kills >= 3)
			? TEXT("Fine bladework, Spellblade! The Castle Road is clear. Ascend to the Hilltop Citadel Gate and vanquish the Archon!")
			: FString::Printf(TEXT("Corrupted Sentinels block the Castle Road north of this bridge (%d/3 defeated). Clear them for a 100 Gold bounty!"), Kills);
		View.Option1Label = (Kills >= 3 && !bRewarded)
			? TEXT("[1] Claim Castle Road Bounty (+100 Gold & Auto-Save)")
			: TEXT("[1] Fast-Escort to Hilltop Citadel Gate (Boss Sanctum)");
		View.Option2Label = TEXT("[2] Review Valley Defense Situation");
		break;
	}
	}
	return View;
}

FString AVillageNPCActor::ExecuteDialogueOption(AAdvancedPlayerCharacter* Player, int32 OptionIndex)
{
	if (!Player) { return TEXT(""); }
	UAdvancedGameInstance* GI = Cast<UAdvancedGameInstance>(GetGameInstance());
	UCombatGASComponent* ASC = Player->GetCombatASC();

	switch (NPCRole)
	{
	case EVillageNPCRole::Innkeeper:
		if (OptionIndex == 1)
		{
			if (GI && !GI->HasTavernFeastBuff())
			{
				if (!GI->SpendGold(20)) { return TEXT("Not enough Gold (need 20 Gold). Explore chests or clear Sentinels!"); }
				GI->SetTavernFeastBuff(true);
			}
			Player->ApplyPersistentVillageBuffs();
			if (ASC)
			{
				ASC->ApplyGameplayEffectSpecToSelf(*ASC->MakeOutgoingSpec(UGE_HealthPotion::StaticClass(), 1.f, ASC->MakeEffectContext()).Data.Get());
			}
			Player->PushCombatLog(TEXT("[TAVERN] Enjoyed Tavern Feast! (+30 MaxHP & +6 ATK GAS Buff active)"));
			return TEXT("Hearty stew & mulled cider served! Tavern Feast GAS Buff is now active.");
		}
		if (OptionIndex == 2 && GI)
		{
			GI->SaveProgress(UGameplayStatics::GetCurrentLevelName(GetWorld(), true));
			Player->PushCombatLog(TEXT("[SAVE] Adventure progress saved at The Golden Griffin Inn."));
			return TEXT("Your tale has been inscribed in the Inn Ledger (Game Saved!).");
		}
		break;

	case EVillageNPCRole::Blacksmith:
		if (OptionIndex == 1 && GI)
		{
			int32 Cost = 0;
			bool bCrystal = false;
			if (!GI->UpgradeWeaponAtForge(Cost, bCrystal))
			{
				return (GI->GetForgeUpgradeLevel() >= 3)
					? TEXT("Your Runeblade is already at Masterwork Tier +3!")
					: FString::Printf(TEXT("Need %d Gold to temper your blade!"), Cost);
			}
			Player->ApplyPersistentVillageBuffs();
			GI->SaveProgress(UGameplayStatics::GetCurrentLevelName(GetWorld(), true));
			const FString Msg = FString::Printf(TEXT("Runeblade tempered to Tier +%d! (+8 ATK, +6 Armor permanent GAS upgrade)"), GI->GetForgeUpgradeLevel());
			Player->PushCombatLog(FString::Printf(TEXT("[FORGE] %s"), *Msg));
			return Msg;
		}
		if (OptionIndex == 2)
		{
			return TEXT("Look beneath Crystal Stone Bridge, behind my Forge, in the Pine Forest grove, and near the Citadel ramparts!");
		}
		break;

	case EVillageNPCRole::Merchant:
		if (OptionIndex == 1 && GI)
		{
			if (!GI->SpendGold(25)) { return TEXT("You need 25 Gold for a Health Draught."); }
			GI->AddHealthPotions(1);
			Player->PushCombatLog(FString::Printf(TEXT("[MARKET] Purchased Health Draught (Owned: %d)"), GI->GetHealthPotions()));
			return FString::Printf(TEXT("Bought 1 Health Draught! Press [H] anytime to drink (Owned: %d)."), GI->GetHealthPotions());
		}
		if (OptionIndex == 2 && GI)
		{
			if (!GI->SpendGold(20)) { return TEXT("You need 20 Gold for a Mana Elixir."); }
			GI->AddManaElixirs(1);
			Player->PushCombatLog(FString::Printf(TEXT("[MARKET] Purchased Mana Elixir (Owned: %d)"), GI->GetManaElixirs()));
			return FString::Printf(TEXT("Bought 1 Mana Elixir! Press [G] anytime to drink (Owned: %d)."), GI->GetManaElixirs());
		}
		break;

	case EVillageNPCRole::GuardCaptain:
		if (OptionIndex == 1 && GI)
		{
			if (GI->GetSentinelsDefeated() >= 3 && !GI->IsCastleRoadQuestRewarded())
			{
				GI->MarkCastleRoadQuestRewarded();
				GI->AddGold(100);
				GI->SaveProgress(UGameplayStatics::GetCurrentLevelName(GetWorld(), true));
				Player->PushCombatLog(TEXT("[QUEST COMPLETE] Castle Road Cleared! Earned +100 Gold bounty!"));
				return TEXT("Bounty paid: +100 Gold! Press [1] again or hike up Castle Road to enter the Boss Sanctum.");
			}
			GI->SaveProgress(TEXT("Map_Demo08"));
			UGameplayStatics::OpenLevel(GetWorld(), FName(TEXT("/Game/Maps/Map_Demo08")));
			return TEXT("Marching to the Hilltop Citadel Boss Sanctum...");
		}
		if (OptionIndex == 2)
		{
			return TEXT("Follow the winding road north past the bridge, defeat the 3 Corrupted Sentinels, and step through the Citadel Gate.");
		}
		break;
	}
	return TEXT("");
}

// ============================================================================
// AVillageTreasureChest
// ============================================================================

AVillageTreasureChest::AVillageTreasureChest()
{
	PrimaryActorTick.bCanEverTick = false;

	ChestMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ChestMesh"));
	RootComponent = ChestMesh;
	ChestMesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));

	LootGlow = CreateDefaultSubobject<UPointLightComponent>(TEXT("LootGlow"));
	LootGlow->SetupAttachment(RootComponent);
	LootGlow->SetRelativeLocation(FVector(0.f, 0.f, 95.f));
	LootGlow->SetLightColor(FLinearColor(1.f, 0.78f, 0.25f));
	LootGlow->SetIntensity(1400.f);
	LootGlow->SetAttenuationRadius(340.f);
	LootGlow->SetCastShadows(false);
}

void AVillageTreasureChest::BeginPlay()
{
	Super::BeginPlay();
	if (!ChestMesh->GetStaticMesh())
	{
		if (UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/MedievalVillage/Meshes/SM_TreasureChest.SM_TreasureChest")))
		{
			ChestMesh->SetStaticMesh(Mesh);
		}
	}
	if (UAdvancedGameInstance* GI = Cast<UAdvancedGameInstance>(GetGameInstance()))
	{
		if (GI->IsChestOpened(ChestId))
		{
			bOpened = true;
			LootGlow->SetIntensity(0.f);
		}
	}
}

FString AVillageTreasureChest::GetInteractPrompt() const
{
	return bOpened
		? FString::Printf(TEXT("%s (Already Looted)"), *ChestLocationName)
		: FString::Printf(TEXT("[F] Open %s"), *ChestLocationName);
}

void AVillageTreasureChest::Interact(AAdvancedPlayerCharacter* Interactor)
{
	if (bOpened || !Interactor) { return; }
	bOpened = true;
	LootGlow->SetIntensity(0.f);

	if (UAdvancedGameInstance* GI = Cast<UAdvancedGameInstance>(GetGameInstance()))
	{
		GI->MarkChestOpened(ChestId);
		GI->AddGold(GoldReward);
		GI->AddHealthPotions(1);
		if (bContainsForgeCrystal) { GI->AddForgeCrystals(1); }
		GI->SaveProgress(UGameplayStatics::GetCurrentLevelName(GetWorld(), true));
	}

	Interactor->PushCombatLog(FString::Printf(
		TEXT("[TREASURE] Looted %s: +%d Gold, +1 Health Draught%s!"),
		*ChestLocationName, GoldReward, bContainsForgeCrystal ? TEXT(", +1 Forge Crystal") : TEXT("")));
}

// ============================================================================
// ALevelPortalActor
// ============================================================================

ALevelPortalActor::ALevelPortalActor()
{
	PrimaryActorTick.bCanEverTick = false;

	PortalMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PortalMesh"));
	RootComponent = PortalMesh;
	PortalMesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));

	PortalLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("PortalLight"));
	PortalLight->SetupAttachment(RootComponent);
	PortalLight->SetRelativeLocation(FVector(0.f, 0.f, 220.f));
	PortalLight->SetLightColor(FLinearColor(0.35f, 0.72f, 1.f));
	PortalLight->SetIntensity(4500.f);
	PortalLight->SetAttenuationRadius(900.f);
	PortalLight->SetCastShadows(false);
}

void ALevelPortalActor::BeginPlay()
{
	Super::BeginPlay();
	if (!PortalMesh->GetStaticMesh())
	{
		if (UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/MedievalVillage/Meshes/SM_PortalArch.SM_PortalArch")))
		{
			PortalMesh->SetStaticMesh(Mesh);
		}
	}
}

FString ALevelPortalActor::GetInteractPrompt() const
{
	return FString::Printf(TEXT("[F] %s"), *PortalTitle);
}

void ALevelPortalActor::Interact(AAdvancedPlayerCharacter* Interactor)
{
	if (!GetWorld()) { return; }
	if (UAdvancedGameInstance* GI = Cast<UAdvancedGameInstance>(GetGameInstance()))
	{
		GI->SaveProgress(TargetMapName.ToString());
	}
	UE_LOG(LogDemo08GAS, Log, TEXT("[Portal] Traveling to %s"), *TargetMapName.ToString());
	UGameplayStatics::OpenLevel(GetWorld(), TargetMapName);
}

// ============================================================================
// AVillageHISMClusterActor
// ============================================================================

AVillageHISMClusterActor::AVillageHISMClusterActor()
{
	PrimaryActorTick.bCanEverTick = false;
	HISMComponent = CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(TEXT("HISMComponent"));
	RootComponent = HISMComponent;
	HISMComponent->SetMobility(EComponentMobility::Static);
	HISMComponent->SetCullDistances(0, 26000);
}
