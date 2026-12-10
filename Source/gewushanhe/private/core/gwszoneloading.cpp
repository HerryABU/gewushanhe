// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "core/gwszoneloading.h"

bool GwsZoneLoadingCore::RegisterZone(FCore& Core, const FZoneEntry& Entry)
{
	if (Entry.ZoneId.IsNone() || Core.Zones.Contains(Entry.ZoneId))
	{
		return false;
	}
	Core.Zones.Add(Entry.ZoneId, Entry);
	return true;
}

bool GwsZoneLoadingCore::RequestPreload(FCore& Core, FName FromZoneId, FName ToZoneId, int32 Priority)
{
	const FZoneEntry* From = Core.Zones.Find(FromZoneId);
	const FZoneEntry* To = Core.Zones.Find(ToZoneId);
	if (!From || !To || FromZoneId == ToZoneId)
	{
		return false;
	}
	// 只能按配置的邻接拓扑预加载，禁止任意空间网格（需求 7.1/7.2）。
	if (!From->Neighbors.Contains(ToZoneId))
	{
		return false;
	}
	(void)Priority;   // 优先级由平台资产加载器处理，核心只维护集合
	Core.PendingPreloads.Add(ToZoneId);
	return true;
}

void GwsZoneLoadingCore::CancelPreload(FCore& Core, FName ZoneId)
{
	Core.PendingPreloads.Remove(ZoneId);
}

TArray<FName> GwsZoneLoadingCore::GetNeighbors(const FCore& Core, FName ZoneId)
{
	if (const FZoneEntry* Entry = Core.Zones.Find(ZoneId))
	{
		return Entry->Neighbors;
	}
	return TArray<FName>();
}
