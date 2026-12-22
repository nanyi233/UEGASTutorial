#include "UI/BasicCombatHUD.h"
#include "AbilitySystemComponent.h"
#include "Characters/BasicCombatEnemyCharacter.h"
#include "Characters/BasicCombatPlayerCharacter.h"
#include "Core/BasicCombatGameMode.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "GAS/Attributes/BasicCombatAttributeSet.h"

void ABasicCombatHUD::DrawHUD()
{
	Super::DrawHUD();

	if (!Canvas)
	{
		return;
	}

	DrawEnemyHealthBars();
	DrawPlayerPanel();
	DrawMatchStatusAndControls();
	DrawMatchEndBanner();
}

void ABasicCombatHUD::DrawPlayerPanel()
{
	ABasicCombatPlayerCharacter* PlayerChar = Cast<ABasicCombatPlayerCharacter>(GetOwningPawn());
	if (!PlayerChar)
	{
		return;
	}

	const UBasicCombatAttributeSet* AS = PlayerChar->GetAttributeSet();
	const UAbilitySystemComponent* ASC = PlayerChar->GetAbilitySystemComponent();
	const float Health = AS ? AS->GetHealth() : 0.f;
	const float MaxHealth = AS ? FMath::Max(AS->GetMaxHealth(), 1.f) : 100.f;
	const float AttackPower = AS ? AS->GetAttackPower() : 0.f;
	const float HealthPct = FMath::Clamp(Health / MaxHealth, 0.f, 1.f);

	const float PanelX = 24.f;
	const float PanelY = 24.f;
	const float PanelW = 460.f;
	const float PanelH = 240.f;

	DrawRect(FLinearColor(0.04f, 0.06f, 0.1f, 0.78f), PanelX, PanelY, PanelW, PanelH);
	DrawText(TEXT("Demo01: Basic Combat (UE 5.8 GAS)"), FLinearColor(0.35f, 0.8f, 1.f, 1.f), PanelX + 14.f, PanelY + 10.f, GEngine->GetMediumFont());

	// Health bar
	const float BarX = PanelX + 14.f;
	const float BarY = PanelY + 40.f;
	const float BarW = PanelW - 28.f;
	const float BarH = 22.f;
	DrawRect(FLinearColor(0.18f, 0.08f, 0.08f, 0.95f), BarX, BarY, BarW, BarH);
	DrawRect(FLinearColor(0.16f, 0.82f, 0.36f, 1.f), BarX, BarY, BarW * HealthPct, BarH);
	DrawText(FString::Printf(TEXT("HP: %.0f / %.0f   |   AttackPower: %.0f"), Health, MaxHealth, AttackPower),
		FLinearColor::White, BarX + 8.f, BarY + 3.f, GEngine->GetSmallFont());

	// Active Gameplay Tags
	FGameplayTagContainer OwnedTags;
	if (ASC)
	{
		ASC->GetOwnedGameplayTags(OwnedTags);
	}
	const FString TagStr = OwnedTags.IsEmpty() ? TEXT("(None)") : OwnedTags.ToStringSimple();
	DrawText(FString::Printf(TEXT("Owned Tags: %s"), *TagStr), FLinearColor(1.f, 0.85f, 0.35f, 1.f), BarX, BarY + 30.f, GEngine->GetSmallFont());

	// Live GAS Event Log
	DrawText(TEXT("Live GAS Pipeline Log:"), FLinearColor(0.75f, 0.85f, 0.95f, 1.f), BarX, BarY + 54.f, GEngine->GetSmallFont());
	if (const ABasicCombatGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<ABasicCombatGameMode>() : nullptr)
	{
		float LogY = BarY + 72.f;
		for (const FString& Line : GM->GetCombatLog())
		{
			DrawText(Line, FLinearColor(0.88f, 0.92f, 0.96f, 0.95f), BarX, LogY, GEngine->GetSmallFont());
			LogY += 17.f;
		}
	}
}

