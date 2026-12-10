// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "core/gwsworldrouter.h"
#include "core/gwsworldregistry.h"

bool GwsWorldRouterCore::OpenWorld(FCore& Core, const TArray<FGwsWorldDescriptor>& Worlds,
	FName WorldId, FName EntryPointId, const FGwsTransitionData& Transition)
{
	const FGwsWorldDescriptor* Descriptor = GwsWorldRegistryCore::FindWorld(Worlds, WorldId);
	if (!Descriptor || !Descriptor->bEnabled)
	{
		return false;
	}
	// 山河卷只能进下世界（需求 3.2 / 9.2.1）。
	if (EntryPointId == TEXT("shanhe-scroll") && Descriptor->WorldType != EGwsWorldType::Lower)
	{
		return false;
	}
	// 超世界本期预留，不可进入。
	if (Descriptor->WorldType == EGwsWorldType::Meta)
	{
		return false;
	}
	// 切换载荷必须携带全局时间锚点，禁止重置时间。
	if (Transition.JulianDayAtSwitch <= 0.0)
	{
		return false;
	}
	Core.CurrentWorldId = WorldId;   // 纯状态更新；委托广播由 UE 壳负责
	return true;
}
