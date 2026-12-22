#include "GAS/ElementalEffectContext.h"

bool FElementalGameplayEffectContext::NetSerialize(FArchive& Ar, UPackageMap* Map, bool& bOutSuccess)
{
	bool bBaseSuccess = true;
	Super::NetSerialize(Ar, Map, bBaseSuccess);

	uint8 RepBits = 0;
	if (Ar.IsSaving())
	{
		if (ElementTag.IsValid()) { RepBits |= 1 << 0; }
		if (ReactionTag.IsValid()) { RepBits |= 1 << 1; }
		if (bTriggeredReaction) { RepBits |= 1 << 2; }
	}

	Ar.SerializeBits(&RepBits, 3);

	if (RepBits & (1 << 0)) { ElementTag.NetSerialize(Ar, Map, bOutSuccess); }
	if (RepBits & (1 << 1)) { ReactionTag.NetSerialize(Ar, Map, bOutSuccess); }
	if (Ar.IsLoading()) { bTriggeredReaction = (RepBits & (1 << 2)) != 0; }

	bOutSuccess = bBaseSuccess;
	return true;
}
