#include "UI/CostCooldownHUD.h"
#include "Characters/CostCooldownEnemyCharacter.h"
#include "Characters/CostCooldownPlayerCharacter.h"
#include "Core/CostCooldownGameMode.h"
#include "Core/Demo02GameplayTags.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "GAS/Attributes/CostCooldownAttributeSet.h"
#include "GAS/CostCooldownASC.h"

void ACostCooldownHUD::DrawHUD()
{
	Super::DrawHUD();
	if (!Canvas) { return; }

	// Enemy overhead bars
	for (TActorIterator<ACostCooldownEnemyCharacter> It(GetWorld()); It; ++It)
	{
		const ACostCooldownEnemyCharacter* E = *It;
		if (!IsValid(E)) { continue; }
		const FVector SP = Project(E->GetActorLocation() + FVector(0.f, 0.f, 130.f));
		if (SP.Z <= 0.f) { continue; }
		const UCostCooldownAttributeSet* EAS = E->GetAttributeSet();
		const float Pct = EAS ? FMath::Clamp(EAS->GetHealth() / FMath::Max(EAS->GetMaxHealth(), 1.f), 0.f, 1.f) : 0.f;
		DrawRect(FLinearColor(0.05f, 0.05f, 0.07f, 0.85f), SP.X - 57.f, SP.Y - 2.f, 114.f, 16.f);
		DrawRect(E->IsDead() ? FLinearColor(0.4f, 0.4f, 0.45f, 1.f) : FLinearColor(0.92f, 0.22f, 0.22f, 1.f), SP.X - 55.f, SP.Y, 110.f * Pct, 12.f);
		DrawText(FString::Printf(TEXT("%s (%.0f)"), *E->GetDisplayName(), EAS ? EAS->GetHealth() : 0.f), FLinearColor::White, SP.X - 55.f, SP.Y - 16.f, GEngine->GetSmallFont());
	}

	ACostCooldownPlayerCharacter* Player = Cast<ACostCooldownPlayerCharacter>(GetOwningPawn());
	const UCostCooldownAttributeSet* AS = Player ? Player->GetAttributeSet() : nullptr;
	const UCostCooldownASC* ASC = Player ? Player->GetCostCooldownASC() : nullptr;

	// Top-left Vitals + Log
	DrawRect(FLinearColor(0.04f, 0.06f, 0.1f, 0.82f), 20.f, 20.f, 470.f, 275.f);
	DrawText(TEXT("Demo02: Ability Cost, Cooldown & Cancel (UE 5.8 GAS)"), FLinearColor(0.35f, 0.85f, 1.f, 1.f), 32.f, 28.f, GEngine->GetMediumFont());

	const float HP = AS ? AS->GetHealth() : 0.f;
	const float MaxHP = AS ? FMath::Max(AS->GetMaxHealth(), 1.f) : 120.f;
	const float MP = AS ? AS->GetMana() : 0.f;
	const float MaxMP = AS ? FMath::Max(AS->GetMaxMana(), 1.f) : 100.f;
	const float SP = AS ? AS->GetStamina() : 0.f;
	const float MaxSP = AS ? FMath::Max(AS->GetMaxStamina(), 1.f) : 100.f;

	auto DrawBar = [&](float Y, float Val, float Max, const FLinearColor& Col, const FString& Label)
	{
		DrawRect(FLinearColor(0.14f, 0.14f, 0.18f, 0.95f), 32.f, Y, 444.f, 18.f);
		DrawRect(Col, 32.f, Y, 444.f * FMath::Clamp(Val / Max, 0.f, 1.f), 18.f);
		DrawText(Label, FLinearColor::White, 40.f, Y + 1.f, GEngine->GetSmallFont());
	};
	DrawBar(56.f, HP, MaxHP, FLinearColor(0.16f, 0.82f, 0.36f, 1.f), FString::Printf(TEXT("Health: %.0f / %.0f"), HP, MaxHP));
	DrawBar(80.f, MP, MaxMP, FLinearColor(0.2f, 0.5f, 0.98f, 1.f), FString::Printf(TEXT("Mana: %.0f / %.0f"), MP, MaxMP));
	DrawBar(104.f, SP, MaxSP, FLinearColor(0.95f, 0.72f, 0.15f, 1.f), FString::Printf(TEXT("Stamina: %.0f / %.0f"), SP, MaxSP));

	FGameplayTagContainer Owned;
	if (ASC) { ASC->GetOwnedGameplayTags(Owned); }
	DrawText(FString::Printf(TEXT("Tags: %s"), Owned.IsEmpty() ? TEXT("(None)") : *Owned.ToStringSimple()), FLinearColor(1.f, 0.88f, 0.35f, 1.f), 32.f, 130.f, GEngine->GetSmallFont());

	if (const ACostCooldownGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<ACostCooldownGameMode>() : nullptr)
	{
		float Y = 152.f;
		for (const FString& Line : GM->GetCombatLog())
		{
			DrawText(Line, FLinearColor(0.9f, 0.94f, 0.98f, 1.f), 32.f, Y, GEngine->GetSmallFont());
			Y += 17.f;
		}

		// Top-right match status
		const float RX = Canvas->ClipX - 350.f;
		DrawRect(FLinearColor(0.04f, 0.06f, 0.1f, 0.82f), RX, 20.f, 330.f, 95.f);
		DrawText(FString::Printf(TEXT("Guards Remaining: %d / %d"), GM->GetAliveEnemies(), GM->GetTotalEnemies()), FLinearColor(1.f, 0.5f, 0.35f, 1.f), RX + 14.f, 30.f, GEngine->GetMediumFont());
		DrawText(TEXT("E: Cancel Heal  |  R: Restart"), FLinearColor::White, RX + 14.f, 60.f, GEngine->GetSmallFont());
		DrawText(TEXT("~: showdebug abilitysystem"), FLinearColor(0.75f, 0.85f, 1.f, 1.f), RX + 14.f, 80.f, GEngine->GetSmallFont());

		if (GM->GetMatchState() != EDemo02MatchState::InProgress)
		{
			const bool bWin = GM->GetMatchState() == EDemo02MatchState::Victory;
			const float BX = (Canvas->ClipX - 460.f) * 0.5f;
			const float BY = Canvas->ClipY * 0.32f;
			DrawRect(FLinearColor(0.03f, 0.04f, 0.08f, 0.9f), BX, BY, 460.f, 105.f);
			DrawText(bWin ? TEXT("VICTORY - ALL GUARDS DEFEATED!") : TEXT("DEFEAT - OUT OF HEALTH!"), bWin ? FLinearColor(0.25f, 0.95f, 0.45f, 1.f) : FLinearColor(1.f, 0.3f, 0.3f, 1.f), BX + 36.f, BY + 22.f, GEngine->GetLargeFont());
			DrawText(TEXT("Press [R] to restart"), FLinearColor::White, BX + 150.f, BY + 64.f, GEngine->GetMediumFont());
		}
	}

	// Bottom-center 4-Slot Skill Bar
	const float SlotW = 165.f;
	const float SlotH = 82.f;
	const float Gap = 14.f;
	const float TotalW = SlotW * 4.f + Gap * 3.f;
	const float StartX = (Canvas->ClipX - TotalW) * 0.5f;
	const float StartY = Canvas->ClipY - SlotH - 28.f;

	DrawSkillSlot(StartX + (SlotW + Gap) * 0, StartY, SlotW, SlotH, TEXT("LMB / 1"), TEXT("Light Slash"), TEXT("0 MP (+15 on hit)"), Demo02Tags::Cooldown_Skill_LightSlash, true);
	DrawSkillSlot(StartX + (SlotW + Gap) * 1, StartY, SlotW, SlotH, TEXT("RMB / 2"), TEXT("Heavy Cleave"), TEXT("30 Mana | 4s CD"), Demo02Tags::Cooldown_Skill_HeavyCleave, MP >= 30.f);
	DrawSkillSlot(StartX + (SlotW + Gap) * 2, StartY, SlotW, SlotH, TEXT("Shift / 3"), TEXT("Dash (Cancel)"), TEXT("25 Stam | 2.5s CD"), Demo02Tags::Cooldown_Skill_Dash, SP >= 25.f);
	DrawSkillSlot(StartX + (SlotW + Gap) * 3, StartY, SlotW, SlotH, TEXT("Q / 4"), TEXT("Channel Heal"), TEXT("25 Mana | 6s CD"), Demo02Tags::Cooldown_Skill_Heal, MP >= 25.f);
}

