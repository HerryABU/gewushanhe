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

	void SetTimeAnchor(FCore& Core, const FGwsTimeAnchor& Anchor);
	void Advance(FCore& Core, double DeltaSeconds);
	void SetPaused(FCore& Core, bool bInPaused);
}
