#include "UI/MPCombatHUD.h"
#include "AbilitySystemComponent.h"
#include "Characters/MPCombatCharacter.h"
#include "Core/MPCombatGameState.h"
#include "Core/MPCombatPlayerState.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "GAS/Attributes/MPCombatAttributeSet.h"

static FString NetModeToStr(ENetMode Mode)
{
	switch (Mode)
	{
	case NM_Standalone: return TEXT("Standalone");
	case NM_DedicatedServer: return TEXT("DedicatedServer");
	case NM_ListenServer: return TEXT("ListenServer");
	case NM_Client: return TEXT("Client");
	default: return TEXT("Unknown");
	}
}

static FString RoleToStr(ENetRole Role)
{
	switch (Role)
	{
	case ROLE_Authority: return TEXT("Authority");
	case ROLE_AutonomousProxy: return TEXT("AutonomousProxy");
	case ROLE_SimulatedProxy: return TEXT("SimulatedProxy");
	default: return TEXT("None");
	}
}

void AMPCombatHUD::DrawHUD()
{
	Super::DrawHUD();
	if (!Canvas || !GetWorld()) { return; }

	// Overhead replicated HP & Role for all other characters
	for (TActorIterator<AMPCombatCharacter> It(GetWorld()); It; ++It)
	{
		const AMPCombatCharacter* C = *It;
		if (!IsValid(C) || C == GetOwningPawn()) { continue; }
		const FVector SP = Project(C->GetActorLocation() + FVector(0.f, 0.f, 130.f));
		if (SP.Z <= 0.f) { continue; }
		const UMPCombatAttributeSet* AS = C->GetAttributeSet();
		const float HP = AS ? AS->GetHealth() : 0.f;
		const float MaxHP = AS ? FMath::Max(AS->GetMaxHealth(), 1.f) : 120.f;
		DrawRect(FLinearColor(0.05f, 0.05f, 0.07f, 0.85f), SP.X - 66.f, SP.Y - 2.f, 132.f, 16.f);
		DrawRect(FLinearColor(0.95f, 0.25f, 0.25f, 1.f), SP.X - 64.f, SP.Y, 128.f * FMath::Clamp(HP / MaxHP, 0.f, 1.f), 12.f);
		DrawText(FString::Printf(TEXT("HP:%.0f [%s]"), HP, *RoleToStr(C->GetLocalRole())), FLinearColor::White, SP.X - 64.f, SP.Y - 16.f, GEngine->GetSmallFont());
	}

	AMPCombatCharacter* LocalChar = Cast<AMPCombatCharacter>(GetOwningPawn());
	const AMPCombatPlayerState* PS = LocalChar ? LocalChar->GetPlayerState<AMPCombatPlayerState>() : nullptr;
	const UMPCombatAttributeSet* AS = LocalChar ? LocalChar->GetAttributeSet() : nullptr;

	DrawRect(FLinearColor(0.04f, 0.06f, 0.1f, 0.85f), 20.f, 20.f, 540.f, 250.f);
	DrawText(TEXT("Demo07: Multiplayer GAS Combat (PlayerState ASC, Mixed Rep, Prediction)"), FLinearColor(0.35f, 0.9f, 1.f, 1.f), 32.f, 28.f, GEngine->GetMediumFont());

	DrawText(FString::Printf(TEXT("NetMode: %s  |  Pawn Role: %s  |  ASC Owner: %s"),
		*NetModeToStr(GetWorld()->GetNetMode()),
		LocalChar ? *RoleToStr(LocalChar->GetLocalRole()) : TEXT("None"),
		*GetNameSafe(PS)),
		FLinearColor(1.f, 0.85f, 0.35f, 1.f), 32.f, 56.f, GEngine->GetSmallFont());

	if (AS)
	{
		const float HP = AS->GetHealth(), MaxHP = FMath::Max(AS->GetMaxHealth(), 1.f);
		const float MP = AS->GetMana(), MaxMP = FMath::Max(AS->GetMaxMana(), 1.f);
		const float SP = AS->GetStamina(), MaxSP = FMath::Max(AS->GetMaxStamina(), 1.f);

		DrawRect(FLinearColor(0.14f, 0.14f, 0.18f, 0.95f), 32.f, 80.f, 512.f, 18.f);
		DrawRect(FLinearColor(0.16f, 0.82f, 0.36f, 1.f), 32.f, 80.f, 512.f * FMath::Clamp(HP / MaxHP, 0.f, 1.f), 18.f);
		DrawText(FString::Printf(TEXT("Replicated Health: %.0f / %.0f"), HP, MaxHP), FLinearColor::White, 40.f, 81.f, GEngine->GetSmallFont());

		DrawRect(FLinearColor(0.14f, 0.14f, 0.18f, 0.95f), 32.f, 104.f, 250.f, 16.f);
		DrawRect(FLinearColor(0.2f, 0.5f, 0.98f, 1.f), 32.f, 104.f, 250.f * FMath::Clamp(MP / MaxMP, 0.f, 1.f), 16.f);
		DrawText(FString::Printf(TEXT("Mana: %.0f"), MP), FLinearColor::White, 40.f, 104.f, GEngine->GetSmallFont());

		DrawRect(FLinearColor(0.14f, 0.14f, 0.18f, 0.95f), 294.f, 104.f, 250.f, 16.f);
		DrawRect(FLinearColor(0.95f, 0.72f, 0.15f, 1.f), 294.f, 104.f, 250.f * FMath::Clamp(SP / MaxSP, 0.f, 1.f), 16.f);
		DrawText(FString::Printf(TEXT("Stamina: %.0f"), SP), FLinearColor::White, 302.f, 104.f, GEngine->GetSmallFont());
	}

	if (PS)
	{
		DrawText(FString::Printf(TEXT("Kills: %d  |  Deaths: %d  (Persists on PlayerState across respawn!)"), PS->GetKillCount(), PS->GetDeathCount()),
			FLinearColor(0.7f, 1.f, 0.75f, 1.f), 32.f, 130.f, GEngine->GetSmallFont());
	}

	DrawText(TEXT("LMB/1: Predicted Bolt (-15 MP, ServerAuth Hit) | Shift/2: Predicted Dash | Q/3: ServerOnly Heal"),
		FLinearColor(0.8f, 0.92f, 1.f, 1.f), 32.f, 154.f, GEngine->GetSmallFont());

	if (const AMPCombatGameState* GS = GetWorld()->GetGameState<AMPCombatGameState>())
	{
		DrawText(FString::Printf(TEXT("Server Event: %s  |  Players Connected: %d"), *GS->LastServerEvent, GS->PlayerArray.Num()),
			FLinearColor::White, 32.f, 180.f, GEngine->GetSmallFont());
		if (GS->CombatMatchState == EDemo07MatchState::MatchOver)
		{
			const float BX = (Canvas->ClipX - 460.f) * 0.5f, BY = Canvas->ClipY * 0.32f;
			DrawRect(FLinearColor(0.03f, 0.04f, 0.08f, 0.92f), BX, BY, 460.f, 100.f);
			DrawText(FString::Printf(TEXT("MATCH OVER - WINNER: %s!"), *GS->WinningPlayerName), FLinearColor(0.25f, 0.95f, 0.45f, 1.f), BX + 40.f, BY + 36.f, GEngine->GetLargeFont());
		}
	}
}
