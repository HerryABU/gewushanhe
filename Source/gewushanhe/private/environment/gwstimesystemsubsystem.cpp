// Copyright HerryABU. All Rights Reserved.

#include "environment/gwstimesystemsubsystem.h"

// 薄壳：时间逻辑全部在 GwsTimeCore，本类只做生命周期/蓝图转发。
void UGwsTimeSystemSubsystem::SetTimeAnchor(const FGwsTimeAnchor& Anchor)
{
	GwsTimeCore::SetTimeAnchor(TimeCore, Anchor);
}

void UGwsTimeSystemSubsystem::Advance(double DeltaSeconds)
{
	GwsTimeCore::Advance(TimeCore, DeltaSeconds);
}

void UGwsTimeSystemSubsystem::SetPaused(bool bInPaused)
{
	GwsTimeCore::SetPaused(TimeCore, bInPaused);
}
