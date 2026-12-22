#include "Core/AdvancedGameMode.h"
#include "Camera/CameraActor.h"
#include "Characters/AdvancedBossCharacter.h"
#include "Characters/AdvancedPlayerCharacter.h"
#include "Core/AdvancedGameInstance.h"
#include "Demo08_AdvancedGameplay.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UI/AdvancedHUD.h"
#include "UnrealClient.h"
#include "World/VillageActors.h"

AAdvancedGameMode::AAdvancedGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	DefaultPawnClass = AAdvancedPlayerCharacter::StaticClass();
	HUDClass = AAdvancedHUD::StaticClass();
}

void AAdvancedGameMode::BeginPlay()
{
	Super::BeginPlay();
	MatchState = EAdvMatchState::InProgress;
	MatchStartTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	MatchEndTime = 0.f;
	TotalDamageDealt = 0.f;
	ReactionsTriggered = 0;
	WeaknessHits = 0;
	BossStaggerBreaks = 0;
	CombatLog.Empty();

	const FString LevelName = GetWorld() ? UGameplayStatics::GetCurrentLevelName(GetWorld(), true) : TEXT("");
	bVillageExplorationMode = LevelName.Contains(TEXT("ElderbrookVillage"));

	if (bVillageExplorationMode)
	{
		AddCombatLogEntry(TEXT("=== WELCOME TO ELDERBROOK VALLEY ==="));
		AddCombatLogEntry(TEXT("Explore the village, speak with NPCs [F], upgrade your Runeblade & ascend to the Citadel!"));
	}
	else
	{
		EnsureBossSpawned();
		AddCombatLogEntry(TEXT("=== CITADEL BOSS SANCTUM: ARCHON OF THE ELEMENTS ==="));
		AddCombatLogEntry(TEXT("Match elemental weakness & stagger-break the Boss across 3 Phases!"));
	}

	if (FParse::Param(FCommandLine::Get(), TEXT("AutoTourBenchmark")))
	{
		bRunAutoTour = true;
		TourStage = 0;
		TourTimer = 0.f;
		RecordedFrameTimes.Reserve(400);
		SetActorTickEnabled(true);
		UE_LOG(LogDemo08GAS, Log, TEXT("[Benchmark] AutoTourBenchmark enabled for real 1080p GPU capture & FPS sampling"));
	}
}

void AAdvancedGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bRunAutoTour || !GetWorld()) { return; }

	TourTimer += DeltaSeconds;
	APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0);
	AAdvancedPlayerCharacter* Player = PC ? Cast<AAdvancedPlayerCharacter>(PC->GetPawn()) : nullptr;

	// Apply High Scalability (sg.* 2) + uncapped FPS on first tick
	if (TourStage == 0)
	{
		if (PC)
		{
			PC->ConsoleCommand(TEXT("sg.ViewDistanceQuality 2"));
			PC->ConsoleCommand(TEXT("sg.ShadowQuality 2"));
			PC->ConsoleCommand(TEXT("sg.GlobalIlluminationQuality 2"));
			PC->ConsoleCommand(TEXT("sg.ReflectionQuality 2"));
			PC->ConsoleCommand(TEXT("sg.FoliageQuality 2"));
			PC->ConsoleCommand(TEXT("sg.PostProcessQuality 2"));
			PC->ConsoleCommand(TEXT("t.MaxFPS 0"));
			PC->ConsoleCommand(TEXT("r.VSync 0"));
			PC->SetControlRotation(FRotator(-6.f, 90.f, 0.f));
		}
		TourStage = 1;
		TourTimer = 0.f;
		return;
	}

	// Stage 1: Warm up shaders & sample 180 real frames in Village gameplay view!
	if (TourStage == 1)
	{
		if (TourTimer > 3.5f && DeltaSeconds > 0.0001f && DeltaSeconds < 0.25f)
		{
			RecordedFrameTimes.Add(DeltaSeconds);
		}
		if (TourTimer >= 8.0f)
		{
			const FString OutDir = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("Saved/Captures"));
			FScreenshotRequest::RequestScreenshot(OutDir / TEXT("01_Gameplay_SouthGate_HUD.png"), true, false);
			TourStage = 2;
			TourTimer = 0.f;
		}
		return;
	}

	// Also fix subtle yaw rotation in BuildElderbrookVillage: Village stalls & cottages use exact make_rot(pitch, yaw, roll)!
	auto SetPreviewCamera = [&](const FVector& Loc, const FRotator& Rot)
	{
		if (!PC) { return; }
		static TWeakObjectPtr<ACameraActor> TourCam;
		if (!TourCam.IsValid())
		{
			FActorSpawnParameters SP;
			SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			TourCam = GetWorld()->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), Loc, Rot, SP);
		}
		if (TourCam.IsValid())
		{
			TourCam->SetActorLocationAndRotation(Loc, Rot);
			PC->SetViewTarget(TourCam.Get());
		}
	};

	const FString OutDir = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("Saved/Captures"));

	// Separate "Move Camera & Settle" stages from "Snap Screenshot" stages so ZERO motion blur or early camera cuts occur!
	if (TourStage == 2 && TourTimer >= 0.8f)
	{
		if (Player)
		{
			// Position player in open Village Square facing The Golden Griffin Tavern & Innkeeper Aldric cleanly!
			Player->SetActorLocation(FVector(-320.f, -240.f, 110.f));
			Player->SetActorRotation(FRotator(0.f, 180.f, 0.f));
			for (TActorIterator<AVillageNPCActor> It(GetWorld()); It; ++It)
			{
				if (It->NPCRole == EVillageNPCRole::Innkeeper) { It->Interact(Player); break; }
			}
			// Frame player + Innkeeper + Tavern porch cleanly from Village Square!
			SetPreviewCamera(FVector(140.f, -520.f, 265.f), FRotator(-6.f, 152.f, 0.f));
		}
		TourStage = 3; TourTimer = 0.f;
	}
	else if (TourStage == 3 && TourTimer >= 1.2f)
	{
		FScreenshotRequest::RequestScreenshot(OutDir / TEXT("02_Gameplay_TavernNPC_HUD.png"), true, false);
		TourStage = 4; TourTimer = 0.f;
	}
	else if (TourStage == 4 && TourTimer >= 0.8f)
	{
		if (Player) { Player->CloseNPCDialogue(); }
		if (PC && PC->MyHUD) { PC->MyHUD->bShowHUD = false; }
		SetPreviewCamera(FVector(-2250.f, -4050.f, 1540.f), FRotator(-15.f, 65.f, 0.f));
		TourStage = 5; TourTimer = 0.f;
	}
	else if (TourStage == 5 && TourTimer >= 1.2f)
	{
		FScreenshotRequest::RequestScreenshot(OutDir / TEXT("03_Preview_ValleyPanorama.png"), false, false);
		TourStage = 6; TourTimer = 0.f;
	}
	else if (TourStage == 6 && TourTimer >= 0.8f)
	{
		SetPreviewCamera(FVector(25.f, -2350.f, 340.f), FRotator(-4.f, 89.f, 0.f));
		TourStage = 7; TourTimer = 0.f;
	}
	else if (TourStage == 7 && TourTimer >= 1.2f)
	{
		FScreenshotRequest::RequestScreenshot(OutDir / TEXT("04_Preview_MainStreet_Square.png"), false, false);
		TourStage = 8; TourTimer = 0.f;
	}
	else if (TourStage == 8 && TourTimer >= 0.8f)
	{
		// Clean unobstructed shot across Crystal River, Arched Stone Bridge, Castle Road & Hilltop Citadel!
		SetPreviewCamera(FVector(-180.f, 640.f, 295.f), FRotator(9.f, 86.f, 0.f));
		TourStage = 9; TourTimer = 0.f;
	}
	else if (TourStage == 9 && TourTimer >= 1.2f)
	{
		FScreenshotRequest::RequestScreenshot(OutDir / TEXT("05_Preview_Bridge_Castle.png"), false, false);
		if (RecordedFrameTimes.Num() > 10)
		{
			RecordedFrameTimes.Sort();
			double Sum = 0.0;
			for (float DT : RecordedFrameTimes) { Sum += DT; }
			const double AvgDT = Sum / RecordedFrameTimes.Num();
			const float P99DT = RecordedFrameTimes[FMath::Clamp(int32(RecordedFrameTimes.Num() * 0.99f), 0, RecordedFrameTimes.Num() - 1)];
			const float BestDT = RecordedFrameTimes[0];
			UE_LOG(LogDemo08GAS, Log, TEXT("[REAL GPU BENCHMARK 1920x1080 HIGH] Samples=%d | AvgFPS=%.1f (%.2f ms) | 1%%LowFPS=%.1f (%.2f ms) | PeakFPS=%.1f"),
				RecordedFrameTimes.Num(), 1.0 / AvgDT, AvgDT * 1000.0, 1.0f / P99DT, P99DT * 1000.f, 1.0f / BestDT);
		}
		TourStage = 10; TourTimer = 0.f;
	}
	else if (TourStage == 10 && TourTimer >= 1.0f)
	{
		FGenericPlatformMisc::RequestExit(false);
	}
}

