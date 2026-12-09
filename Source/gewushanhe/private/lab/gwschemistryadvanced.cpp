// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "lab/gwschemistryadvanced.h"

namespace
{
	constexpr double ChGasConstant = 8.314462618;		// J mol^-1 K^-1, SI exact-derived
	constexpr double ChFaradayConstant = 96485.33212;	// C/mol, CODATA
	constexpr double ChLn2 = 0.6931471805599453;
}

double GwsChemistryAdvanced::GasConstantJpmolK()
{
	return ChGasConstant;
}

double GwsChemistryAdvanced::FaradayConstantCpmol()
{
	return ChFaradayConstant;
}

double GwsChemistryAdvanced::ArrheniusRateConstant(double PreExponential, double ActivationEnergyJpmol, double TemperatureK)
{
	if (TemperatureK <= 0.0)
	{
		return 0.0;
	}
	return PreExponential * FMath::Exp(-ActivationEnergyJpmol / (ChGasConstant * TemperatureK));
}

double GwsChemistryAdvanced::FirstOrderConcentration(double InitialConcentration, double RateConstant, double TimeSeconds)
{
	return InitialConcentration * FMath::Exp(-RateConstant * TimeSeconds);
}

double GwsChemistryAdvanced::FirstOrderHalfLifeSeconds(double RateConstant)
{
	return RateConstant > 0.0 ? ChLn2 / RateConstant : INFINITY;
}

double GwsChemistryAdvanced::RateRatioTwoTemperatures(double ActivationEnergyJpmol, double T1K, double T2K)
{
	if (T1K <= 0.0 || T2K <= 0.0)
	{
		return 0.0;
	}
	return FMath::Exp(-ActivationEnergyJpmol / ChGasConstant * (1.0 / T2K - 1.0 / T1K));
}

double GwsChemistryAdvanced::GibbsFreeEnergyJpmol(double EnthalpyJpmol, double EntropyJpmolK, double TemperatureK)
{
	return EnthalpyJpmol - TemperatureK * EntropyJpmolK;
}

double GwsChemistryAdvanced::EquilibriumConstant(double StandardGibbsJpmol, double TemperatureK)
{
	if (TemperatureK <= 0.0)
	{
		return 0.0;
	}
	return FMath::Exp(-StandardGibbsJpmol / (ChGasConstant * TemperatureK));
}

int32 GwsChemistryAdvanced::LeChatelierDirection(double ReactionQuotient, double EquilibriumK)
{
	if (ReactionQuotient < EquilibriumK) return 1;
	if (ReactionQuotient > EquilibriumK) return -1;
	return 0;
}

double GwsChemistryAdvanced::PhFromHydrogenConcentration(double HConcentrationMolPerL)
{
	if (HConcentrationMolPerL <= 0.0)
	{
		return INFINITY;
	}
	return -FMath::LogX(10.0, HConcentrationMolPerL);
}

double GwsChemistryAdvanced::NernstPotentialVolt(double StandardPotentialVolt, int32 ElectronsTransferred, double ReactionQuotient)
{
	if (ElectronsTransferred <= 0 || ReactionQuotient <= 0.0)
	{
		return StandardPotentialVolt;
	}
	return StandardPotentialVolt - (0.05916 / ElectronsTransferred) * FMath::LogX(10.0, ReactionQuotient);
}

double GwsChemistryAdvanced::ElectrolysisMassKg(double MolarMassKgpmol, double CurrentAmp, double TimeSeconds, int32 ElectronsTransferred)
{
	if (ElectronsTransferred <= 0)
	{
		return 0.0;
	}
	return (MolarMassKgpmol * CurrentAmp * TimeSeconds) / (ElectronsTransferred * ChFaradayConstant);
}

FString GwsChemistryAdvanced::SolverVersion()
{
	return TEXT("GwsChemistryAdvanced 1.0 (Arrhenius/Gibbs/Nernst/Faraday, CODATA)");
}
