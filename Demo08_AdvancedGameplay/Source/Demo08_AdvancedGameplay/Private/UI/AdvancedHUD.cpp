#include "UI/AdvancedHUD.h"
#include "Characters/AdvancedBossCharacter.h"
#include "Characters/AdvancedPlayerCharacter.h"
#include "Core/AdvancedGameInstance.h"
#include "Core/AdvancedGameMode.h"
#include "Core/Demo08GameplayTags.h"
#include "Data/AbilitySetDataAsset.h"
#include "Engine/Canvas.h"
#include "GAS/Attributes/AdvancedAttributeSet.h"
#include "GAS/CombatGASComponent.h"
#include "Interaction/InteractableInterface.h"
#include "World/VillageActors.h"

void AAdvancedHUD::DrawBar(float X, float Y, float W, float H, float Ratio, const FLinearColor& Fill, const FString& Label)
{
	DrawRect(FLinearColor(0.06f, 0.07f, 0.1f, 0.85f), X, Y, W, H);
	DrawRect(Fill, X + 2.f, Y + 2.f, FMath::Clamp(Ratio, 0.f, 1.f) * (W - 4.f), H - 4.f);
	DrawText(Label, FLinearColor::White, X + 8.f, Y + 3.f, nullptr, 1.0f);
}

