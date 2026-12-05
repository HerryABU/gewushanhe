// Copyright HerryABU. All Rights Reserved.

#include "lab/gwssimclock.h"

void FGwsSimClock::Reset(double InFixedStepSeconds, double StartTimeSeconds)
{
	FixedStepSeconds = InFixedStepSeconds > 0.0 ? InFixedStepSeconds : 1.0 / 240.0;
	Accumulator = 0.0;
	SimTimeSeconds = StartTimeSeconds;
}

int32 FGwsSimClock::Tick(double DeltaSeconds, const TFunctionRef<void(double StepSeconds, double SimTimeSeconds)>& StepFn)
{
	if (DeltaSeconds <= 0.0)
	{
		return 0;
	}

	Accumulator += DeltaSeconds;
	int32 StepsExecuted = 0;
	while (Accumulator >= FixedStepSeconds && StepsExecuted < MaxStepsPerTick)
	{
		Accumulator -= FixedStepSeconds;
		SimTimeSeconds += FixedStepSeconds;
		StepFn(FixedStepSeconds, SimTimeSeconds);
		++StepsExecuted;
	}

	// Prevent the spiral of death after a long stall; determinism is preserved because
	// discarded time never reaches a solver.
	if (StepsExecuted >= MaxStepsPerTick)
	{
		Accumulator = FMath::Fmod(Accumulator, FixedStepSeconds);
	}
	return StepsExecuted;
}
