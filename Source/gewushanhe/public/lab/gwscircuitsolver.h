// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include "CoreMinimal.h"
#include "gwslabtypes.h"

namespace GwsCircuitSolver
{
	GEWUSHANHE_API double ComputeCurrent(double EmfVolt, double InternalResistanceOhm, double LoadResistanceOhm);
	GEWUSHANHE_API double ComputeTerminalVoltage(double EmfVolt, double InternalResistanceOhm, double LoadResistanceOhm);

	/** RC charging with source internal resistance: Vc(t) = Emf * R/(R+r) * (1 - exp(-t/((R+r)C))). */
	GEWUSHANHE_API FGwsLabResult SimulateRcCharging(const FGwsLabParameters& Parameters);

	GEWUSHANHE_API FString SolverVersion();
}
