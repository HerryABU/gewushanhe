// Copyright HerryABU. All Rights Reserved.

#include "loading/gwszoneloadingsubsystem.h"

// 薄壳：USTRUCT -> 纯核心值语义转换；判定逻辑在 GwsZoneLoadingCore。
bool UGwsZoneLoadingSubsystem::RegisterZone(const FGwsZoneLoadEntry& Entry)
{
	GwsZoneLoadingCore::FZoneEntry CoreEntry;
	CoreEntry.ZoneId = Entry.ZoneId;
	CoreEntry.Neighbors = Entry.Neighbors;
	CoreEntry.DefaultPriority = Entry.DefaultPriority;
	return GwsZoneLoadingCore::RegisterZone(LoadingCore, CoreEntry);
}

bool UGwsZoneLoadingSubsystem::RequestPreload(FName FromZoneId, FName ToZoneId, int32 Priority)
{
	if (!GwsZoneLoadingCore::RequestPreload(LoadingCore, FromZoneId, ToZoneId, Priority))
	{
		return false;
	}
	OnPreloadRequested.Broadcast(ToZoneId);   // 委托广播是 UE 壳职责
	return true;
}

void UGwsZoneLoadingSubsystem::CancelPreload(FName ZoneId)
{
	GwsZoneLoadingCore::CancelPreload(LoadingCore, ZoneId);
}

TArray<FName> UGwsZoneLoadingSubsystem::GetNeighbors(FName ZoneId) const
{
	return GwsZoneLoadingCore::GetNeighbors(LoadingCore, ZoneId);
}