void AAdvancedHUD::DrawHUD()
{
	Super::DrawHUD();
	if (!Canvas || !GetWorld()) { return; }

	const AAdvancedGameMode* GM = GetWorld()->GetAuthGameMode<AAdvancedGameMode>();
	const UAdvancedGameInstance* GI = Cast<UAdvancedGameInstance>(GetGameInstance());
	AAdvancedPlayerCharacter* Player = Cast<AAdvancedPlayerCharacter>(GetOwningPawn());
	const AAdvancedBossCharacter* Boss = (GM && !GM->IsVillageMode()) ? GM->GetActiveBoss() : nullptr;

	// 1. Top-Center Banner: Boss Raid Frame in Boss Sanctum OR Medieval Zone Banner in Elderbrook Village!
	if (Boss && Boss->GetAttributeSet())
	{
		const UAdvancedAttributeSet* BAS = Boss->GetAttributeSet();
		const UCombatGASComponent* BASC = Boss->GetCombatASC();
		const float BW = 520.f;
		const float BX = (Canvas->SizeX - BW) * 0.5f;
		const float BY = 18.f;

		DrawRect(FLinearColor(0.04f, 0.04f, 0.07f, 0.86f), BX - 12.f, BY - 8.f, BW + 24.f, 118.f);

		FString BossHeader = FString::Printf(TEXT("%s  |  %s"), *Boss->GetDisplayName(), *Boss->GetCurrentPhaseTitle());
		if (BASC && BASC->HasMatchingGameplayTag(Demo08Tags::State_Boss_Staggered))
		{
			BossHeader += TEXT("  [STAGGERED 1.5x VULN!]");
		}
		DrawText(BossHeader, FLinearColor(1.f, 0.82f, 0.25f, 1.f), BX, BY, nullptr, 1.15f);

		const float HPRatio = BAS->GetHealth() / FMath::Max(BAS->GetMaxHealth(), 1.f);
		DrawBar(BX, BY + 24.f, BW, 24.f, HPRatio, FLinearColor(0.86f, 0.16f, 0.18f, 1.f),
			FString::Printf(TEXT("BOSS HP: %.0f / %.0f (%.0f%%)"), BAS->GetHealth(), BAS->GetMaxHealth(), HPRatio * 100.f));

		if (BAS->GetShield() > 0.f)
		{
			const float ShRatio = BAS->GetShield() / FMath::Max(BAS->GetMaxShield(), 1.f);
			DrawBar(BX, BY + 52.f, BW, 16.f, ShRatio, FLinearColor(0.28f, 0.72f, 1.f, 1.f),
				FString::Printf(TEXT("PHASE SHIELD: %.0f"), BAS->GetShield()));
		}
		else
		{
			const float StgRatio = BAS->GetStaggerGauge() / FMath::Max(BAS->GetMaxStaggerGauge(), 1.f);
			DrawBar(BX, BY + 52.f, BW, 16.f, StgRatio, FLinearColor(0.95f, 0.65f, 0.12f, 1.f),
				FString::Printf(TEXT("STAGGER GAUGE: %.0f / %.0f"), BAS->GetStaggerGauge(), BAS->GetMaxStaggerGauge()));
		}

		FString AuraInfo = FString::Printf(TEXT("WEAKNESS: %s   |   AURAS:"), *Boss->GetCurrentWeakElement().ToString());
		if (BASC)
		{
			if (BASC->HasMatchingGameplayTag(Demo08Tags::Status_Element_Burning)) { AuraInfo += TEXT(" [BURNING]"); }
			if (BASC->HasMatchingGameplayTag(Demo08Tags::Status_Element_Frozen)) { AuraInfo += TEXT(" [FROZEN]"); }
			if (BASC->HasMatchingGameplayTag(Demo08Tags::Status_Element_Shocked)) { AuraInfo += TEXT(" [SHOCKED]"); }
		}
		DrawText(AuraInfo, FLinearColor(0.75f, 0.92f, 1.f, 1.f), BX, BY + 76.f, nullptr, 0.98f);
	}
	else if (GM && Player)
	{
		const FString ZoneName = GM->GetZoneNameForLocation(Player->GetActorLocation());
		const float ZW = 460.f;
		const float ZX = (Canvas->SizeX - ZW) * 0.5f;
		DrawRect(FLinearColor(0.05f, 0.04f, 0.03f, 0.78f), ZX, 14.f, ZW, 44.f);
		DrawText(ZoneName, FLinearColor(0.96f, 0.85f, 0.55f, 1.f), ZX + 20.f, 24.f, nullptr, 1.2f);
	}

	// 2. Top-Left Player Vital + Resource Bars + Active Village GAS Buffs
	if (Player && Player->GetAttributeSet())
	{
		const UAdvancedAttributeSet* PAS = Player->GetAttributeSet();
		const UCombatGASComponent* PASC = Player->GetCombatASC();
		DrawRect(FLinearColor(0.04f, 0.05f, 0.08f, 0.80f), 16.f, 16.f, 308.f, 158.f);

		FString Header = FString::Printf(TEXT("SPELLBLADE  (ATK %.0f | ARM %.0f)"), PAS->GetAttackPower(), PAS->GetArmor());
		DrawText(Header, FLinearColor(0.95f, 0.82f, 0.45f, 1.f), 26.f, 22.f, nullptr, 0.98f);

		DrawBar(26.f, 44.f, 288.f, 20.f, PAS->GetHealth() / FMath::Max(PAS->GetMaxHealth(), 1.f),
			FLinearColor(0.18f, 0.78f, 0.35f, 1.f), FString::Printf(TEXT("HP: %.0f / %.0f"), PAS->GetHealth(), PAS->GetMaxHealth()));
		DrawBar(26.f, 68.f, 288.f, 18.f, PAS->GetMana() / FMath::Max(PAS->GetMaxMana(), 1.f),
			FLinearColor(0.20f, 0.52f, 0.96f, 1.f), FString::Printf(TEXT("MANA: %.0f / %.0f"), PAS->GetMana(), PAS->GetMaxMana()));
		DrawBar(26.f, 90.f, 288.f, 18.f, PAS->GetStamina() / FMath::Max(PAS->GetMaxStamina(), 1.f),
			FLinearColor(0.92f, 0.72f, 0.16f, 1.f), FString::Printf(TEXT("STAMINA: %.0f / %.0f"), PAS->GetStamina(), PAS->GetMaxStamina()));
		DrawBar(26.f, 112.f, 288.f, 18.f, PAS->GetShield() / FMath::Max(PAS->GetMaxShield(), 1.f),
			FLinearColor(0.55f, 0.82f, 1.f, 1.f), FString::Printf(TEXT("SHIELD: %.0f"), PAS->GetShield()));

		FString BuffText = TEXT("GAS BUFFS:");
		if (PASC && PASC->HasMatchingGameplayTag(Demo08Tags::State_Buff_TavernFeast)) { BuffText += TEXT(" [Tavern Feast]"); }
		if (PASC && PASC->HasMatchingGameplayTag(Demo08Tags::State_Buff_ForgeTempered)) { BuffText += FString::Printf(TEXT(" [Forge +%d]"), GI ? GI->GetForgeUpgradeLevel() : 1); }
		if (BuffText == TEXT("GAS BUFFS:")) { BuffText += TEXT(" None"); }
		DrawText(BuffText, FLinearColor(0.65f, 0.95f, 0.72f, 1.f), 26.f, 138.f, nullptr, 0.88f);
	}

	// 3. Top-Right RPG Quest Tracker & Adventurer Pouch (Gold / Potions / Crystals / QuickSave)
	if (GI)
	{
		const float QW = 415.f;
		const float QX = Canvas->SizeX - QW - 16.f;
		DrawRect(FLinearColor(0.04f, 0.04f, 0.06f, 0.80f), QX, 16.f, QW, 116.f);
		DrawText(TEXT("ELDERBROOK CHRONICLE & POUCH"), FLinearColor(0.96f, 0.82f, 0.42f, 1.f), QX + 12.f, 22.f, nullptr, 0.98f);
		DrawText(GI->GetActiveQuestSummary(), FLinearColor(0.92f, 0.95f, 1.f, 1.f), QX + 12.f, 46.f, nullptr, 0.88f);
		DrawText(FString::Printf(TEXT("Gold: %d   |   Forge Tier: +%d   |   Crystals: %d"),
			GI->GetGold(), GI->GetForgeUpgradeLevel(), GI->GetForgeCrystals()),
			FLinearColor(1.f, 0.88f, 0.35f, 1.f), QX + 12.f, 74.f, nullptr, 0.94f);
		DrawText(FString::Printf(TEXT("[H] Health Draught: %d   |   [G] Mana Elixir: %d   |   [F5] Save"),
			GI->GetHealthPotions(), GI->GetManaElixirs()),
			FLinearColor(0.70f, 0.92f, 1.f, 1.f), QX + 12.f, 98.f, nullptr, 0.88f);
	}

	// 4. Bottom-Center Data-Driven 5-Slot Ability Action Bar
	if (Player && Player->GetActiveAbilitySet() && Player->GetCombatASC())
	{
		const TArray<FAbilitySetEntry>& Entries = Player->GetActiveAbilitySet()->GrantedAbilities;
		const UCombatGASComponent* PASC = Player->GetCombatASC();
		const float SlotW = 148.f;
		const float SlotH = 60.f;
		const float Gap = 10.f;
		const float TotalW = Entries.Num() * SlotW + FMath::Max(0, Entries.Num() - 1) * Gap;
		const float StartX = (Canvas->SizeX - TotalW) * 0.5f;
		const float StartY = Canvas->SizeY - SlotH - 20.f;

		for (int32 i = 0; i < Entries.Num(); ++i)
		{
			const FAbilitySetEntry& Entry = Entries[i];
			const float SX = StartX + i * (SlotW + Gap);
			float Rem = 0.f, Tot = 0.f;
			const bool bOnCD = Entry.CooldownTag.IsValid() && PASC->GetCooldownRemainingByTag(Entry.CooldownTag, Rem, Tot);

			const FLinearColor Bg = bOnCD ? FLinearColor(0.18f, 0.12f, 0.12f, 0.86f) : FLinearColor(0.08f, 0.13f, 0.19f, 0.86f);
			DrawRect(Bg, SX, StartY, SlotW, SlotH);
			DrawText(Entry.DisplayName, FLinearColor::White, SX + 8.f, StartY + 8.f, nullptr, 0.90f);
			DrawText(bOnCD ? FString::Printf(TEXT("CD: %.1fs"), Rem) : TEXT("READY"),
				bOnCD ? FLinearColor(1.f, 0.45f, 0.35f, 1.f) : FLinearColor(0.45f, 1.f, 0.55f, 1.f),
				SX + 8.f, StartY + 34.f, nullptr, 0.96f);
		}
	}

	// 5. Interactive [F] Prompt or Active NPC Dialogue / Shop / Forge Modal
	if (Player)
	{
		if (AVillageNPCActor* ActiveNPC = Player->GetActiveDialogueNPC())
		{
			const FNPCDialogueView View = ActiveNPC->BuildDialogueView(Player);
			const float DW = 660.f;
			const float DH = 215.f;
			const float DX = (Canvas->SizeX - DW) * 0.5f;
			const float DY = Canvas->SizeY - DH - 102.f;

			DrawRect(FLinearColor(0.04f, 0.03f, 0.03f, 0.93f), DX, DY, DW, DH);
			DrawText(FString::Printf(TEXT("%s  —  %s"), *View.SpeakerName, *View.RoleTitle),
				FLinearColor(1.f, 0.84f, 0.38f, 1.f), DX + 20.f, DY + 16.f, nullptr, 1.18f);
			DrawText(View.GreetingLine, FLinearColor(0.95f, 0.95f, 0.96f, 1.f), DX + 20.f, DY + 48.f, nullptr, 0.95f);
			DrawText(View.Option1Label, FLinearColor(0.48f, 1.f, 0.62f, 1.f), DX + 24.f, DY + 94.f, nullptr, 1.0f);
			DrawText(View.Option2Label, FLinearColor(0.55f, 0.88f, 1.f, 1.f), DX + 24.f, DY + 122.f, nullptr, 1.0f);
			if (!Player->GetDialogueFeedback().IsEmpty())
			{
				DrawText(Player->GetDialogueFeedback(), FLinearColor(1.f, 0.86f, 0.35f, 1.f), DX + 24.f, DY + 154.f, nullptr, 0.96f);
			}
			DrawText(TEXT("Press [1] or [2] to choose  |  [F] or [Esc] to Close"),
				FLinearColor(0.72f, 0.74f, 0.78f, 1.f), DX + 24.f, DY + 184.f, nullptr, 0.88f);
		}
		else if (AActor* Nearest = Player->FindNearestInteractable())
		{
			if (const IInteractableInterface* Inter = Cast<IInteractableInterface>(Nearest))
			{
				const FString Prompt = Inter->GetInteractPrompt();
				const float PW = 440.f;
				const float PX = (Canvas->SizeX - PW) * 0.5f;
				const float PY = Canvas->SizeY - 126.f;
				DrawRect(FLinearColor(0.05f, 0.04f, 0.03f, 0.86f), PX, PY, PW, 34.f);
				DrawText(Prompt, FLinearColor(1.f, 0.88f, 0.42f, 1.f), PX + 18.f, PY + 8.f, nullptr, 1.04f);
			}
		}
	}

	// 6. Bottom-Left Compact Adventure & GAS Log
	if (GM)
	{
		const TArray<FString>& Logs = GM->GetCombatLog();
		const float LogYStart = Canvas->SizeY - 210.f;
		DrawRect(FLinearColor(0.03f, 0.04f, 0.06f, 0.68f), 16.f, LogYStart - 6.f, 430.f, 186.f);
		DrawText(TEXT("ADVENTURE & GAS LOG"), FLinearColor(0.85f, 0.82f, 0.65f, 1.f), 24.f, LogYStart, nullptr, 0.88f);
		const int32 StartIdx = FMath::Max(0, Logs.Num() - 8);
		float Y = LogYStart + 20.f;
		for (int32 i = StartIdx; i < Logs.Num(); ++i)
		{
			DrawText(Logs[i], FLinearColor(0.88f, 0.91f, 0.95f, 1.f), 24.f, Y, nullptr, 0.84f);
			Y += 19.f;
		}
	}

	// 7. Victory / Defeat Battle Summary Overlay
	if (GM && GM->GetMatchState() != EAdvMatchState::InProgress)
	{
		const bool bWin = (GM->GetMatchState() == EAdvMatchState::Victory);
		const float CW = 480.f;
		const float CH = 215.f;
		const float CX = (Canvas->SizeX - CW) * 0.5f;
		const float CY = (Canvas->SizeY - CH) * 0.5f;

		DrawRect(FLinearColor(0.03f, 0.04f, 0.07f, 0.94f), CX, CY, CW, CH);
		DrawText(bWin ? TEXT("BOSS DEFEATED — VICTORY!") : TEXT("YOU FELL — DEFEAT"),
			bWin ? FLinearColor(0.35f, 1.f, 0.55f, 1.f) : FLinearColor(1.f, 0.35f, 0.35f, 1.f),
			CX + 28.f, CY + 22.f, nullptr, 1.6f);

		DrawText(FString::Printf(TEXT("Battle Time:        %.1f s"), GM->GetBattleDuration()), FLinearColor::White, CX + 32.f, CY + 68.f, nullptr, 1.05f);
		DrawText(FString::Printf(TEXT("Total Damage Dealt: %.0f"), GM->GetTotalDamageDealt()), FLinearColor::White, CX + 32.f, CY + 92.f, nullptr, 1.05f);
		DrawText(FString::Printf(TEXT("Elemental Reactions: %d   |   Weakness Hits: %d"), GM->GetReactionsTriggered(), GM->GetWeaknessHits()), FLinearColor(0.55f, 0.92f, 1.f, 1.f), CX + 32.f, CY + 116.f, nullptr, 1.05f);
		DrawText(FString::Printf(TEXT("Boss Stagger Breaks: %d"), GM->GetBossStaggerBreaks()), FLinearColor(1.f, 0.82f, 0.3f, 1.f), CX + 32.f, CY + 140.f, nullptr, 1.05f);
		DrawText(TEXT("Press [R] to Rematch  |  Step into Portal [F] to return to Elderbrook"), FLinearColor(0.85f, 0.85f, 0.9f, 1.f), CX + 32.f, CY + 174.f, nullptr, 0.96f);
	}
}
