// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include "CoreMinimal.h"
#include "gwstypes.h"

/** 全局 UTC+儒略日时间核心（纯 C++，零 UE 框架依赖）。世界切换不重置 JD。 */
namespace GwsTimeCore
{
	struct FCore
	{
		double JulianDay = 2460000.5;
		double TimeScale = 1.0;
		bool bPaused = false;
		bool bFollowRealTime = false;
	};

	GEWUSHANHE_API void SetTimeAnchor(FCore& Core, const FGwsTimeAnchor& Anchor);
	GEWUSHANHE_API void Advance(FCore& Core, double DeltaSeconds);
	GEWUSHANHE_API void SetPaused(FCore& Core, bool bInPaused);
}
