// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include "CoreMinimal.h"
#include "Templates/Function.h"

/**
 * Fixed-step accumulator. Solvers never read DeltaTime directly (requirements 7.A.9 / 12.6.1).
 * Pure C++ so it can be unit tested without a World.
 */
struct GEWUSHANHE_API FGwsSimClock
{
	double FixedStepSeconds = 1.0 / 240.0;
	double Accumulator = 0.0;
	double SimTimeSeconds = 0.0;
	int32 MaxStepsPerTick = 8;

	void Reset(double InFixedStepSeconds, double StartTimeSeconds = 0.0);

	/** Returns the number of fixed steps executed for this variable-length frame. */
	int32 Tick(double DeltaSeconds, const TFunctionRef<void(double StepSeconds, double SimTimeSeconds)>& StepFn);
};
