// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "lab/gwsopticssolver.h"

namespace
{
	constexpr double OptLightSpeedMps = 299792458.0;		// SI exact
	constexpr double OptRadPerDeg = PI / 180.0;			// PI used only for unit conversion, not symbolic geometry
	constexpr double OptDegPerRad = 180.0 / PI;
}

double GwsOpticsSolver::VacuumLightSpeedMps()
{
	return OptLightSpeedMps;
}

double GwsOpticsSolver::SpeedInMediumMps(double RefractiveIndex)
{
	return RefractiveIndex > 0.0 ? OptLightSpeedMps / RefractiveIndex : 0.0;
}

double GwsOpticsSolver::RefractionAngleDeg(double IncidentDeg, double N1, double N2)
{
	if (N1 <= 0.0 || N2 <= 0.0)
	{
		return -1.0;
	}
	const double SinTheta2 = N1 * FMath::Sin(IncidentDeg * OptRadPerDeg) / N2;
	if (FMath::Abs(SinTheta2) > 1.0)
	{
		return -1.0;	// total internal reflection
	}
	return FMath::Asin(SinTheta2) * OptDegPerRad;
}

double GwsOpticsSolver::CriticalAngleDeg(double N1, double N2)
{
	if (N1 <= N2 || N1 <= 0.0)
	{
		return -1.0;
	}
	return FMath::Asin(N2 / N1) * OptDegPerRad;
}

double GwsOpticsSolver::ThinLensImageDistanceM(double FocalLengthM, double ObjectDistanceM)
{
	if (FocalLengthM <= 0.0 || ObjectDistanceM <= 0.0 || FMath::IsNearlyEqual(ObjectDistanceM, FocalLengthM))
	{
		return INFINITY;
	}
	return (FocalLengthM * ObjectDistanceM) / (ObjectDistanceM - FocalLengthM);
}

double GwsOpticsSolver::ThinLensMagnification(double FocalLengthM, double ObjectDistanceM)
{
	const double V = ThinLensImageDistanceM(FocalLengthM, ObjectDistanceM);
	if (!FMath::IsFinite(V) || ObjectDistanceM <= 0.0)
	{
		return 0.0;
	}
	return -V / ObjectDistanceM;
}

double GwsOpticsSolver::CauchyRefractiveIndex(double A, double B, double WavelengthMicron)
{
	if (WavelengthMicron <= 0.0)
	{
		return A;
	}
	return A + B / (WavelengthMicron * WavelengthMicron);
}

double GwsOpticsSolver::DoubleSlitFringeSpacing(double WavelengthM, double ScreenDistanceM, double SlitSeparationM)
{
	if (SlitSeparationM <= 0.0)
	{
		return 0.0;
	}
	return WavelengthM * ScreenDistanceM / SlitSeparationM;
}

double GwsOpticsSolver::DoubleSlitBrightFringePosition(int32 Order, double WavelengthM, double ScreenDistanceM, double SlitSeparationM)
{
	return Order * DoubleSlitFringeSpacing(WavelengthM, ScreenDistanceM, SlitSeparationM);
}

double GwsOpticsSolver::MalusIntensity(double IncidentIntensity, double AngleDeg)
{
	const double Cos = FMath::Cos(AngleDeg * OptRadPerDeg);
	return IncidentIntensity * Cos * Cos;
}

double GwsOpticsSolver::LightTravelTimeSeconds(double DistanceM, double RefractiveIndex)
{
	if (RefractiveIndex <= 0.0)
	{
		return 0.0;
	}
	return RefractiveIndex * DistanceM / OptLightSpeedMps;
}

FString GwsOpticsSolver::SolverVersion()
{
	return TEXT("GwsOpticsSolver 1.0 (SI, Snell/TIR/thin-lens/Cauchy/double-slit/Malus/1-c)");
}
