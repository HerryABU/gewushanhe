// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include "gwsstdtypes.h"

#include <string>
#include <vector>
#include <map>
#include <cmath>
#include <cstdint>
#include <algorithm>

/**
 * PHY-THERMO 热学求解器（需求 7.A.3，验收：相变平台温度正确、效率 <= 卡诺效率）。
 * 纯静态函数、SI 单位、double 精度、不依赖 Actor/World。
 * 覆盖：傅里叶热传导、牛顿冷却(对流)、斯特藩-玻尔兹曼辐射、相变潜热、线膨胀、卡诺循环。
 */
namespace GwsThermoSolver
{
	/** 傅里叶稳态热传导功率（W）：Qdot = k*A*(Th - Tc)/L。 */
	double ConductionPowerWatt(double ConductivityWmK, double AreaM2, double HotK, double ColdK, double LengthM);

	/** 牛顿冷却瞬时速率（W）：Qdot = h*A*(T - T_env)。 */
	double ConvectionPowerWatt(double CoefficientWm2K, double AreaM2, double SurfaceK, double AmbientK);

	/** 牛顿冷却下一步温度（K），固定步长显式积分：T += -hA/(m*c)*(T-T_env)*dt。 */
	double ConvectionNextTemperatureK(double SurfaceK, double AmbientK, double CoefficientWm2K,
		double AreaM2, double MassKg, double SpecificHeatJkgK, double StepSeconds);

	/** 斯特藩-玻尔兹曼辐射出射度（W/m^2）：M = epsilon*sigma*T^4。 */
	double BlackbodyEmittanceWpm2(double Emissivity, double TemperatureK);

	/** 两表面净辐射功率（W）：Qdot = epsilon*sigma*A*(T1^4 - T2^4)。 */
	double RadiationExchangeWatt(double Emissivity, double AreaM2, double T1K, double T2K);

	/** 相变潜热（J）：Q = m*L。相变期间温度保持不变，平台温度由物质决定。 */
	double LatentHeatJoule(double MassKg, double SpecificLatentHeatJkg);

	/** 达到相变所需时间（s）：t = Q / P，P 为输入功率。 */
	double TimeToPhaseChangeSeconds(double MassKg, double SpecificLatentHeatJkg, double PowerWatt);

	/** 线膨胀量（m）：dL = alpha*L0*dT。 */
	double LinearExpansionM(double LengthM, double ExpansionPerK, double DeltaKelvin);

	/** 卡诺循环理想效率：eta = 1 - Tc/Th（温度用 K）。返回 0..1。 */
	double CarnotEfficiency(double HotK, double ColdK);

	/** 实际热机效率上限校验：efficiency 不得超过卡诺效率，超出返回 false。 */
	bool IsEfficiencyPhysical(double Efficiency, double HotK, double ColdK);

	std::string SolverVersion();
}