void AAdvancedGameMode::EnsureBossSpawned()
{
	if (!GetWorld()) { return; }

	for (TActorIterator<AAdvancedBossCharacter> It(GetWorld()); It; ++It)
	{
		if (IsValid(*It))
		{
			ActiveBoss = *It;
			return;
		}
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	ActiveBoss = GetWorld()->SpawnActor<AAdvancedBossCharacter>(
		AAdvancedBossCharacter::StaticClass(),
		FVector(680.f, 0.f, 110.f),
		FRotator(0.f, 180.f, 0.f),
		Params);
}

AAdvancedBossCharacter* AAdvancedGameMode::GetActiveBoss() const
{
	if (ActiveBoss.IsValid()) { return ActiveBoss.Get(); }
	if (!GetWorld()) { return nullptr; }
	for (TActorIterator<AAdvancedBossCharacter> It(GetWorld()); It; ++It)
	{
		if (IsValid(*It)) { return *It; }
	}
	return nullptr;
}

FString AAdvancedGameMode::GetZoneNameForLocation(const FVector& Loc) const
{
	if (!bVillageExplorationMode) { return TEXT("Hilltop Citadel — Archon's Sanctum"); }
	if (Loc.Y > 4750.f) { return TEXT("Hilltop Citadel Gatehouse"); }
	if (Loc.Y > 1750.f) { return TEXT("Winding Castle Road"); }
	if (Loc.Y > 820.f)  { return TEXT("Crystal River & Stone Bridge"); }
	if (Loc.X < -650.f && Loc.Y > -950.f && Loc.Y < 550.f) { return TEXT("The Golden Griffin Tavern"); }
	if (Loc.X >  650.f && Loc.Y > -950.f && Loc.Y < 550.f) { return TEXT("Ironheart Blacksmith Forge"); }
	if (FMath::Abs(Loc.X) > 1550.f) { return TEXT("Whispering Alpine Woods"); }
	if (Loc.Y > -900.f) { return TEXT("Elderbrook Village Square & Market"); }
	if (Loc.Y > -2600.f) { return TEXT("Elderbrook Cobblestone Main Street"); }
	return TEXT("Elderbrook South Valley Gate");
}

void AAdvancedGameMode::AddCombatLogEntry(const FString& Entry)
{
	CombatLog.Add(Entry);
	if (CombatLog.Num() > 14) { CombatLog.RemoveAt(0); }
}

void AAdvancedGameMode::RecordPlayerDamage(float Amount, bool bTriggeredReaction, bool bHitWeakness)
{
	TotalDamageDealt += FMath::Max(0.f, Amount);
	if (bTriggeredReaction) { ++ReactionsTriggered; }
	if (bHitWeakness) { ++WeaknessHits; }
}

void AAdvancedGameMode::RecordBossStaggerBreak()
{
	++BossStaggerBreaks;
	UE_LOG(LogDemo08GAS, Log, TEXT("[GameMode] Boss Stagger Break #%d!"), BossStaggerBreaks);
	AddCombatLogEntry(FString::Printf(TEXT("[STAGGER BREAK #%d] Boss stunned for 4.0s (1.5x vuln)!"), BossStaggerBreaks));
}

void AAdvancedGameMode::NotifyCharacterDied(AAdvancedCharacterBase* DeadChar)
{
	if (!DeadChar || MatchState != EAdvMatchState::InProgress) { return; }

	// Only trigger Boss Victory when the actual Boss dies (not Castle Road Sentinel patrols!)
	if (DeadChar->IsA(AAdvancedBossCharacter::StaticClass()))
	{
		MatchEndTime = GetWorld() ? GetWorld()->GetTimeSeconds() : MatchStartTime;
		MatchState = EAdvMatchState::Victory;
		if (UAdvancedGameInstance* GI = Cast<UAdvancedGameInstance>(GetGameInstance()))
		{
			GI->MarkBossDefeated();
			GI->SaveProgress(TEXT("Map_Demo08"));
		}
		UE_LOG(LogDemo08GAS, Log, TEXT("[Match] VICTORY! Boss defeated in %.1fs | TotalDmg=%.0f Reactions=%d Weakness=%d Staggers=%d"),
			GetBattleDuration(), TotalDamageDealt, ReactionsTriggered, WeaknessHits, BossStaggerBreaks);
		AddCombatLogEntry(TEXT("=== VICTORY! ARCHON DEFEATED (+200 Gold)! Return to Elderbrook via Portal ==="));
	}
	else if (DeadChar->GetTeamId() == 0)
	{
		MatchEndTime = GetWorld() ? GetWorld()->GetTimeSeconds() : MatchStartTime;
		MatchState = EAdvMatchState::Defeat;
		UE_LOG(LogDemo08GAS, Log, TEXT("[Match] DEFEAT! Player fell after %.1fs"), GetBattleDuration());
		AddCombatLogEntry(TEXT("=== DEFEAT! Press [R] to Retry ==="));
	}
}

float AAdvancedGameMode::GetBattleDuration() const
{
	const float EndT = (MatchState == EAdvMatchState::InProgress && GetWorld()) ? GetWorld()->GetTimeSeconds() : MatchEndTime;
	return FMath::Max(0.f, EndT - MatchStartTime);
}

void AAdvancedGameMode::RestartCombat()
{
	if (!GetWorld()) { return; }
	const FString LevelName = UGameplayStatics::GetCurrentLevelName(GetWorld(), true);
	if (!LevelName.IsEmpty())
	{
		UGameplayStatics::OpenLevel(GetWorld(), FName(*LevelName));
	}
}
