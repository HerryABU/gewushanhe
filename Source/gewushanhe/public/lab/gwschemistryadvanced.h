// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include "CoreMinimal.h"

/**
 * CHEM-RATE / CHEM-ENERGY / CHEM-SOLN 进阶求解器（需求 7.A.4）。
 * 纯静态函数、SI 单位、double 精度、不依赖 Actor/World。
 * 覆盖：Arrhenius 速率、反应级数积分、Gibbs 自由能/平衡常数、勒夏特列方向、
 *       pH、Nernst 方程、法拉第电解定律。
 */
namespace GwsChemistryAdvanced
{
	/** 摩尔气体常数 J/(mol*K)。 */
	GEWUSHANHE_API double GasConstantJpmolK();
	/** 法拉第常数 C/mol。 */
	GEWUSHANHE_API double FaradayConstantCpmol();

	/** Arrhenius 速率常数：k = A*exp(-Ea/(R*T))，Ea 单位 J/mol、T 开尔文。 */
	GEWUSHANHE_API double ArrheniusRateConstant(double PreExponential, double ActivationEnergyJpmol, double TemperatureK);

	/** 一级反应积分式：[A](t) = [A]0*exp(-k*t)。 */
	GEWUSHANHE_API double FirstOrderConcentration(double InitialConcentration, double RateConstant, double TimeSeconds);

	/** 一级反应半衰期：t_half = ln2 / k。 */
	GEWUSHANHE_API double FirstOrderHalfLifeSeconds(double RateConstant);

	/** 两级温度速率比：k2/k1 = exp(-Ea/R*(1/T2 - 1/T1))。 */
	GEWUSHANHE_API double RateRatioTwoTemperatures(double ActivationEnergyJpmol, double T1K, double T2K);

	/** Gibbs 自由能变：dG = dH - T*dS（dH J/mol、dS J/(mol*K)）。 */
	GEWUSHANHE_API double GibbsFreeEnergyJpmol(double EnthalpyJpmol, double EntropyJpmolK, double TemperatureK);

	/** 平衡常数：K = exp(-dG°/(R*T))。 */
	GEWUSHANHE_API double EquilibriumConstant(double StandardGibbsJpmol, double TemperatureK);

	/** 勒夏特列方向：返回 1 正向、-1 逆向、0 平衡。Q<K 正向。 */
	GEWUSHANHE_API int32 LeChatelierDirection(double ReactionQuotient, double EquilibriumK);

	/** pH = -log10([H+])，[H+] 单位 mol/L。 */
	GEWUSHANHE_API double PhFromHydrogenConcentration(double HConcentrationMolPerL);

	/** Nernst 方程（25 C）：E = E° - (0.05916/n)*log10(Q)。 */
	GEWUSHANHE_API double NernstPotentialVolt(double StandardPotentialVolt, int32 ElectronsTransferred, double ReactionQuotient);

	/** 法拉第电解定律：m = (M*I*t)/(n*F)，M 摩尔质量 kg/mol、返回质量 kg。 */
	GEWUSHANHE_API double ElectrolysisMassKg(double MolarMassKgpmol, double CurrentAmp, double TimeSeconds, int32 ElectronsTransferred);

	GEWUSHANHE_API FString SolverVersion();
}
