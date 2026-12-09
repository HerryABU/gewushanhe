// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "lab/gwsrelativitysolver.h"

namespace
{
	constexpr double RelLightSpeedMps = 299792458.0;	// SI exact
	constexpr double RelGravConstant = 6.67430e-11;		// m^3 kg^-1 s^-2, CODATA 2018
}

double GwsRelativitySolver::LightSpeedMps()
{
	return RelLightSpeedMps;
}

double GwsRelativitySolver::Beta(double SpeedMps)
{
	return FMath::Clamp(FMath::Abs(SpeedMps) / RelLightSpeedMps, 0.0, 1.0);
}

double GwsRelativitySolver::LorentzFactor(double SpeedMps)
{
	const double B = Beta(SpeedMps);
	if (B >= 1.0)
	{
		return INFINITY;
	}
	return 1.0 / FMath::Sqrt(1.0 - B * B);
}

double GwsRelativitySolver::DilatedTimeSeconds(double ProperSeconds, double SpeedMps)
{
	return ProperSeconds * LorentzFactor(SpeedMps);
}

double GwsRelativitySolver::ContractedLengthM(double ProperLengthM, double SpeedMps)
{
	const double Gamma = LorentzFactor(SpeedMps);
	return !FMath::IsFinite(Gamma) ? 0.0 : ProperLengthM / Gamma;
}

double GwsRelativitySolver::LorentzTransformTimeSeconds(double LabTimeSeconds, double PositionM, double SpeedMps)
{
	const double Gamma = LorentzFactor(SpeedMps);
	if (!FMath::IsFinite(Gamma))
	{
		return INFINITY;
	}
	const double C2 = RelLightSpeedMps * RelLightSpeedMps;
	return Gamma * (LabTimeSeconds - SpeedMps * PositionM / C2);
}

double GwsRelativitySolver::MassEnergyJoule(double MassKg)
{
	return MassKg * RelLightSpeedMps * RelLightSpeedMps;
}

double GwsRelativitySolver::RelativisticDopplerFactor(double RecessionSpeedMps)
{
	const double B = Beta(RecessionSpeedMps);
	if (B >= 1.0)
	{
		return INFINITY;
	}
	// Retain sign so approach (negative) yields blueshift (<1).
	const double SignedB = FMath::Clamp(RecessionSpeedMps / RelLightSpeedMps, -1.0, 1.0);
	return FMath::Sqrt((1.0 + SignedB) / (1.0 - SignedB));
}

double GwsRelativitySolver::GravitationalRedshift(double MassKg, double RadiusM)
{
	if (RadiusM <= 0.0)
	{
		return 0.0;
	}
	return RelGravConstant * MassKg / (RadiusM * RelLightSpeedMps * RelLightSpeedMps);
}

double GwsRelativitySolver::GravitationalLensingAngleRad(double MassKg, double ImpactParameterM)
{
	if (ImpactParameterM <= 0.0)
	{
		return 0.0;
	}
	return 4.0 * RelGravConstant * MassKg / (ImpactParameterM * RelLightSpeedMps * RelLightSpeedMps);
}

FString GwsRelativitySolver::SolverVersion()
{
	return TEXT("GwsRelativitySolver 1.0 (SI, Lorentz/doppler/weak-field lensing)");
}
