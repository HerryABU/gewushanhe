// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include "CoreMinimal.h"

/**
 * CHEM-BOND 电子分布与电子效应求解器（需求 7.A.4 + 用户追加：分子空间结构/孤电子对/电子分布/吸推电子配色）。
 * 与 GwsMolecularGeometry（VSEPR 空间构型）配套：
 *   - GwsMolecularGeometry 管"原子在哪"（构型、孤对方向、棍棒模型）；
 *   - 本模块管"电子怎么分布、哪里吸哪里推、用什么颜色画"。
 *
 * 全部纯静态函数、double、不依赖 Actor/World。
 * 电负性用 Pauling 标度；部分电荷为教学用经验模型（δ+/δ− 定性，非量化精确值）。
 */
namespace GwsElectronicEffect
{
	/** 电子效应的方向：给电子(+I/+M)、吸电子(−I/−M)、中性。 */
	enum class EGwsEffectKind : uint8
	{
		Donating,     // +I / +M，推电子
		Withdrawing,  // −I / −M，吸电子
		Neutral
	};

	/** 一个原子/基团的电子效应描述。 */
	struct FGwsEffect
	{
		EGwsEffectKind Kind = EGwsEffectKind::Neutral;
		double Strength = 0.0;      // 相对强度（无量纲，Pauling 电负性差或基团效应标度）
		FString Label;              // "-I" / "+M" / "δ-" 等
	};

	/** 键的极性分析结果。 */
	struct FGwsBondPolarity
	{
		double ElectronegativityA = 0.0;
		double ElectronegativityB = 0.0;
		double DeltaElectronegativity = 0.0;
		FString NegativeEndSymbol;  // 电负性大（δ−）一端的元素符号
		FString PositiveEndSymbol;  // 电负性小（δ+）一端
	};

	/** Pauling 电负性（未知元素返回 0）。 */
	GEWUSHANHE_API double PaulingElectronegativity(const FString& Symbol);

	/** 两元素成键的极性分析（电负性差决定 δ+/δ− 端）。 */
	GEWUSHANHE_API FGwsBondPolarity BondPolarity(const FString& SymbolA, const FString& SymbolB);

	/** 由电负性差判定键型："nonpolar"(<0.4)/"polar"(<1.7)/"ionic"(>=1.7)。 */
	GEWUSHANHE_API FString BondType(double DeltaElectronegativity);

	/**
	 * 诱导效应沿 sigma 键链的衰减：effect(distance) = strength * exp(-alpha*distance)。
	 * 距离从取代基连接点算起（单键数）；alpha 默认 0.5（每键衰减约 60%）。
	 */
	GEWUSHANHE_API double InductiveAtDistance(double Strength, int32 BondDistance, double DecayAlpha = 0.5);

	/**
	 * 基团电子效应（数据驱动内置表）：如 -NO2/-CN/-CHO 吸电子(-I/-M)，
	 * -OH/-NH2/-CH3 推电子(+M/+I)，-H/-CH3 弱效应。未知基团返回 Neutral。
	 */
	GEWUSHANHE_API FGwsEffect SubstituentEffect(const FString& GroupId);

	/** 列出全部内置基团效应（供 UI 下拉与数据校验）。 */
	GEWUSHANHE_API TArray<FGwsEffect> SubstituentCatalog();

	/**
	 * 部分电荷可视化配色：带符号强度 s ∈ [-1,1]（负=吸电子富电子δ−，正=推电子缺电子δ+）。
	 * 教学配色：δ− 红、δ+ 蓝、中性灰。返回 sRGB 0..1。
	 */
	GEWUSHANHE_API FLinearColor ChargeColor(double SignedStrength);

	/** 把键极性映射到配色强度（signed）：负端为负、正端为正，幅值按电负性差归一。 */
	GEWUSHANHE_API double BondColorStrength(const FGwsBondPolarity& Polarity, bool bForAtomA);

	GEWUSHANHE_API FString SolverVersion();
}
