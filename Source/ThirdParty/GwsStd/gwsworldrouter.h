// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include "gwsstdtypes.h"

#include <string>
#include <vector>
#include <map>
#include <cmath>
#include <cstdint>
#include <algorithm>
#include "gwstypes.h"

/**
 * 世界路由判定逻辑（纯 C++ 层，零 UE 框架依赖）。
 * 从 UGwsWorldRouterSubsystem 抽出：OpenWorld 的校验规则 + 当前世界状态。
 * UE 壳负责 Registry(UObject) 引用、委托广播、蓝图；本核心只接收世界描述数组做判定。
 * 见 docs/architecture-pure-core.md。
 */
namespace GwsWorldRouterCore
{
	/** 路由状态（无 UObject）。 */
	struct FCore
	{
		std::string CurrentWorldId = GwsStdNone;
	};

	/**
	 * 校验并（成功时）更新当前世界。
	 * @param Worlds  世界描述数组（来自注册表的 Worlds，值语义）
	 * @param WorldId 目标世界
	 * @param EntryPointId 入口点（shanhe-scroll 只能进下世界）
	 * @param Transition 切换载荷（必须携带有效 JulianDay，禁止时间重置）
	 * @return 通过校验返回 true 并更新 Core.CurrentWorldId
	 */
	bool OpenWorld(FCore& Core, const std::vector<FGwsWorldDescriptor>& Worlds,
		std::string WorldId, std::string EntryPointId, const FGwsTransitionData& Transition);
}
