// Copyright HerryABU. All Rights Reserved.

#include "lab/gwsmechanicssolver.h"
#include "lab/gwssimclock.h"

FString GwsMechanicsSolver::SolverVersion()
{
	return TEXT("mechanics-fixedstep-1.0");
}

double GwsMechanicsSolver::PendulumPeriodSeconds(double LengthM, double GravityMps2)
{
	if (LengthM <= 0.0 || GravityMps2 <= 0.0)
	{
		return 0.0;
	}
	return 2.0 * PI * FMath::Sqrt(LengthM / GravityMps2);
}

double GwsMechanicsSolver::FreeFallDistanceM(double TimeSeconds, double GravityMps2)
{
	return 0.5 * GravityMps2 * TimeSeconds * TimeSeconds;
}

FGwsLabResult GwsMechanicsSolver::SimulateFreeFall(const FGwsLabParameters& Parameters)
{
	FGwsLabResult Result;
	Result.SolverVersion = SolverVersion();

	FGwsSimClock Clock;
	Clock.Reset(Parameters.FixedStepSeconds);
	Clock.MaxStepsPerTick = FMath::Max(Clock.MaxStepsPerTick,
		FMath::CeilToInt(Parameters.DurationSeconds / Parameters.FixedStepSeconds) + 2);
	Result.Samples.Reserve(FMath::CeilToInt(Parameters.DurationSeconds / Parameters.FixedStepSeconds) + 1);
	Result.Samples.Add(0.0);

	double Velocity = 0.0;
	double Distance = 0.0;

	// Semi-implicit Euler at fixed step: deterministic and frame-rate independent.
	Clock.Tick(Parameters.DurationSeconds, [&](double StepSeconds, double SimTimeSeconds)
	{
		(void)SimTimeSeconds;
		Velocity += Parameters.GravityMps2 * StepSeconds;
		Distance += Velocity * StepSeconds;
		Result.Samples.Add(Distance);
	});

	Result.FinalValue = Distance;
	const double Analytic = FreeFallDistanceM(Parameters.DurationSeconds, Parameters.GravityMps2);
	Result.EnergyError = Analytic > KINDA_SMALL_NUMBER ? FMath::Abs(Distance - Analytic) / Analytic : 0.0;
	Result.ComputeTimeMs = 0.0;
	return Result;
}
