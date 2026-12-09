// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "lab/gwsinductionsolver.h"

namespace
{
	constexpr double InLightSpeedMps = 299792458.0;
	constexpr double InVacuumPermittivity = 8.8541878128e-12;	// F/m, CODATA
	constexpr double InRadPerDeg = PI / 180.0;
}

double GwsInductionSolver::FaradayEmfVolt(double FluxWeberStart, double FluxWeberEnd, double DeltaSeconds, int32 Turns)
{
	if (DeltaSeconds <= 0.0 || Turns <= 0)
	{
		return 0.0;
	}
	return Turns * FMath::Abs(FluxWeberEnd - FluxWeberStart) / DeltaSeconds;
}

double GwsInductionSolver::MagneticFluxWeber(double FieldTesla, double AreaM2, double AngleDeg)
{
	return FieldTesla * AreaM2 * FMath::Cos(AngleDeg * InRadPerDeg);
}

double GwsInductionSolver::MotionalEmfVolt(double FieldTesla, double LengthM, double SpeedMps)
{
	return FieldTesla * LengthM * SpeedMps;
}

double GwsInductionSolver::HallVoltageVolt(double CurrentAmp, double FieldTesla, double CarrierDensityPerM3,
	double ChargeCoulomb, double ThicknessM)
{
	if (CarrierDensityPerM3 <= 0.0 || FMath::IsNearlyZero(ChargeCoulomb) || ThicknessM <= 0.0)
	{
		return 0.0;
	}
	return CurrentAmp * FieldTesla / (CarrierDensityPerM3 * FMath::Abs(ChargeCoulomb) * ThicknessM);
}

double GwsInductionSolver::WaveLengthM(double FrequencyHz)
{
	return FrequencyHz > 0.0 ? InLightSpeedMps / FrequencyHz : 0.0;
}

double GwsInductionSolver::ElectricFieldRateFromDisplacementCurrent(double DisplacementCurrentDensityApm2)
{
	return DisplacementCurrentDensityApm2 / InVacuumPermittivity;
}

FString GwsInductionSolver::SolverVersion()
{
	return TEXT("GwsInductionSolver 1.0 (SI, Faraday/Hall/EM-wave/Maxwell-Ampere)");
}
