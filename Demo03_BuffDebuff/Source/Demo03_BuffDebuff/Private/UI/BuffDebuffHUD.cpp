#include "UI/BuffDebuffHUD.h"
#include "AbilitySystemComponent.h"
#include "Characters/BuffDebuffEnemyCharacter.h"
#include "Characters/BuffDebuffPlayerCharacter.h"
#include "Core/BuffDebuffGameMode.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "GAS/Attributes/BuffDebuffAttributeSet.h"

void ABuffDebuffHUD::DrawHUD()
{
	Super::DrawHUD();
	if (!Canvas) { return; }

	for (TActorIterator<ABuffDebuffEnemyCharacter> It(GetWorld()); It; ++It)
	{
		const ABuffDebuffEnemyCharacter* E = *It;
		if (!IsValid(E)) { continue; }
		const FVector SP = Project(E->GetActorLocation() + FVector(0.f, 0.f, 130.f));
		if (SP.Z <= 0.f) { continue; }
		const UBuffDebuffAttributeSet* AS = E->GetAttributeSet();
		const float HP = AS ? AS->GetHealth() : 0.f;
		const float MaxHP = AS ? FMath::Max(AS->GetMaxHealth(), 1.f) : 120.f;
		const float Shield = AS ? AS->GetShield() : 0.f;
		const int32 PoisonStacks = E->GetPoisonStackCount();
		DrawRect(FLinearColor(0.05f, 0.05f, 0.07f, 0.85f), SP.X - 62.f, SP.Y - 2.f, 124.f, 16.f);
		DrawRect(FLinearColor(0.9f, 0.22f, 0.22f, 1.f), SP.X - 60.f, SP.Y, 120.f * FMath::Clamp(HP / MaxHP, 0.f, 1.f), 12.f);
		if (Shield > 0.f) { DrawRect(FLinearColor(0.95f, 0.82f, 0.2f, 1.f), SP.X - 60.f, SP.Y + 13.f, 120.f * FMath::Clamp(Shield / 80.f, 0.f, 1.f), 5.f); }
		DrawText(FString::Printf(TEXT("%s HP:%.0f Sh:%.0f Psn:x%d"), *E->GetDisplayName(), HP, Shield, PoisonStacks), FLinearColor::White, SP.X - 64.f, SP.Y - 16.f, GEngine->GetSmallFont());
	}

	ABuffDebuffPlayerCharacter* Player = Cast<ABuffDebuffPlayerCharacter>(GetOwningPawn());
	const UBuffDebuffAttributeSet* AS = Player ? Player->GetAttributeSet() : nullptr;
	const UAbilitySystemComponent* ASC = Player ? Player->GetAbilitySystemComponent() : nullptr;

	DrawRect(FLinearColor(0.04f, 0.06f, 0.1f, 0.82f), 20.f, 20.f, 490.f, 285.f);
	DrawText(TEXT("Demo03: Buff, Debuff, Stacking, Immunity & Cue (UE 5.8)"), FLinearColor(0.35f, 0.9f, 0.7f, 1.f), 32.f, 28.f, GEngine->GetMediumFont());

	const float HP = AS ? AS->GetHealth() : 0.f;
	const float MaxHP = AS ? FMath::Max(AS->GetMaxHealth(), 1.f) : 140.f;
	const float Sh = AS ? AS->GetShield() : 0.f;
	const float MaxSh = AS ? FMath::Max(AS->GetMaxShield(), 1.f) : 80.f;
	const float ATK = AS ? AS->GetAttackPower() : 0.f;
	const float Spd = AS ? AS->GetMoveSpeed() : 0.f;

	DrawRect(FLinearColor(0.14f, 0.14f, 0.18f, 0.95f), 32.f, 56.f, 464.f, 18.f);
	DrawRect(FLinearColor(0.16f, 0.82f, 0.36f, 1.f), 32.f, 56.f, 464.f * FMath::Clamp(HP / MaxHP, 0.f, 1.f), 18.f);
	DrawText(FString::Printf(TEXT("Health: %.0f / %.0f (Vigor Infinite Aura +20 MaxHP)"), HP, MaxHP), FLinearColor::White, 40.f, 57.f, GEngine->GetSmallFont());

	DrawRect(FLinearColor(0.14f, 0.14f, 0.18f, 0.95f), 32.f, 80.f, 464.f, 18.f);
	DrawRect(FLinearColor(0.95f, 0.8f, 0.2f, 1.f), 32.f, 80.f, 464.f * FMath::Clamp(Sh / MaxSh, 0.f, 1.f), 18.f);
	DrawText(FString::Printf(TEXT("Shield: %.0f / %.0f  |  ATK: %.0f  |  MoveSpeed: %.0f"), Sh, MaxSh, ATK, Spd), FLinearColor::White, 40.f, 81.f, GEngine->GetSmallFont());

	FGameplayTagContainer Owned;
	if (ASC) { ASC->GetOwnedGameplayTags(Owned); }
	DrawText(FString::Printf(TEXT("Status Tags: %s | Poison x%d | Cues:%d"),
		Owned.IsEmpty() ? TEXT("(None)") : *Owned.ToStringSimple(),
		Player ? Player->GetPoisonStackCount() : 0,
		Player ? Player->GetGameplayCueTriggerCount() : 0),
		FLinearColor(1.f, 0.88f, 0.35f, 1.f), 32.f, 106.f, GEngine->GetSmallFont());

	DrawText(TEXT("LMB/1: PoisonStrike(Stack) | RMB/2: FrostSlow | Q/3: Shield+Fury | E/4: Cleanse+Immunity | R: Restart"),
		FLinearColor(0.75f, 0.9f, 1.f, 1.f), 32.f, 128.f, GEngine->GetSmallFont());

	if (const ABuffDebuffGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<ABuffDebuffGameMode>() : nullptr)
	{
		float Y = 152.f;
		for (const FString& Line : GM->GetCombatLog())
		{
			DrawText(Line, FLinearColor(0.9f, 0.94f, 0.98f, 1.f), 32.f, Y, GEngine->GetSmallFont());
			Y += 17.f;
		}
		if (GM->GetMatchState() != EDemo03MatchState::InProgress)
		{
			const bool bWin = GM->GetMatchState() == EDemo03MatchState::Victory;
			const float BX = (Canvas->ClipX - 460.f) * 0.5f;
			const float BY = Canvas->ClipY * 0.32f;
			DrawRect(FLinearColor(0.03f, 0.04f, 0.08f, 0.9f), BX, BY, 460.f, 105.f);
			DrawText(bWin ? TEXT("VICTORY - WARDENS DEFEATED!") : TEXT("DEFEAT - OVERWHELMED!"),
				bWin ? FLinearColor(0.25f, 0.95f, 0.45f, 1.f) : FLinearColor(1.f, 0.3f, 0.3f, 1.f), BX + 48.f, BY + 22.f, GEngine->GetLargeFont());
			DrawText(TEXT("Press [R] to restart"), FLinearColor::White, BX + 150.f, BY + 64.f, GEngine->GetMediumFont());
		}
	}
}
