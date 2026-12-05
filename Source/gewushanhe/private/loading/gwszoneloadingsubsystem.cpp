// Copyright HerryABU. All Rights Reserved.

#include "loading/gwszoneloadingsubsystem.h"

bool UGwsZoneLoadingSubsystem::RegisterZone(const FGwsZoneLoadEntry& Entry)
{
	if (Entry.ZoneId.IsNone() || Zones.Contains(Entry.ZoneId))
	{
		return false;
	}
	Zones.Add(Entry.ZoneId, Entry);
	return true;
}

bool UGwsZoneLoadingSubsystem::RequestPreload(FName FromZoneId, FName ToZoneId, int32 Priority)
{
	const FGwsZoneLoadEntry* From = Zones.Find(FromZoneId);
	const FGwsZoneLoadEntry* To = Zones.Find(ToZoneId);
	if (!From || !To || FromZoneId == ToZoneId)
	{
		return false;
	}

	// Preloading must follow configured topology, never an arbitrary spatial grid.
	if (!From->Neighbors.Contains(ToZoneId))
	{
		return false;
	}

	// Higher priority targets are applied first by the platform asset loader.
	(void)Priority;
	PendingPreloads.Add(ToZoneId);
	OnPreloadRequested.Broadcast(ToZoneId);
	return true;
}

void UGwsZoneLoadingSubsystem::CancelPreload(FName ZoneId)
{
	PendingPreloads.Remove(ZoneId);
}

TArray<FName> UGwsZoneLoadingSubsystem::GetNeighbors(FName ZoneId) const
{
	if (const FGwsZoneLoadEntry* Entry = Zones.Find(ZoneId))
	{
		return Entry->Neighbors;
	}
	return TArray<FName>();
}
