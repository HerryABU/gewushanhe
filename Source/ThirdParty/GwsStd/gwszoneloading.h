// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include "gwsstdtypes.h"

#include <string>
#include <vector>
#include <set>
#include <map>
#include <cmath>
#include <cstdint>
#include <algorithm>

/**
 * 邻接拓扑预加载核心（纯 C++，零 UE 框架依赖）。
 * 从 UGwsZoneLoadingSubsystem 抽出：区块注册、邻接校验、待加载集合管理。
 * 用纯 FZoneEntry（不依赖壳层的 UE 结构体），壳层注册时做值语义转换。
 * 绝不生成 MC 式网格（需求 7.1）。委托广播留 UE 壳。
 */
namespace GwsZoneLoadingCore
{
	struct FZoneEntry
	{
		std::string ZoneId = GwsStdNone;
		std::vector<std::string> Neighbors;
		int32_t DefaultPriority = 0;
	};

	struct FCore
	{
		std::map<std::string, FZoneEntry> Zones;
		std::set<std::string> PendingPreloads;
	};

	/** 注册区块；空 id 或重复返回 false。 */
	bool RegisterZone(FCore& Core, const FZoneEntry& Entry);

	/** 请求预加载：必须按已配置邻接拓扑，不允许任意空间网格。 */
	bool RequestPreload(FCore& Core, std::string FromZoneId, std::string ToZoneId, int32_t Priority);

	/** 取消待加载。 */
	void CancelPreload(FCore& Core, std::string ZoneId);

	/** 取邻接列表（只读拷贝）。 */
	std::vector<std::string> GetNeighbors(const FCore& Core, std::string ZoneId);
}
