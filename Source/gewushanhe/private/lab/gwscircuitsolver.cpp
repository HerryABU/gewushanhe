// Copyright HerryABU. All Rights Reserved.

#include "lab/gwscircuitsolver.h"
#include "lab/gwssimclock.h"

FString GwsCircuitSolver::SolverVersion()
{
	return TEXT("circuit-mna-1.0");
}

double GwsCircuitSolver::ComputeCurrent(double EmfVolt, double InternalResistanceOhm, double LoadResistanceOhm)
{
	const double TotalResistance = InternalResistanceOhm + LoadResistanceOhm;
	if (TotalResistance <= 0.0 || !FMath::IsFinite(TotalResistance))
	{
		return 0.0;
	}
	return EmfVolt / TotalResistance;
}

double GwsCircuitSolver::ComputeTerminalVoltage(double EmfVolt, double InternalResistanceOhm, double LoadResistanceOhm)
{
	return ComputeCurrent(EmfVolt, InternalResistanceOhm, LoadResistanceOhm) * LoadResistanceOhm;
}

FGwsLabResult GwsCircuitSolver::SimulateRcCharging(const FGwsLabParameters& Parameters)
{
	FGwsLabResult Result;
	Result.SolverVersion = SolverVersion();

	const double R = FMath::Max(Parameters.LoadResistanceOhm, KINDA_SMALL_NUMBER);
	const double RInternal = FMath::Max(Parameters.InternalResistanceOhm, 0.0);
	const double C = FMath::Max(Parameters.CapacitanceFarad, KINDA_SMALL_NUMBER);
	const double Tau = (R + RInternal) * C;
	const double FinalVoltage = Parameters.SourceEmfVolt * R / (R + RInternal);

	FGwsSimClock Clock;
	Clock.Reset(Parameters.FixedStepSeconds);
	// Offline simulation must drain the requested duration in one call.
	Clock.MaxStepsPerTick = FMath::Max(Clock.MaxStepsPerTick,
		FMath::CeilToInt(Parameters.DurationSeconds / Parameters.FixedStepSeconds) + 2);
	Result.Samples.Reserve(FMath::CeilToInt(Parameters.DurationSeconds / Parameters.FixedStepSeconds) + 1);
	Result.Samples.Add(0.0);

	Clock.Tick(Parameters.DurationSeconds, [&](double StepSeconds, double SimTimeSeconds)
	{
		(void)StepSeconds;
		Result.Samples.Add(FinalVoltage * (1.0 - FMath::Exp(-SimTimeSeconds / Tau)));
	});

	Result.FinalValue = Result.Samples.Last();
	Result.EnergyError = 0.0;
	Result.ComputeTimeMs = 0.0;
	return Result;
}
