// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "core/gwstimesystem.h"

void GwsTimeCore::SetTimeAnchor(FCore& Core, const FGwsTimeAnchor& Anchor)
{
	Core.JulianDay = Anchor.InitialJulianDay + Anchor.UtcOffsetHours / 24.0;
	Core.TimeScale = static_cast<double>(Anchor.TimeScale);
	Core.bFollowRealTime = Anchor.bFollowRealTime;
	Core.bPaused = false;
}

void GwsTimeCore::Advance(FCore& Core, double DeltaSeconds)
{
	if (Core.bPaused || DeltaSeconds <= 0.0)
	{
		return;
	}
	Core.JulianDay += DeltaSeconds * Core.TimeScale / 86400.0;
}

void GwsTimeCore::SetPaused(FCore& Core, bool bInPaused)
{
	Core.bPaused = bInPaused;
}
