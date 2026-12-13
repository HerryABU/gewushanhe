// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include "CoreMinimal.h"

/**
 * CHEM-BOND 有机键线式（skeletal formula）解析与三维结构生成（用户追加需求）。
 *
 * 键线式的文本表示采用 SMILES 子集（与手绘键线式一一对应）：
 *   - 每个原子符号是一个"尖端/拐点碳"，未写出的键按价键自动补氢（尖端补氢）；
 *   - 环用数字闭合：C1CCCCC1=环己烷，c1ccccc1=苯（小写 c 为芳香碳）；
 *   - 分支用括号：CC(C)O=异丙醇；键级 - 单、= 双、# 三、: 芳香。
 *
 * 输出：分子图（原子/键/隐式氢）、分子式、确定性三维构象、棍棒/空间填充模型数据、
 *       红蓝电子云配色（δ− 红 / δ+ 蓝，复用 GwsElectronicEffect 的判据）。
 *
 * 纯静态函数、double、不依赖 Actor/World。三维坐标为右手系（数学惯例），
 * 转 UE 左手时由调用方经 GwsFrame 处理（手性转换只发生在 GwsFrame）。
 */
namespace GwsOrganicStructure
{
	/** 键级。 */
	enum class EGwsBondOrder : uint8
	{
		Single,
		Double,
		Triple,
		Aromatic
	};

	/** 分子图中的一个原子。 */
	struct FGwsAtom
	{
		FString Symbol;              // "C" / "O" / "c"(芳香) 等
		bool bAromatic = false;
		int32 ImplicitHydrogens = 0; // 尖端补氢数（按价键推算）
		double FormalCharge = 0.0;
		FVector Position;            // 三维构象坐标（a0 归一化，右手系）
	};

	/** 分子图中的一条键。 */
	struct FGwsBond
	{
		int32 AtomA = INDEX_NONE;
		int32 AtomB = INDEX_NONE;
		EGwsBondOrder Order = EGwsBondOrder::Single;
		bool bInRing = false;
	};

	/** 解析后的完整分子。 */
	struct FGwsMolecule
	{
		TArray<FGwsAtom> Atoms;
		TArray<FGwsBond> Bonds;
		FString Formula;             //  Hill 记法分子式，如 C6H6 / C2H6O
		FString Error;               // 解析失败原因（成功为空）
		bool bValid = false;
	};

	/** 棍棒模型的一根棍（端点索引 + 键级）。 */
	struct FGwsStick
	{
		int32 AtomA = INDEX_NONE;
		int32 AtomB = INDEX_NONE;
		EGwsBondOrder Order = EGwsBondOrder::Single;
	};

	/** 空间填充模型的一个球（索引 + 半径）。 */
	struct FGwsSphere
	{
		int32 AtomIndex = INDEX_NONE;
		double Radius = 1.0;
		FLinearColor Color = FLinearColor::White;
	};

	/**
	 * 解析键线式（SMILES 子集）为分子图，含尖端补氢与碳环闭合。
	 * 失败时 Molecule.bValid=false 并在 Error 写明原因。
	 */
	GEWUSHANHE_API FGwsMolecule Parse(const FString& Smiles);

	/**
	 * VSEPR 键角预测（度）：由孤对电子 + 配体电负性 + 原子半径推导，非硬编码常数。
	 * @param CenterSymbol 中心原子元素符号
	 * @param Coordination 配位原子数（不计孤对）
	 * @param LonePairs 孤对电子数（<=0 时按价电子自动推算）
	 * @param LigandSymbols 各配体元素符号（用于电负性/半径修正）
	 */
	GEWUSHANHE_API double PredictBondAngleDeg(const FString& CenterSymbol, int32 Coordination,
		int32 LonePairs, const TArray<FString>& LigandSymbols);

	/** 生成确定性三维构象（写入 Molecule.Atoms 的 Position）。链锯齿、环闭合、芳香环平面。 */
	GEWUSHANHE_API void GenerateConformer3D(FGwsMolecule& Molecule);

	/** 由分子图生成棍棒模型（键端点 + 键级）。 */
	GEWUSHANHE_API TArray<FGwsStick> BuildStickModel(const FGwsMolecule& Molecule);

	/**
	 * 生成空间填充模型：球半径按 covalent 半径缩放，颜色按 δ± 配色
	 * （红=富电子δ−，蓝=缺电子δ+，灰=中性，调用 GwsElectronicEffect::ChargeColor）。
	 */
	GEWUSHANHE_API TArray<FGwsSphere> BuildSpaceFillingModel(const FGwsMolecule& Molecule);

	/**
	 * 生成电子云配色的分段线性插值数据：每根键两端各一个带符号强度 [-1,1]，
	 * 供渲染层在两核之间插值出红蓝渐变（负=吸电子红，正=推电子蓝）。
	 */
	GEWUSHANHE_API TArray<double> BondChargeStrengths(const FGwsMolecule& Molecule);

	/** 把分子式按 Hill 记法规范化（C、H 在前，其余字母序）。 */
	GEWUSHANHE_API FString HillNotation(const TArray<FGwsAtom>& Atoms);

	GEWUSHANHE_API FString SolverVersion();
}
