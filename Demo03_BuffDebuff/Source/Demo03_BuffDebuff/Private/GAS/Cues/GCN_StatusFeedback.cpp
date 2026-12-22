#include "GAS/Cues/GCN_StatusFeedback.h"
#include "Characters/BuffDebuffCharacterBase.h"
#include "Core/Demo03GameplayTags.h"
#include "DrawDebugHelpers.h"

UGCN_StatusFeedback::UGCN_StatusFeedback()
{
	GameplayCueTag = Demo03Tags::GameplayCue_Status_Poison;
}

bool UGCN_StatusFeedback::OnExecute_Implementation(AActor* MyTarget, const FGameplayCueParameters& Parameters) const
{
	if (ABuffDebuffCharacterBase* Char = Cast<ABuffDebuffCharacterBase>(MyTarget))
	{
		Char->OnGameplayCueVisualFeedback(Parameters.OriginalTag);
		if (UWorld* World = Char->GetWorld())
		{
			DrawDebugSphere(World, Char->GetActorLocation() + FVector(0.f, 0.f, 40.f), 75.f, 10, FColor::Green, false, 0.4f, 0, 2.f);
		}
	}
	return true;
}
