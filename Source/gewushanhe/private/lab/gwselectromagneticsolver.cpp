// Copyright HerryABU. All Rights Reserved.

#include "lab/gwselectromagneticsolver.h"
#include "environment/gwsastronomy.h"

namespace
{
	constexpr double CoulombConstant = 8.9875517923e9; // N m^2 / C^2
	// Unique name: this file can land in the same unity blob as gwsastronomy.cpp,
	// which also declares a RadPerDeg in its own anonymous namespace.
	constexpr double EmRadPerDeg = PI / 180.0;
}

double GwsElectromagneticsSolver::ElectricForceNewton(double ChargeCoulomb, double FieldVm)
{
	return ChargeCoulomb * FieldVm;
}

double GwsElectromagneticsSolver::MagneticForceNewton(double ChargeCoulomb, double SpeedMps, double FieldTesla, double AngleDeg)
{
	return FMath::Abs(ChargeCoulomb) * SpeedMps * FieldTesla * FMath::Sin(AngleDeg * EmRadPerDeg);
}

double GwsElectromagneticsSolver::CoulombForceNewton(double Charge1Coulomb, double Charge2Coulomb, double DistanceMeters)
{
	if (DistanceMeters <= 0.0)
	{
		return 0.0;
	}
	return CoulombConstant * Charge1Coulomb * Charge2Coulomb / (DistanceMeters * DistanceMeters);
}

FVector GwsElectromagneticsSolver::ElectricForceVector(double ChargeCoulomb, double FieldVm, double FieldAzimuthDeg, double FieldElevationDeg)
{
	// Handedness lives in GwsFrame; the caller only supplies geographic angles.
	const FVector FieldDir = GwsFrame::LeftHandedDirection(FieldAzimuthDeg, FieldElevationDeg);
	return FieldDir * (ChargeCoulomb * FieldVm);
}

void GwsElectromagneticsSolver::FieldFromForce(const FVector& ForceNewton, double ChargeCoulomb,
	double& OutFieldVm, double& OutAzimuthDeg, double& OutElevationDeg)
{
	const double Magnitude = ForceNewton.Size();
	if (FMath::IsNearlyZero(ChargeCoulomb))
	{
		OutFieldVm = 0.0;
		OutAzimuthDeg = 0.0;
		OutElevationDeg = 0.0;
		return;
	}
	OutFieldVm = Magnitude / FMath::Abs(ChargeCoulomb);
	// Negative charge reverses direction relative to force.
	const FVector FieldVector = ChargeCoulomb > 0.0 ? ForceNewton : -ForceNewton;
	GwsFrame::RightHandedPolar(FieldVector, OutAzimuthDeg, OutElevationDeg);
}

double GwsElectromagneticsSolver::PotentialDifferenceVolt(double FieldVm, double DistanceMeters, double AngleDeg)
{
	return FieldVm * DistanceMeters * FMath::Cos(AngleDeg * EmRadPerDeg);
}

double GwsElectromagneticsSolver::AccelerationMps2(double ChargeCoulomb, double FieldVm, double MassKg)
{
	if (MassKg <= 0.0)
	{
		return 0.0;
	}
	return ChargeCoulomb * FieldVm / MassKg;
}

FString GwsElectromagneticsSolver::SolverVersion()
{
	return TEXT("GwsElectromagneticsSolver 1.0 (SI, GwsFrame handedness)");
}
