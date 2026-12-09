// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "lab/gwsacousticsolver.h"

namespace
{
	constexpr double AcReferenceIntensity = 1.0e-12;	// W/m^2, ISO 0 dB threshold
	constexpr double AcReferencePressure = 2.0e-5;		// Pa, ISO 0 dB threshold
	// Avoid UE's float PI macro; PI in acoustic formulas is only in sqrt-free expressions here.
}

double GwsAcousticsSolver::SpeedOfSoundAirMps(double TemperatureCelsius)
{
	const double AbsKelvin = TemperatureCelsius + 273.15;
	if (AbsKelvin <= 0.0)
	{
		return 0.0;
	}
	return 331.3 * FMath::Sqrt(AbsKelvin / 273.15);
}

double GwsAcousticsSolver::StandingWaveFrequencyHz(int32 Harmonic, double LengthM, double SpeedMps, bool bBothEndsSame)
{
	if (Harmonic < 1 || LengthM <= 0.0 || SpeedMps <= 0.0)
	{
		return 0.0;
	}
	return bBothEndsSame
		? (Harmonic * SpeedMps) / (2.0 * LengthM)
		: ((2 * Harmonic - 1) * SpeedMps) / (4.0 * LengthM);
}

double GwsAcousticsSolver::FundamentalFrequencyHz(double LengthM, double SpeedMps, bool bBothEndsSame)
{
	return StandingWaveFrequencyHz(1, LengthM, SpeedMps, bBothEndsSame);
}

double GwsAcousticsSolver::DopplerFrequencyHz(double SourceFrequencyHz, double SoundSpeedMps,
	double ObserverTowardSourceMps, double SourceTowardObserverMps)
{
	const double Denominator = SoundSpeedMps - SourceTowardObserverMps;
	if (SoundSpeedMps <= 0.0 || Denominator <= 0.0)
	{
		return 0.0;
	}
	return SourceFrequencyHz * (SoundSpeedMps + ObserverTowardSourceMps) / Denominator;
}

double GwsAcousticsSolver::SoundIntensityLevelDb(double IntensityWpm2)
{
	if (IntensityWpm2 <= 0.0)
	{
		return -INFINITY;
	}
	return 10.0 * FMath::LogX(10.0, IntensityWpm2 / AcReferenceIntensity);
}

double GwsAcousticsSolver::SoundPressureLevelDb(double PressurePascal)
{
	if (PressurePascal <= 0.0)
	{
		return -INFINITY;
	}
	return 20.0 * FMath::LogX(10.0, PressurePascal / AcReferencePressure);
}

double GwsAcousticsSolver::BeatFrequencyHz(double Frequency1Hz, double Frequency2Hz)
{
	return FMath::Abs(Frequency1Hz - Frequency2Hz);
}

FString GwsAcousticsSolver::SolverVersion()
{
	return TEXT("GwsAcousticsSolver 1.0 (SI, standing-wave/doppler/dB)");
}
