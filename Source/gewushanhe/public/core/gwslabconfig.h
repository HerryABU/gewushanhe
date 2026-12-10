// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include "CoreMinimal.h"
#include "lab/gwslabtypes.h"   // data protocol structs (value semantics)

/**
 * 实验室参数状态核心（纯 C++，零 UE 框架依赖）。
 * 从 UGwsLabConfigSubsystem 抽出按世界存储的参数读写；Config 文件读取/生命周期留 UE 壳。
 * 见 docs/architecture-pure-core.md。
 */
namespace GwsLabConfigCore
{
	struct FCore
	{
		TMap<FName, FGwsLabParameters> ParametersByWorld;
	};

	GEWUSHANHE_API bool GetParameters(const FCore& Core, FName WorldId, FGwsLabParameters& OutParameters);
	GEWUSHANHE_API void SetParameters(FCore& Core, FName WorldId, const FGwsLabParameters& InParameters);
	GEWUSHANHE_API double GetGravity(const FCore& Core, FName WorldId);
	GEWUSHANHE_API void SetGravity(FCore& Core, FName WorldId, double GravityMps2);

	/** 地球默认重力常量（9.80665 m/s²）。 */
	GEWUSHANHE_API double EarthGravity();
}
