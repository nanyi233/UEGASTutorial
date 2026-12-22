#include "GAS/AdvancedEffectContext.h"

bool FAdvancedEffectContext::NetSerialize(FArchive& Ar, UPackageMap* Map, bool& bOutSuccess)
{
	bool bBase = true;
	Super::NetSerialize(Ar, Map, bBase);

	uint8 Bits = 0;
	if (Ar.IsSaving())
	{
		if (ElementTag.IsValid()) { Bits |= 1 << 0; }
		if (ReactionTag.IsValid()) { Bits |= 1 << 1; }
		if (bHitWeakness) { Bits |= 1 << 2; }
	}
	Ar.SerializeBits(&Bits, 3);
	if (Bits & (1 << 0)) { ElementTag.NetSerialize(Ar, Map, bOutSuccess); }
	if (Bits & (1 << 1)) { ReactionTag.NetSerialize(Ar, Map, bOutSuccess); }
	if (Ar.IsLoading()) { bHitWeakness = (Bits & (1 << 2)) != 0; }

	bOutSuccess = bBase;
	return true;
}
