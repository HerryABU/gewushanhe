// Copyright HerryABU. All Rights Reserved.

#include "environment/gwstimesystemsubsystem.h"

void UGwsTimeSystemSubsystem::SetTimeAnchor(const FGwsTimeAnchor& Anchor)
{
	JulianDay = Anchor.InitialJulianDay + Anchor.UtcOffsetHours / 24.0;
	TimeScale = static_cast<double>(Anchor.TimeScale);
	bFollowRealTime = Anchor.bFollowRealTime;
	bPaused = false;
}

void UGwsTimeSystemSubsystem::Advance(double DeltaSeconds)
{
	if (bPaused || DeltaSeconds <= 0.0)
	{
		return;
	}
	JulianDay += DeltaSeconds * TimeScale / 86400.0;
}

void UGwsTimeSystemSubsystem::SetPaused(bool bInPaused)
{
	bPaused = bInPaused;
}