void ABasicCombatHUD::DrawMatchStatusAndControls()
{
	const float PanelW = 360.f;
	const float PanelH = 120.f;
	const float PanelX = Canvas->ClipX - PanelW - 24.f;
	const float PanelY = 24.f;

	DrawRect(FLinearColor(0.04f, 0.06f, 0.1f, 0.78f), PanelX, PanelY, PanelW, PanelH);

	int32 Alive = 0;
	int32 Total = 0;
	if (const ABasicCombatGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<ABasicCombatGameMode>() : nullptr)
	{
		Alive = GM->GetAliveEnemies();
		Total = GM->GetTotalEnemies();
	}

	DrawText(FString::Printf(TEXT("Enemies Remaining: %d / %d"), Alive, Total),
		FLinearColor(1.f, 0.52f, 0.36f, 1.f), PanelX + 14.f, PanelY + 12.f, GEngine->GetMediumFont());
	DrawText(TEXT("WASD: Move   |   Mouse: Look   |   Space: Jump"), FLinearColor::White, PanelX + 14.f, PanelY + 44.f, GEngine->GetSmallFont());
	DrawText(TEXT("LMB / J: Melee Attack (GAS Ability)"), FLinearColor(0.55f, 0.95f, 0.65f, 1.f), PanelX + 14.f, PanelY + 64.f, GEngine->GetSmallFont());
	DrawText(TEXT("R: Restart   |   ~: showdebug abilitysystem"), FLinearColor(0.8f, 0.85f, 0.95f, 1.f), PanelX + 14.f, PanelY + 84.f, GEngine->GetSmallFont());
}

void ABasicCombatHUD::DrawEnemyHealthBars()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	for (TActorIterator<ABasicCombatEnemyCharacter> It(World); It; ++It)
	{
		const ABasicCombatEnemyCharacter* Enemy = *It;
		if (!IsValid(Enemy))
		{
			continue;
		}

		const FVector WorldPos = Enemy->GetActorLocation() + FVector(0.f, 0.f, 130.f);
		const FVector ScreenPos = Project(WorldPos);
		if (ScreenPos.Z <= 0.f)
		{
			continue;
		}

		const UBasicCombatAttributeSet* AS = Enemy->GetAttributeSet();
		const float HP = AS ? AS->GetHealth() : 0.f;
		const float MaxHP = AS ? FMath::Max(AS->GetMaxHealth(), 1.f) : 80.f;
		const float Pct = FMath::Clamp(HP / MaxHP, 0.f, 1.f);

		const float W = 110.f;
		const float H = 12.f;
		const float X = ScreenPos.X - W * 0.5f;
		const float Y = ScreenPos.Y;

		DrawRect(FLinearColor(0.05f, 0.05f, 0.07f, 0.85f), X - 2.f, Y - 2.f, W + 4.f, H + 4.f);
		const FLinearColor FillColor = Enemy->IsDead() ? FLinearColor(0.4f, 0.4f, 0.45f, 1.f) : FLinearColor(0.92f, 0.22f, 0.22f, 1.f);
		DrawRect(FillColor, X, Y, W * Pct, H);

		const FString Label = Enemy->IsDead()
			? FString::Printf(TEXT("%s [DEAD]"), *Enemy->GetDisplayName())
			: FString::Printf(TEXT("%s (%.0f/%.0f)"), *Enemy->GetDisplayName(), HP, MaxHP);
		DrawText(Label, FLinearColor::White, X, Y - 16.f, GEngine->GetSmallFont());
	}
}

void ABasicCombatHUD::DrawMatchEndBanner()
{
	const ABasicCombatGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<ABasicCombatGameMode>() : nullptr;
	if (!GM || GM->GetCombatMatchState() == EBasicCombatMatchState::InProgress)
	{
		return;
	}

	const bool bVictory = GM->GetCombatMatchState() == EBasicCombatMatchState::Victory;
	const float BannerW = 460.f;
	const float BannerH = 110.f;
	const float X = (Canvas->ClipX - BannerW) * 0.5f;
	const float Y = (Canvas->ClipY - BannerH) * 0.35f;

	DrawRect(FLinearColor(0.03f, 0.04f, 0.08f, 0.88f), X, Y, BannerW, BannerH);
	const FString Title = bVictory ? TEXT("VICTORY - ALL ENEMIES DEFEATED!") : TEXT("DEFEAT - PLAYER FALLEN!");
	const FLinearColor Color = bVictory ? FLinearColor(0.25f, 0.95f, 0.45f, 1.f) : FLinearColor(1.f, 0.28f, 0.28f, 1.f);
	DrawText(Title, Color, X + 36.f, Y + 24.f, GEngine->GetLargeFont());
	DrawText(TEXT("Press [R] to restart the combat arena"), FLinearColor::White, X + 100.f, Y + 66.f, GEngine->GetMediumFont());
}
