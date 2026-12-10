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
 * 普适化学反应引擎：用"反应模板 + 计量系数"表达任意反应，
 * 而不是为每种反应写死一个函数。新增反应只需加数据模板，不改算法。
 *
 * 支持：化合/分解/置换/复分解/燃烧/中和/氧化还原；沉淀、气体、颜色变化。
 */
namespace GwsChemistrySolver
{
	/** 反应中物质的相态，决定沉淀/气体/颜色表现。 */
	enum class EGwsPhase : uint8_t { Solid, Liquid, Gas, Aqueous };

	/** 一种物质在反应中的角色。 */
	struct FGwsSpecies
	{
		std::string Formula;       // 分子式，如 H2O / NaCl
		std::string Name;          // 中文名
		double Stoichiometry = 1.0;  // 计量系数
		EGwsPhase Phase = EGwsPhase::Aqueous;
		GwsStdLinearColor Color = GwsStdLinearColor::White();  // 溶液/物质颜色
		bool bPrecipitate = false;  // 沉淀
		bool bGasEvolution = false; // 放气
	};

	/** 反应模板：aA + bB -> cC + dD 的数据表达。 */
	struct FGwsReactionTemplate
	{
		std::string Id;
		std::string Name;
		std::vector<FGwsSpecies> Reactants;
		std::vector<FGwsSpecies> Products;
		double EnthalpyKJPerMol = 0.0;  // 负=放热，正=吸热
		double ActivationEnergyKJ = 0.0;
	};

	/** 配平结果：每种物质的配平系数与限量试剂。 */
	struct FGwsBalanceResult
	{
		std::vector<double> Coefficients;
		std::string LimitingReagent;
		double YieldMoles = 0.0;
		std::string Error;
	};

	/** 按元素守恒配平（整数系数，最小公倍数法）。 */
	FGwsBalanceResult Balance(const FGwsReactionTemplate& Reaction);

	/** 计算反应焓变（Hess 定律：生成焓求和）。 */
	double ReactionEnthalpy(const FGwsReactionTemplate& Reaction);

	/** 判断反应是否发生（自由能判据简化版：放热且活化能可达）。 */
	bool WillProceed(const FGwsReactionTemplate& Reaction, double TemperatureKelvin);

	/** 反应后的外观描述（沉淀/气体/颜色），供 UI 与粒子效果使用。 */
	std::string DescribeObservation(const FGwsReactionTemplate& Reaction);

	/** 内置模板库（数据驱动，新增反应只加模板）。 */
	std::vector<FGwsReactionTemplate> BuiltinReactions();

	std::string SolverVersion();
}
