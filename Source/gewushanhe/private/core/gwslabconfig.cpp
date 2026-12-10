// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "core/gwslabconfig.h"

bool GwsLabConfigCore::GetParameters(const FCore& Core, FName WorldId, FGwsLabParameters& OutParameters)
{
	if (const FGwsLabParameters* Found = Core.ParametersByWorld.Find(WorldId))
	{
		OutParameters = *Found;
		return true;
	}
	return false;
}

void GwsLabConfigCore::SetParameters(FCore& Core, FName WorldId, const FGwsLabParameters& InParameters)
{
	Core.ParametersByWorld.Add(WorldId, InParameters);
}

double GwsLabConfigCore::GetGravity(const FCore& Core, FName WorldId)
{
	const FGwsLabParameters* Found = Core.ParametersByWorld.Find(WorldId);
	return Found ? Found->GravityMps2 : EarthGravity();
}

void GwsLabConfigCore::SetGravity(FCore& Core, FName WorldId, double GravityMps2)
{
	FGwsLabParameters Params = Core.ParametersByWorld.FindRef(WorldId);
	Params.GravityMps2 = GravityMps2;
	Core.ParametersByWorld.Add(WorldId, Params);
}

double GwsLabConfigCore::EarthGravity()
{
	return 9.80665;
}
