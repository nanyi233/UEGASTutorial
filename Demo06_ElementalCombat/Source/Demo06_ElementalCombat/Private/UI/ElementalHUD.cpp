#include "UI/ElementalHUD.h"
#include "AbilitySystemComponent.h"
#include "Characters/ElementalEnemyCharacter.h"
#include "Characters/ElementalPlayerCharacter.h"
#include "Core/Demo06GameplayTags.h"
#include "Core/ElementalGameMode.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "GAS/Attributes/ElementalAttributeSet.h"

void AElementalHUD::DrawHUD()
{
	Super::DrawHUD();
	if (!Canvas) { return; }

	for (TActorIterator<AElementalEnemyCharacter> It(GetWorld()); It; ++It)
	{
		const AElementalEnemyCharacter* E = *It;
		if (!IsValid(E)) { continue; }
		const FVector SP = Project(E->GetActorLocation() + FVector(0.f, 0.f, 130.f));
		if (SP.Z <= 0.f) { continue; }
		const UElementalAttributeSet* EAS = E->GetAttributeSet();
		const UAbilitySystemComponent* EASC = E->GetAbilitySystemComponent();
		const float HP = EAS ? EAS->GetHealth() : 0.f;
		const float MaxHP = EAS ? FMath::Max(EAS->GetMaxHealth(), 1.f) : 180.f;

		FString Aura = TEXT("");
		FLinearColor BarCol(0.9f, 0.25f, 0.25f, 1.f);
		if (EASC->HasMatchingGameplayTag(Demo06Tags::Status_Element_Frozen)) { Aura = TEXT(" [FROZEN]"); BarCol = FLinearColor(0.25f, 0.85f, 1.f, 1.f); }
		else if (EASC->HasMatchingGameplayTag(Demo06Tags::Status_Element_Burning)) { Aura = TEXT(" [BURNING]"); BarCol = FLinearColor(1.f, 0.45f, 0.1f, 1.f); }
		else if (EASC->HasMatchingGameplayTag(Demo06Tags::Status_Element_Shocked)) { Aura = TEXT(" [SHOCKED]"); BarCol = FLinearColor(0.75f, 0.35f, 1.f, 1.f); }

		DrawRect(FLinearColor(0.05f, 0.05f, 0.07f, 0.85f), SP.X - 66.f, SP.Y - 2.f, 132.f, 16.f);
		DrawRect(BarCol, SP.X - 64.f, SP.Y, 128.f * FMath::Clamp(HP / MaxHP, 0.f, 1.f), 12.f);
		DrawText(FString::Printf(TEXT("%s (%.0f)%s"), *E->GetDisplayName(), HP, *Aura), FLinearColor::White, SP.X - 68.f, SP.Y - 16.f, GEngine->GetSmallFont());
	}

	AElementalPlayerCharacter* Player = Cast<AElementalPlayerCharacter>(GetOwningPawn());
	const UElementalAttributeSet* AS = Player ? Player->GetAttributeSet() : nullptr;

	DrawRect(FLinearColor(0.04f, 0.06f, 0.1f, 0.84f), 20.f, 20.f, 540.f, 285.f);
	DrawText(TEXT("Demo06: Elemental Combat — TargetData & Custom GE Context (UE 5.8)"), FLinearColor(0.45f, 0.85f, 1.f, 1.f), 32.f, 28.f, GEngine->GetMediumFont());

	const float HP = AS ? AS->GetHealth() : 0.f;
	const float MaxHP = AS ? FMath::Max(AS->GetMaxHealth(), 1.f) : 180.f;
	DrawRect(FLinearColor(0.14f, 0.14f, 0.18f, 0.95f), 32.f, 56.f, 512.f, 18.f);
	DrawRect(FLinearColor(0.16f, 0.82f, 0.36f, 1.f), 32.f, 56.f, 512.f * FMath::Clamp(HP / MaxHP, 0.f, 1.f), 18.f);
	DrawText(FString::Printf(TEXT("Health: %.0f / %.0f"), HP, MaxHP), FLinearColor::White, 40.f, 57.f, GEngine->GetSmallFont());

	DrawText(TEXT("LMB/1: Fireball (Fire)  |  RMB/2: FrostNova (Ice)  |  Q/3: ChainLightning  |  R: Restart"), FLinearColor(0.8f, 0.92f, 1.f, 1.f), 32.f, 84.f, GEngine->GetSmallFont());
	DrawText(TEXT("Reactions: Fire+Frozen=MELT(2.0x+Thaw) | Fire+Shock=OVERLOAD(1.75x) | Ice+Shock=SUPERCONDUCT(1.5x+Shred)"), FLinearColor(1.f, 0.85f, 0.35f, 1.f), 32.f, 106.f, GEngine->GetSmallFont());

	if (const AElementalGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<AElementalGameMode>() : nullptr)
	{
		float Y = 136.f;
		for (const FString& Line : GM->GetCombatLog())
		{
			DrawText(Line, FLinearColor(0.9f, 0.94f, 0.98f, 1.f), 32.f, Y, GEngine->GetSmallFont());
			Y += 17.f;
		}
		if (GM->GetMatchState() != EDemo06MatchState::InProgress)
		{
			const bool bWin = GM->GetMatchState() == EDemo06MatchState::Victory;
			const float BX = (Canvas->ClipX - 460.f) * 0.5f, BY = Canvas->ClipY * 0.32f;
			DrawRect(FLinearColor(0.03f, 0.04f, 0.08f, 0.9f), BX, BY, 460.f, 105.f);
			DrawText(bWin ? TEXT("VICTORY - ELEMENTAL MASTER!") : TEXT("DEFEAT - OVERWHELMED!"),
				bWin ? FLinearColor(0.25f, 0.95f, 0.45f, 1.f) : FLinearColor(1.f, 0.3f, 0.3f, 1.f), BX + 48.f, BY + 22.f, GEngine->GetLargeFont());
			DrawText(TEXT("Press [R] to restart"), FLinearColor::White, BX + 150.f, BY + 64.f, GEngine->GetMediumFont());
		}
	}
}
