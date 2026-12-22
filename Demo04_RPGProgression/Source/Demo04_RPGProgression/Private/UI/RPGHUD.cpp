#include "UI/RPGHUD.h"
#include "Characters/RPGEnemyCharacter.h"
#include "Characters/RPGPlayerCharacter.h"
#include "Core/RPGGameMode.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "GAS/Attributes/RPGAttributeSet.h"

void ARPGHUD::DrawHUD()
{
	Super::DrawHUD();
	if (!Canvas) { return; }

	for (TActorIterator<ARPGEnemyCharacter> It(GetWorld()); It; ++It)
	{
		const ARPGEnemyCharacter* E = *It;
		if (!IsValid(E)) { continue; }
		const FVector SP = Project(E->GetActorLocation() + FVector(0.f, 0.f, 130.f));
		if (SP.Z <= 0.f) { continue; }
		const URPGAttributeSet* EAS = E->GetAttributeSet();
		const float HP = EAS ? EAS->GetHealth() : 0.f;
		const float MaxHP = EAS ? FMath::Max(EAS->GetMaxHealth(), 1.f) : 100.f;
		const float Arm = EAS ? EAS->GetArmor() : 0.f;
		DrawRect(FLinearColor(0.05f, 0.05f, 0.07f, 0.85f), SP.X - 62.f, SP.Y - 2.f, 124.f, 16.f);
		DrawRect(FLinearColor(0.92f, 0.22f, 0.22f, 1.f), SP.X - 60.f, SP.Y, 120.f * FMath::Clamp(HP / MaxHP, 0.f, 1.f), 12.f);
		DrawText(FString::Printf(TEXT("%s (%.0f HP | %.0f Arm)"), *E->GetDisplayName(), HP, Arm), FLinearColor::White, SP.X - 64.f, SP.Y - 16.f, GEngine->GetSmallFont());
	}

	ARPGPlayerCharacter* Player = Cast<ARPGPlayerCharacter>(GetOwningPawn());
	const URPGAttributeSet* AS = Player ? Player->GetAttributeSet() : nullptr;

	DrawRect(FLinearColor(0.04f, 0.06f, 0.1f, 0.84f), 20.f, 20.f, 520.f, 305.f);
	DrawText(TEXT("Demo04: RPG Progression — ExecCalc, MMC, Base vs Current (UE 5.8)"), FLinearColor(0.98f, 0.78f, 0.3f, 1.f), 32.f, 28.f, GEngine->GetMediumFont());

	if (AS)
	{
		const float HP = AS->GetHealth(), MaxHP = FMath::Max(AS->GetMaxHealth(), 1.f);
		const float XP = AS->GetXP(), NextXP = FMath::Max(AS->GetXPToNextLevel(), 1.f);
		const float BaseATK = AS->AttackPower.GetBaseValue(), CurATK = AS->GetAttackPower();
		const float BaseCrit = AS->CritChance.GetBaseValue() * 100.f, CurCrit = AS->GetCritChance() * 100.f;

		DrawRect(FLinearColor(0.14f, 0.14f, 0.18f, 0.95f), 32.f, 56.f, 492.f, 18.f);
		DrawRect(FLinearColor(0.16f, 0.82f, 0.36f, 1.f), 32.f, 56.f, 492.f * FMath::Clamp(HP / MaxHP, 0.f, 1.f), 18.f);
		DrawText(FString::Printf(TEXT("Lv %.0f  |  HP: %.0f / %.0f (MMC = 80 + STR*5 + Lv*15)"), AS->GetLevel(), HP, MaxHP), FLinearColor::White, 40.f, 57.f, GEngine->GetSmallFont());

		DrawRect(FLinearColor(0.14f, 0.14f, 0.18f, 0.95f), 32.f, 80.f, 492.f, 16.f);
		DrawRect(FLinearColor(0.62f, 0.32f, 0.96f, 1.f), 32.f, 80.f, 492.f * FMath::Clamp(XP / NextXP, 0.f, 1.f), 16.f);
		DrawText(FString::Printf(TEXT("XP: %.0f / %.0f"), XP, NextXP), FLinearColor::White, 40.f, 80.f, GEngine->GetSmallFont());

		DrawText(FString::Printf(TEXT("STR: %.0f  |  AGI: %.0f  |  Armor: %.0f"), AS->GetStrength(), AS->GetAgility(), AS->GetArmor()),
			FLinearColor(0.85f, 0.92f, 1.f, 1.f), 32.f, 102.f, GEngine->GetSmallFont());
		DrawText(FString::Printf(TEXT("ATK: Base %.0f -> Current %.0f  |  Crit: Base %.0f%% -> Current %.0f%%"), BaseATK, CurATK, BaseCrit, CurCrit),
			FLinearColor(1.f, 0.88f, 0.35f, 1.f), 32.f, 122.f, GEngine->GetSmallFont());
	}

	DrawText(TEXT("LMB/1: Strike (1.0x) | RMB/2: PowerSmash (1.8x) | Q/3: WarCry (Current Buff) | R: Restart"),
		FLinearColor(0.75f, 0.9f, 1.f, 1.f), 32.f, 144.f, GEngine->GetSmallFont());

	if (const ARPGGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<ARPGGameMode>() : nullptr)
	{
		float Y = 168.f;
		for (const FString& Line : GM->GetCombatLog())
		{
			DrawText(Line, FLinearColor(0.9f, 0.94f, 0.98f, 1.f), 32.f, Y, GEngine->GetSmallFont());
			Y += 17.f;
		}
		const float RX = Canvas->ClipX - 310.f;
		DrawRect(FLinearColor(0.04f, 0.06f, 0.1f, 0.84f), RX, 20.f, 290.f, 70.f);
		DrawText(FString::Printf(TEXT("Wave %d / %d  |  Alive: %d"), GM->GetCurrentWave(), GM->GetTotalWaves(), GM->GetAliveEnemies()),
			FLinearColor(1.f, 0.65f, 0.3f, 1.f), RX + 14.f, 34.f, GEngine->GetMediumFont());

		if (GM->GetMatchState() != EDemo04MatchState::InProgress)
		{
			const bool bWin = GM->GetMatchState() == EDemo04MatchState::Victory;
			const float BX = (Canvas->ClipX - 460.f) * 0.5f, BY = Canvas->ClipY * 0.32f;
			DrawRect(FLinearColor(0.03f, 0.04f, 0.08f, 0.9f), BX, BY, 460.f, 105.f);
			DrawText(bWin ? TEXT("VICTORY - ALL 3 WAVES CLEARED!") : TEXT("DEFEAT - FALLEN IN BATTLE!"),
				bWin ? FLinearColor(0.25f, 0.95f, 0.45f, 1.f) : FLinearColor(1.f, 0.3f, 0.3f, 1.f), BX + 36.f, BY + 22.f, GEngine->GetLargeFont());
			DrawText(TEXT("Press [R] to restart"), FLinearColor::White, BX + 150.f, BY + 64.f, GEngine->GetMediumFont());
		}
	}
}
