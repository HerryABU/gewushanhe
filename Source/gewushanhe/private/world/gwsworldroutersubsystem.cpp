// Copyright HerryABU. All Rights Reserved.

#include "world/gwsworldroutersubsystem.h"
#include "world/gwsworldregistry.h"

void UGwsWorldRouterSubsystem::SetRegistry(const UGwsWorldRegistry* InRegistry)
{
	Registry = const_cast<UGwsWorldRegistry*>(InRegistry);
}

bool UGwsWorldRouterSubsystem::OpenWorld(FName WorldId, FName EntryPointId, const FGwsTransitionData& TransitionData)
{
	if (!Registry)
	{
		return false;
	}

	const FGwsWorldDescriptor* Descriptor = Registry->FindWorld(WorldId);
	if (!Descriptor || !Descriptor->bEnabled)
	{
		return false;
	}

	// Shanhe-scroll is a lower-world item only (requirements 3.2 / 9.2.1).
	if (EntryPointId == TEXT("shanhe-scroll") && Descriptor->WorldType != EGwsWorldType::Lower)
	{
		return false;
	}

	// meta-world is a reserved slot and cannot be entered.
	if (Descriptor->WorldType == EGwsWorldType::Meta)
	{
		return false;
	}

	// The transition payload must carry the global time anchor; no reset allowed.
	if (TransitionData.JulianDayAtSwitch <= 0.0)
	{
		return false;
	}

	OnWorldLoadRequested.Broadcast(WorldId, EntryPointId);
	const FName PreviousWorldId = CurrentWorldId;
	CurrentWorldId = WorldId;
	OnWorldChanged.Broadcast(PreviousWorldId, CurrentWorldId);
	return true;
}
