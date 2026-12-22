#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "GameFramework/SaveGame.h"
#include "AdvancedGameInstance.generated.h"

UCLASS()
class DEMO08_ADVANCEDGAMEPLAY_API UAdvancedSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY(VisibleAnywhere, Category = "Save") int32 Gold = 60;
	UPROPERTY(VisibleAnywhere, Category = "Save") int32 HealthPotions = 2;
	UPROPERTY(VisibleAnywhere, Category = "Save") int32 ManaElixirs = 2;
	UPROPERTY(VisibleAnywhere, Category = "Save") int32 ForgeUpgradeLevel = 0;
	UPROPERTY(VisibleAnywhere, Category = "Save") int32 ForgeCrystals = 0;
	UPROPERTY(VisibleAnywhere, Category = "Save") bool bHasTavernFeastBuff = false;
	UPROPERTY(VisibleAnywhere, Category = "Save") bool bQuestTalkedToInnkeeper = false;
	UPROPERTY(VisibleAnywhere, Category = "Save") bool bQuestCastleRoadAccepted = false;
	UPROPERTY(VisibleAnywhere, Category = "Save") bool bQuestCastleRoadRewarded = false;
	UPROPERTY(VisibleAnywhere, Category = "Save") int32 SentinelsDefeated = 0;
	UPROPERTY(VisibleAnywhere, Category = "Save") bool bBossDefeated = false;
	UPROPERTY(VisibleAnywhere, Category = "Save") TArray<FName> OpenedChestIds;
	UPROPERTY(VisibleAnywhere, Category = "Save") FString LastMapName = TEXT("Map_ElderbrookVillage");
};

/**
 * Cross-Level RPG Progression & Save Hub:
 * Persists Gold, Potions, Blacksmith Forge GAS Upgrades, Tavern Buff, Quests & Chests
 * seamlessly when traveling between Elderbrook Village and the Boss Sanctum (Map_Demo08).
 */
UCLASS()
class DEMO08_ADVANCEDGAMEPLAY_API UAdvancedGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	static constexpr const TCHAR* SaveSlotName = TEXT("ElderbrookVillageSave");

	virtual void Init() override;

	UFUNCTION(BlueprintCallable, Category = "RPG|Save") bool SaveProgress(const FString& CurrentMap = TEXT(""));
	UFUNCTION(BlueprintCallable, Category = "RPG|Save") bool LoadProgress();
	UFUNCTION(BlueprintCallable, Category = "RPG|Save") void ResetProgress();

	// Economy & Inventory
	int32 GetGold() const { return Gold; }
	void AddGold(int32 Delta) { Gold = FMath::Max(0, Gold + Delta); }
	bool SpendGold(int32 Cost);

	int32 GetHealthPotions() const { return HealthPotions; }
	int32 GetManaElixirs() const { return ManaElixirs; }
	void AddHealthPotions(int32 Delta) { HealthPotions = FMath::Max(0, HealthPotions + Delta); }
	void AddManaElixirs(int32 Delta) { ManaElixirs = FMath::Max(0, ManaElixirs + Delta); }

	// Blacksmith Forge GAS Upgrades & Crystals
	int32 GetForgeUpgradeLevel() const { return ForgeUpgradeLevel; }
	int32 GetForgeCrystals() const { return ForgeCrystals; }
	void AddForgeCrystals(int32 Delta) { ForgeCrystals = FMath::Max(0, ForgeCrystals + Delta); }
	bool UpgradeWeaponAtForge(int32& OutGoldCost, bool& bUsedCrystal);

	// Tavern Feast GAS Buff
	bool HasTavernFeastBuff() const { return bHasTavernFeastBuff; }
	void SetTavernFeastBuff(bool bEnabled) { bHasTavernFeastBuff = bEnabled; }

	// Quests & World State
	bool HasTalkedToInnkeeper() const { return bQuestTalkedToInnkeeper; }
	void MarkTalkedToInnkeeper() { bQuestTalkedToInnkeeper = true; }

	bool IsCastleRoadQuestAccepted() const { return bQuestCastleRoadAccepted; }
	void AcceptCastleRoadQuest() { bQuestCastleRoadAccepted = true; }
	bool IsCastleRoadQuestRewarded() const { return bQuestCastleRoadRewarded; }
	void MarkCastleRoadQuestRewarded() { bQuestCastleRoadRewarded = true; }

	int32 GetSentinelsDefeated() const { return SentinelsDefeated; }
	void RecordSentinelDefeated() { ++SentinelsDefeated; AddGold(35); }

	bool IsBossDefeated() const { return bBossDefeated; }
	void MarkBossDefeated() { if (!bBossDefeated) { bBossDefeated = true; AddGold(200); } }

	bool IsChestOpened(FName ChestId) const { return OpenedChestIds.Contains(ChestId); }
	void MarkChestOpened(FName ChestId) { OpenedChestIds.AddUnique(ChestId); }

	FString GetActiveQuestSummary() const;

protected:
	int32 Gold = 60;
	int32 HealthPotions = 2;
	int32 ManaElixirs = 2;
	int32 ForgeUpgradeLevel = 0;
	int32 ForgeCrystals = 0;
	bool bHasTavernFeastBuff = false;
	bool bQuestTalkedToInnkeeper = false;
	bool bQuestCastleRoadAccepted = false;
	bool bQuestCastleRoadRewarded = false;
	int32 SentinelsDefeated = 0;
	bool bBossDefeated = false;
	TArray<FName> OpenedChestIds;
	FString LastMapName = TEXT("Map_ElderbrookVillage");
};
