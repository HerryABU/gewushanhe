// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include "core_types.h"

#include <string>
#include <vector>
#include <map>
#include <cmath>
#include <cstdint>
#include <algorithm>
#include "types.h"

/**
 * 世界注册表判定逻辑（纯 C++ 层，零 UE 框架依赖）。
 * 从 UE shell(DataAsset) 抽出：查找/校验；JSON 解析与序列化留 UE 薄壳。
 * DataAsset 的 Worlds 数组作为值语义传入本核心。见 docs/architecture-pure-core.md。
 */
namespace Worlds
{
	/** 按 id 查找（只读指针）；未找到 nullptr。 */
	const FWorldDescriptor* FindWorld(
		const std::vector<FWorldDescriptor>& Worlds, std::string WorldId);

	/** 按 id 拷贝查找。 */
	bool TryGetWorld(const std::vector<FWorldDescriptor>& Worlds,
		std::string WorldId, FWorldDescriptor& OutWorld);

	/** 校验：必填 id / 重复 / 下世界 earth 地理 / meta-world 本期禁用。 */
	bool Validate(const std::vector<FWorldDescriptor>& Worlds, std::string& OutError);
}
