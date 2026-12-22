#include "Core/AdvancedGameInstance.h"
#include "Demo08_AdvancedGameplay.h"
#include "Kismet/GameplayStatics.h"

void UAdvancedGameInstance::Init()
{
	Super::Init();
	// Load saved progress if a save file already exists on disk
	if (UGameplayStatics::DoesSaveGameExist(SaveSlotName, 0))
	{
		LoadProgress();
	}
}

bool UAdvancedGameInstance::SpendGold(int32 Cost)
{
	if (Cost < 0 || Gold < Cost) { return false; }
	Gold -= Cost;
	return true;
}

bool UAdvancedGameInstance::UpgradeWeaponAtForge(int32& OutGoldCost, bool& bUsedCrystal)
{
	bUsedCrystal = false;
	if (ForgeUpgradeLevel >= 3) { OutGoldCost = 0; return false; }

	// If player found a hidden Forge Crystal in Elderbrook Valley, forging is discounted!
	OutGoldCost = (ForgeCrystals > 0) ? 25 : (50 + ForgeUpgradeLevel * 25);
	if (!SpendGold(OutGoldCost)) { return false; }
	if (ForgeCrystals > 0)
	{
		--ForgeCrystals;
		bUsedCrystal = true;
	}
	++ForgeUpgradeLevel;
	return true;
}

FString UAdvancedGameInstance::GetActiveQuestSummary() const
{
	if (bBossDefeated)
	{
		return TEXT("CHAMPION OF ELDERBROOK: Archon defeated! Explore freely or rematch at the Citadel.");
	}
	if (!bQuestTalkedToInnkeeper)
	{
		return TEXT("[Main] Visit Innkeeper Aldric at The Golden Griffin Tavern (West Square)");
	}
	if (!bQuestCastleRoadAccepted)
	{
		return TEXT("[Main] Speak with Captain Rowan at Crystal Stone Bridge (North of Square)");
	}
	if (SentinelsDefeated < 3)
	{
		return FString::Printf(TEXT("[Main] Clear Castle Road Sentinels (%d/3) & Upgrade at Ironheart Forge"), SentinelsDefeated);
	}
	return TEXT("[Main] Enter the Hilltop Citadel Gate Portal to challenge Archon of the Elements!");
}

bool UAdvancedGameInstance::SaveProgress(const FString& CurrentMap)
{
	UAdvancedSaveGame* SaveObj = Cast<UAdvancedSaveGame>(UGameplayStatics::CreateSaveGameObject(UAdvancedSaveGame::StaticClass()));
	if (!SaveObj) { return false; }

	SaveObj->Gold = Gold;
	SaveObj->HealthPotions = HealthPotions;
	SaveObj->ManaElixirs = ManaElixirs;
	SaveObj->ForgeUpgradeLevel = ForgeUpgradeLevel;
	SaveObj->ForgeCrystals = ForgeCrystals;
	SaveObj->bHasTavernFeastBuff = bHasTavernFeastBuff;
	SaveObj->bQuestTalkedToInnkeeper = bQuestTalkedToInnkeeper;
	SaveObj->bQuestCastleRoadAccepted = bQuestCastleRoadAccepted;
	SaveObj->bQuestCastleRoadRewarded = bQuestCastleRoadRewarded;
	SaveObj->SentinelsDefeated = SentinelsDefeated;
	SaveObj->bBossDefeated = bBossDefeated;
	SaveObj->OpenedChestIds = OpenedChestIds;
	if (!CurrentMap.IsEmpty()) { LastMapName = CurrentMap; }
	SaveObj->LastMapName = LastMapName;

	const bool bOK = UGameplayStatics::SaveGameToSlot(SaveObj, SaveSlotName, 0);
	UE_LOG(LogDemo08GAS, Log, TEXT("[SaveGame] SaveProgress=%s | Gold=%d ForgeLv=%d Sentinels=%d BossDefeated=%d"),
		bOK ? TEXT("OK") : TEXT("FAIL"), Gold, ForgeUpgradeLevel, SentinelsDefeated, bBossDefeated ? 1 : 0);
	return bOK;
}

bool UAdvancedGameInstance::LoadProgress()
{
	UAdvancedSaveGame* Loaded = Cast<UAdvancedSaveGame>(UGameplayStatics::LoadGameFromSlot(SaveSlotName, 0));
	if (!Loaded) { return false; }

	Gold = Loaded->Gold;
	HealthPotions = Loaded->HealthPotions;
	ManaElixirs = Loaded->ManaElixirs;
	ForgeUpgradeLevel = Loaded->ForgeUpgradeLevel;
	ForgeCrystals = Loaded->ForgeCrystals;
	bHasTavernFeastBuff = Loaded->bHasTavernFeastBuff;
	bQuestTalkedToInnkeeper = Loaded->bQuestTalkedToInnkeeper;
	bQuestCastleRoadAccepted = Loaded->bQuestCastleRoadAccepted;
	bQuestCastleRoadRewarded = Loaded->bQuestCastleRoadRewarded;
	SentinelsDefeated = Loaded->SentinelsDefeated;
	bBossDefeated = Loaded->bBossDefeated;
	OpenedChestIds = Loaded->OpenedChestIds;
	LastMapName = Loaded->LastMapName;

	UE_LOG(LogDemo08GAS, Log, TEXT("[SaveGame] Loaded progress | Gold=%d ForgeLv=%d Chests=%d"),
		Gold, ForgeUpgradeLevel, OpenedChestIds.Num());
	return true;
}

void UAdvancedGameInstance::ResetProgress()
{
	Gold = 60;
	HealthPotions = 2;
	ManaElixirs = 2;
	ForgeUpgradeLevel = 0;
	ForgeCrystals = 0;
	bHasTavernFeastBuff = false;
	bQuestTalkedToInnkeeper = false;
	bQuestCastleRoadAccepted = false;
	bQuestCastleRoadRewarded = false;
	SentinelsDefeated = 0;
	bBossDefeated = false;
	OpenedChestIds.Empty();
	LastMapName = TEXT("Map_ElderbrookVillage");
}
