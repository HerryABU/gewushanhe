// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include "CoreMinimal.h"
#include "gwslabtypes.h"

namespace GwsMechanicsSolver
{
	GEWUSHANHE_API double PendulumPeriodSeconds(double LengthM, double GravityMps2);
	GEWUSHANHE_API double FreeFallDistanceM(double TimeSeconds, double GravityMps2);
	GEWUSHANHE_API FGwsLabResult SimulateFreeFall(const FGwsLabParameters& Parameters);
	GEWUSHANHE_API FString SolverVersion();
}
