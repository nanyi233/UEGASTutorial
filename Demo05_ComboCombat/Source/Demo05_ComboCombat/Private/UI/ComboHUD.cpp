#include "UI/ComboHUD.h"
#include "AbilitySystemComponent.h"
#include "Characters/ComboEnemyCharacter.h"
#include "Characters/ComboPlayerCharacter.h"
#include "Core/ComboCombatGameMode.h"
#include "Core/Demo05GameplayTags.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "GAS/Attributes/ComboAttributeSet.h"

void AComboHUD::DrawHUD()
{
	Super::DrawHUD();
	if (!Canvas) { return; }

	for (TActorIterator<AComboEnemyCharacter> It(GetWorld()); It; ++It)
	{
		const AComboEnemyCharacter* E = *It;
		if (!IsValid(E)) { continue; }
		const FVector SP = Project(E->GetActorLocation() + FVector(0.f, 0.f, 130.f));
		if (SP.Z <= 0.f) { continue; }
		const UComboAttributeSet* EAS = E->GetAttributeSet();
		const float HP = EAS ? EAS->GetHealth() : 0.f;
		const float MaxHP = EAS ? FMath::Max(EAS->GetMaxHealth(), 1.f) : 140.f;
		const bool bStunned = E->GetAbilitySystemComponent()->HasMatchingGameplayTag(Demo05Tags::State_HitStun);
		DrawRect(FLinearColor(0.05f, 0.05f, 0.07f, 0.85f), SP.X - 62.f, SP.Y - 2.f, 124.f, 16.f);
		DrawRect(bStunned ? FLinearColor(1.f, 0.85f, 0.1f, 1.f) : FLinearColor(0.92f, 0.22f, 0.22f, 1.f), SP.X - 60.f, SP.Y, 120.f * FMath::Clamp(HP / MaxHP, 0.f, 1.f), 12.f);
		DrawText(FString::Printf(TEXT("%s (%.0f)%s"), *E->GetDisplayName(), HP, bStunned ? TEXT(" [STUNNED]") : TEXT("")), FLinearColor::White, SP.X - 64.f, SP.Y - 16.f, GEngine->GetSmallFont());
	}

	AComboPlayerCharacter* Player = Cast<AComboPlayerCharacter>(GetOwningPawn());
	const UComboAttributeSet* AS = Player ? Player->GetAttributeSet() : nullptr;
	const UAbilitySystemComponent* ASC = Player ? Player->GetAbilitySystemComponent() : nullptr;

	DrawRect(FLinearColor(0.04f, 0.06f, 0.1f, 0.84f), 20.f, 20.f, 520.f, 290.f);
	DrawText(TEXT("Demo05: Action Combo Combat (AbilityTask, GameplayEvent, Buffer, Cancel)"), FLinearColor(1.f, 0.65f, 0.25f, 1.f), 32.f, 28.f, GEngine->GetMediumFont());

	const float HP = AS ? AS->GetHealth() : 0.f;
	const float MaxHP = AS ? FMath::Max(AS->GetMaxHealth(), 1.f) : 140.f;
	DrawRect(FLinearColor(0.14f, 0.14f, 0.18f, 0.95f), 32.f, 56.f, 492.f, 18.f);
	DrawRect(FLinearColor(0.16f, 0.82f, 0.36f, 1.f), 32.f, 56.f, 492.f * FMath::Clamp(HP / MaxHP, 0.f, 1.f), 18.f);
	DrawText(FString::Printf(TEXT("Health: %.0f / %.0f  |  Combo Step: %d / 3  |  Buffered: %s"),
		HP, MaxHP, Player ? Player->GetCurrentComboStep() : 0, (Player && Player->HasBufferedAttack()) ? TEXT("YES") : TEXT("NO")),
		FLinearColor::White, 40.f, 57.f, GEngine->GetSmallFont());

	const bool bWindowOpen = ASC && ASC->HasMatchingGameplayTag(Demo05Tags::State_ComboWindow);
	DrawRect(bWindowOpen ? FLinearColor(0.2f, 0.88f, 0.35f, 0.9f) : FLinearColor(0.18f, 0.18f, 0.22f, 0.85f), 32.f, 82.f, 492.f, 22.f);
	DrawText(bWindowOpen ? TEXT("COMBO WINDOW OPEN! Press LMB (Next Hit) or RMB (Heavy Branch Finisher)!") : TEXT("Combo Window Closed (Press LMB to attack or buffer input)"),
		FLinearColor::White, 40.f, 85.f, GEngine->GetSmallFont());

	FGameplayTagContainer Owned;
	if (ASC) { ASC->GetOwnedGameplayTags(Owned); }
	DrawText(FString::Printf(TEXT("State Tags: %s"), Owned.IsEmpty() ? TEXT("(None)") : *Owned.ToStringSimple()), FLinearColor(1.f, 0.88f, 0.35f, 1.f), 32.f, 112.f, GEngine->GetSmallFont());
	DrawText(TEXT("LMB/1: 3-Hit Combo | RMB/2: Heavy Branch (in Window) | Shift/Space: Dodge Cancel | R: Restart"), FLinearColor(0.75f, 0.9f, 1.f, 1.f), 32.f, 132.f, GEngine->GetSmallFont());

	if (const AComboCombatGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<AComboCombatGameMode>() : nullptr)
	{
		float Y = 156.f;
		for (const FString& Line : GM->GetCombatLog())
		{
			DrawText(Line, FLinearColor(0.9f, 0.94f, 0.98f, 1.f), 32.f, Y, GEngine->GetSmallFont());
			Y += 17.f;
		}
		if (GM->GetMatchState() != EDemo05MatchState::InProgress)
		{
			const bool bWin = GM->GetMatchState() == EDemo05MatchState::Victory;
			const float BX = (Canvas->ClipX - 460.f) * 0.5f, BY = Canvas->ClipY * 0.32f;
			DrawRect(FLinearColor(0.03f, 0.04f, 0.08f, 0.9f), BX, BY, 460.f, 105.f);
			DrawText(bWin ? TEXT("VICTORY - COMBO MASTER!") : TEXT("DEFEAT - STAGGERED!"),
				bWin ? FLinearColor(0.25f, 0.95f, 0.45f, 1.f) : FLinearColor(1.f, 0.3f, 0.3f, 1.f), BX + 68.f, BY + 22.f, GEngine->GetLargeFont());
			DrawText(TEXT("Press [R] to restart"), FLinearColor::White, BX + 150.f, BY + 64.f, GEngine->GetMediumFont());
		}
	}
}
