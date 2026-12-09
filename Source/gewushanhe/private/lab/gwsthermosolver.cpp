// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "lab/gwsthermosolver.h"

namespace
{
	constexpr double ThStefanBoltzmann = 5.670374419e-8;	// W m^-2 K^-4, SI exact-derived
}

double GwsThermoSolver::ConductionPowerWatt(double ConductivityWmK, double AreaM2, double HotK, double ColdK, double LengthM)
{
	if (AreaM2 <= 0.0 || LengthM <= 0.0)
	{
		return 0.0;
	}
	return ConductivityWmK * AreaM2 * (HotK - ColdK) / LengthM;
}

double GwsThermoSolver::ConvectionPowerWatt(double CoefficientWm2K, double AreaM2, double SurfaceK, double AmbientK)
{
	return CoefficientWm2K * AreaM2 * (SurfaceK - AmbientK);
}

double GwsThermoSolver::ConvectionNextTemperatureK(double SurfaceK, double AmbientK, double CoefficientWm2K,
	double AreaM2, double MassKg, double SpecificHeatJkgK, double StepSeconds)
{
	if (MassKg <= 0.0 || SpecificHeatJkgK <= 0.0)
	{
		return SurfaceK;
	}
	const double Rate = CoefficientWm2K * AreaM2 / (MassKg * SpecificHeatJkgK);
	return SurfaceK - Rate * (SurfaceK - AmbientK) * StepSeconds;
}

double GwsThermoSolver::BlackbodyEmittanceWpm2(double Emissivity, double TemperatureK)
{
	return Emissivity * ThStefanBoltzmann * FMath::Pow(TemperatureK, 4.0);
}

double GwsThermoSolver::RadiationExchangeWatt(double Emissivity, double AreaM2, double T1K, double T2K)
{
	return Emissivity * ThStefanBoltzmann * AreaM2 * (FMath::Pow(T1K, 4.0) - FMath::Pow(T2K, 4.0));
}

double GwsThermoSolver::LatentHeatJoule(double MassKg, double SpecificLatentHeatJkg)
{
	return MassKg * SpecificLatentHeatJkg;
}

double GwsThermoSolver::TimeToPhaseChangeSeconds(double MassKg, double SpecificLatentHeatJkg, double PowerWatt)
{
	if (PowerWatt <= 0.0)
	{
		return INFINITY;
	}
	return LatentHeatJoule(MassKg, SpecificLatentHeatJkg) / PowerWatt;
}

double GwsThermoSolver::LinearExpansionM(double LengthM, double ExpansionPerK, double DeltaKelvin)
{
	return ExpansionPerK * LengthM * DeltaKelvin;
}

double GwsThermoSolver::CarnotEfficiency(double HotK, double ColdK)
{
	if (HotK <= 0.0 || ColdK < 0.0 || ColdK > HotK)
	{
		return 0.0;
	}
	return 1.0 - ColdK / HotK;
}

bool GwsThermoSolver::IsEfficiencyPhysical(double Efficiency, double HotK, double ColdK)
{
	return Efficiency >= 0.0 && Efficiency <= CarnotEfficiency(HotK, ColdK);
}

FString GwsThermoSolver::SolverVersion()
{
	return TEXT("GwsThermoSolver 1.0 (SI, Fourier/Newton/Stefan-Boltzmann/latent/Carnot)");
}
