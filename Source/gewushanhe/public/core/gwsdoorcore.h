// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include "CoreMinimal.h"
#include "gwstypes.h"   // data protocol structs only (value semantics)

/**
 * 门核心判定逻辑（纯 C++ 层，零 UE 框架依赖）。
 * 从 UGwsDoorCoreSubsystem 抽出：状态容器 + 注册校验 + 通行判定 + 计数。
 * JSON 解析/文件读取/委托广播留在 UE 薄壳（壳层调本核心的 Register/TryGet）。
 *
 * 见 docs/architecture-pure-core.md：只允许 CoreMinimal 值类型，禁止 UCLASS/USTRUCT/UFUNCTION/
 * GameFramework/Widgets/Subsystems/UObject/Engine 依赖。UE6 迁移可直接搬走本文件。
 */
namespace GwsDoorCore
{
	/** 门核心状态（无 UObject 生命周期）。 */
	struct FCore
	{
		TMap<FName, FGwsDoorSpec> Doors;
	};

	/** 注册门：校验必填字段 / 山河卷目标 / 传送门大洲 / 重复；成功入表。 */
	GEWUSHANHE_API bool Register(FCore& Core, const FGwsDoorSpec& Spec);

	/** 按 id 查门（只读拷贝）。 */
	GEWUSHANHE_API bool TryGet(const FCore& Core, FName DoorId, FGwsDoorSpec& OutSpec);

	/** 当前世界能否通行该门（单向/双向）。 */
	GEWUSHANHE_API bool CanTraverse(const FCore& Core, FName DoorId, FName CurrentWorldId);

	/** portal 类型门数量（49 传送门校验用）。 */
	GEWUSHANHE_API int32 GetPortalCount(const FCore& Core);

	/** 门总数。 */
	GEWUSHANHE_API int32 GetDoorCount(const FCore& Core);
}