void ACostCooldownHUD::DrawSkillSlot(float X, float Y, float W, float H, const FString& Key, const FString& Name, const FString& CostStr, const FGameplayTag& CooldownTag, bool bCanAfford)
{
	float Rem = 0.f;
	float Total = 0.f;
	bool bOnCD = false;
	if (ACostCooldownPlayerCharacter* Player = Cast<ACostCooldownPlayerCharacter>(GetOwningPawn()))
	{
		if (const UCostCooldownASC* ASC = Player->GetCostCooldownASC())
		{
			bOnCD = ASC->GetCooldownRemainingByTag(CooldownTag, Rem, Total);
		}
	}

	const FLinearColor BgCol = bOnCD ? FLinearColor(0.12f, 0.08f, 0.08f, 0.88f)
		: (bCanAfford ? FLinearColor(0.06f, 0.12f, 0.18f, 0.88f) : FLinearColor(0.18f, 0.06f, 0.08f, 0.88f));
	DrawRect(BgCol, X, Y, W, H);

	if (bOnCD && Total > 0.f)
	{
		const float Pct = FMath::Clamp(Rem / Total, 0.f, 1.f);
		DrawRect(FLinearColor(0.9f, 0.35f, 0.18f, 0.45f), X, Y + H * (1.f - Pct), W, H * Pct);
	}

	DrawText(Key, FLinearColor(1.f, 0.85f, 0.3f, 1.f), X + 8.f, Y + 6.f, GEngine->GetSmallFont());
	DrawText(Name, FLinearColor::White, X + 8.f, Y + 24.f, GEngine->GetMediumFont());
	DrawText(CostStr, bCanAfford ? FLinearColor(0.75f, 0.9f, 1.f, 1.f) : FLinearColor(1.f, 0.4f, 0.4f, 1.f), X + 8.f, Y + 48.f, GEngine->GetSmallFont());
	DrawText(bOnCD ? FString::Printf(TEXT("CD: %.1fs"), Rem) : (bCanAfford ? TEXT("READY") : TEXT("NO RESOURCE")),
		bOnCD ? FLinearColor(1.f, 0.55f, 0.3f, 1.f) : (bCanAfford ? FLinearColor(0.3f, 1.f, 0.5f, 1.f) : FLinearColor(1.f, 0.35f, 0.35f, 1.f)),
		X + 8.f, Y + 64.f, GEngine->GetSmallFont());
}
