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
#include "gwstypes.h"   // data protocol structs only (value semantics)

/**
 * 门核心判定逻辑（纯 C++ 层，零 UE 框架依赖）。
 * 从 UGwsDoorCoreSubsystem 抽出：状态容器 + 注册校验 + 通行判定 + 计数。
 * JSON 解析/文件读取/委托广播留在 UE 薄壳（壳层调本核心的 Register/TryGet）。
 *
 * 见 docs/architecture-pure-core.md：只允许 标准 C++ 基础类型，禁止反射宏/
 * 引擎表现层模块Engine 依赖。UE6 迁移可直接搬走本文件。
 */
namespace GwsDoorCore
{
	/** 门核心状态（无 UObject 生命周期）。 */
	struct FCore
	{
		std::map<std::string, FGwsDoorSpec> Doors;
	};

	/** 注册门：校验必填字段 / 山河卷目标 / 传送门大洲 / 重复；成功入表。 */
	bool Register(FCore& Core, const FGwsDoorSpec& Spec);

	/** 按 id 查门（只读拷贝）。 */
	bool TryGet(const FCore& Core, std::string DoorId, FGwsDoorSpec& OutSpec);

	/** 当前世界能否通行该门（单向/双向）。 */
	bool CanTraverse(const FCore& Core, std::string DoorId, std::string CurrentWorldId);

	/** portal 类型门数量（49 传送门校验用）。 */
	int32_t GetPortalCount(const FCore& Core);

	/** 门总数。 */
	int32_t GetDoorCount(const FCore& Core);
}
