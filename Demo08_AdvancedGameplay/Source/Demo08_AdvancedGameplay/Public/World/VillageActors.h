#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/InteractableInterface.h"
#include "VillageActors.generated.h"

class UStaticMeshComponent;
class UHierarchicalInstancedStaticMeshComponent;
class USphereComponent;
class UPointLightComponent;
class AAdvancedPlayerCharacter;

UENUM(BlueprintType)
enum class EVillageNPCRole : uint8
{
	Innkeeper,
	Blacksmith,
	Merchant,
	GuardCaptain
};

USTRUCT(BlueprintType)
struct FNPCDialogueView
{
	GENERATED_BODY()

	FString SpeakerName;
	FString RoleTitle;
	FString GreetingLine;
	FString Option1Label;
	FString Option2Label;
	FString FeedbackLine;
};

/**
 * Interactive Medieval Village NPC:
 * Integrates dialogue, quests, trading, blacksmith weapon upgrades, and Tavern Feast GAS Buffs.
 */
UCLASS(BlueprintType)
class DEMO08_ADVANCEDGAMEPLAY_API AVillageNPCActor : public AActor, public IInteractableInterface
{
	GENERATED_BODY()

public:
	AVillageNPCActor();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|NPC")
	EVillageNPCRole NPCRole = EVillageNPCRole::Innkeeper;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|NPC")
	FString NPCName = TEXT("Innkeeper Aldric");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|NPC")
	FString NPCTitle = TEXT("The Golden Griffin Tavern");

	virtual FString GetInteractPrompt() const override;
	virtual void Interact(AAdvancedPlayerCharacter* Interactor) override;

	FNPCDialogueView BuildDialogueView(AAdvancedPlayerCharacter* Player) const;
	FString ExecuteDialogueOption(AAdvancedPlayerCharacter* Player, int32 OptionIndex);

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Visuals")
	TObjectPtr<UStaticMeshComponent> NPCMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Interaction")
	TObjectPtr<USphereComponent> InteractSphere;
};

/**
 * Hidden Medieval Treasure Chest scattered across Elderbrook Valley
 */
UCLASS(BlueprintType)
class DEMO08_ADVANCEDGAMEPLAY_API AVillageTreasureChest : public AActor, public IInteractableInterface
{
	GENERATED_BODY()

public:
	AVillageTreasureChest();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|Loot")
	FName ChestId = TEXT("Chest_BridgeUnder");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|Loot")
	FString ChestLocationName = TEXT("Hidden Strongbox");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|Loot")
	int32 GoldReward = 45;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|Loot")
	bool bContainsForgeCrystal = true;

	bool IsOpened() const { return bOpened; }

	virtual FString GetInteractPrompt() const override;
	virtual void Interact(AAdvancedPlayerCharacter* Interactor) override;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Visuals")
	TObjectPtr<UStaticMeshComponent> ChestMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Visuals")
	TObjectPtr<UPointLightComponent> LootGlow;

	bool bOpened = false;
};

/**
 * Bidirectional Travel Portal (Elderbrook Citadel Gate <-> Boss Sanctum Map_Demo08)
 */
UCLASS(BlueprintType)
class DEMO08_ADVANCEDGAMEPLAY_API ALevelPortalActor : public AActor, public IInteractableInterface
{
	GENERATED_BODY()

public:
	ALevelPortalActor();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|Portal")
	FName TargetMapName = TEXT("/Game/Maps/Map_Demo08");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|Portal")
	FString PortalTitle = TEXT("Citadel Gate — Enter Archon's Sanctum (Boss)");

	virtual FString GetInteractPrompt() const override;
	virtual void Interact(AAdvancedPlayerCharacter* Interactor) override;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Visuals")
	TObjectPtr<UStaticMeshComponent> PortalMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Visuals")
	TObjectPtr<UPointLightComponent> PortalLight;
};

/**
 * Serialized HISM Cluster Actor for High-Performance Instanced Foliage & Village Props (1 Draw Call per species!)
 */
UCLASS(BlueprintType)
class DEMO08_ADVANCEDGAMEPLAY_API AVillageHISMClusterActor : public AActor
{
	GENERATED_BODY()

public:
	AVillageHISMClusterActor();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Performance|HISM")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> HISMComponent;
};
