// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "lab/gwsmechanicsadvanced.h"

namespace
{
	constexpr double MaRadPerDeg = PI / 180.0;
}

double GwsMechanicsAdvanced::InclineAccelerationMps2(double GravityMps2, double AngleDeg)
{
	return GravityMps2 * FMath::Sin(AngleDeg * MaRadPerDeg);
}

double GwsMechanicsAdvanced::InclineWithFrictionMps2(double GravityMps2, double AngleDeg, double FrictionCoefficient)
{
	const double Rad = AngleDeg * MaRadPerDeg;
	return GravityMps2 * (FMath::Sin(Rad) - FrictionCoefficient * FMath::Cos(Rad));
}

double GwsMechanicsAdvanced::FrictionForceNewton(double Coefficient, double NormalForceNewton)
{
	return Coefficient * NormalForceNewton;
}

double GwsMechanicsAdvanced::AtwoodAccelerationMps2(double Mass1Kg, double Mass2Kg, double GravityMps2)
{
	const double Sum = Mass1Kg + Mass2Kg;
	if (Sum <= 0.0)
	{
		return 0.0;
	}
	return GravityMps2 * (Mass1Kg - Mass2Kg) / Sum;
}

double GwsMechanicsAdvanced::ElasticCollisionVelocity1(double Mass1Kg, double Mass2Kg, double V1Mps, double V2Mps)
{
	const double Sum = Mass1Kg + Mass2Kg;
	if (Sum <= 0.0)
	{
		return 0.0;
	}
	return ((Mass1Kg - Mass2Kg) * V1Mps + 2.0 * Mass2Kg * V2Mps) / Sum;
}

double GwsMechanicsAdvanced::InelasticCollisionVelocity(double Mass1Kg, double Mass2Kg, double V1Mps, double V2Mps)
{
	const double Sum = Mass1Kg + Mass2Kg;
	if (Sum <= 0.0)
	{
		return 0.0;
	}
	return (Mass1Kg * V1Mps + Mass2Kg * V2Mps) / Sum;
}

double GwsMechanicsAdvanced::SpringPotentialJoule(double SpringConstantNm, double DisplacementM)
{
	return 0.5 * SpringConstantNm * DisplacementM * DisplacementM;
}

double GwsMechanicsAdvanced::HydrostaticPressurePascal(double DensityKgm3, double GravityMps2, double DepthM)
{
	return DensityKgm3 * GravityMps2 * DepthM;
}

double GwsMechanicsAdvanced::BuoyantForceNewton(double FluidDensityKgm3, double GravityMps2, double DisplacedVolumeM3)
{
	return FluidDensityKgm3 * GravityMps2 * DisplacedVolumeM3;
}

double GwsMechanicsAdvanced::BernoulliPressurePascal(double P1Pascal, double DensityKgm3, double V1Mps, double V2Mps,
	double H1M, double H2M, double GravityMps2)
{
	return P1Pascal + 0.5 * DensityKgm3 * (V1Mps * V1Mps - V2Mps * V2Mps)
		+ DensityKgm3 * GravityMps2 * (H1M - H2M);
}

FString GwsMechanicsAdvanced::SolverVersion()
{
	return TEXT("GwsMechanicsAdvanced 1.0 (SI, incline/pulley/collision/buoyancy/Bernoulli)");
}
