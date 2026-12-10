// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include "CoreMinimal.h"

/**
 * 邻接拓扑预加载核心（纯 C++，零 UE 框架依赖）。
 * 从 UGwsZoneLoadingSubsystem 抽出：区块注册、邻接校验、待加载集合管理。
 * 用纯 FZoneEntry（不依赖壳层的 USTRUCT），壳层注册时做值语义转换。
 * 绝不生成 MC 式网格（需求 7.1）。委托广播留 UE 壳。
 */
namespace GwsZoneLoadingCore
{
	struct FZoneEntry
	{
		FName ZoneId = NAME_None;
		TArray<FName> Neighbors;
		int32 DefaultPriority = 0;
	};

	struct FCore
	{
		TMap<FName, FZoneEntry> Zones;
		TSet<FName> PendingPreloads;
	};

	/** 注册区块；空 id 或重复返回 false。 */
	GEWUSHANHE_API bool RegisterZone(FCore& Core, const FZoneEntry& Entry);

	/** 请求预加载：必须按已配置邻接拓扑，不允许任意空间网格。 */
	GEWUSHANHE_API bool RequestPreload(FCore& Core, FName FromZoneId, FName ToZoneId, int32 Priority);

	/** 取消待加载。 */
	GEWUSHANHE_API void CancelPreload(FCore& Core, FName ZoneId);

	/** 取邻接列表（只读拷贝）。 */
	GEWUSHANHE_API TArray<FName> GetNeighbors(const FCore& Core, FName ZoneId);
}
