// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include "CoreMinimal.h"

/**
 * CHEM-SPECTRA / CHEM-ATOM 原子谱线与能级求解器（需求 7.A.4，验收：可见光波长误差 <= 0.1 nm）。
 * 纯静态函数、SI/eV 单位、double 精度、不依赖 Actor/World。
 * 覆盖：Rydberg 公式（含约化质量修正）、Bohr 能级、Balmer/Lyman/Paschen 线系、电子排布构造原理。
 */
namespace GwsAtomSpectraSolver
{
	/** 类氢原子核电荷数 Z 的 Rydberg 常数（m^-1），含约化质量修正。 */
	GEWUSHANHE_API double RydbergConstantPerMeter(int32 AtomicNumber);

	/**
	 * Rydberg 公式：1/lambda = R_Z*(1/n_low^2 - 1/n_high^2)，返回真空波长（nm）。
	 * n_high > n_low >= 1，否则返回 0。
	 */
	GEWUSHANHE_API double WavelengthNanometer(int32 AtomicNumber, int32 NLow, int32 NHigh);

	/** Bohr 能级：E_n = -13.605693*Z^2/n^2（eV）。 */
	GEWUSHANHE_API double BohrEnergyEv(int32 AtomicNumber, int32 PrincipalQuantumNumber);

	/** 跃迁光子能量（eV）：|E_high - E_low|，恒为正。 */
	GEWUSHANHE_API double TransitionEnergyEv(int32 AtomicNumber, int32 NLow, int32 NHigh);

	/** 线系名："lyman"/"balmer"/"paschen"/"brackett"/"pfund"/"other"。 */
	GEWUSHANHE_API FString LineFamilyName(int32 NLow);

	/**
	 * 构造原理填充顺序（Madelung 规则）的轨道列表："1s","2s","2p","3s",...
	 * 供电子排布与 CI 校验轨道填充次序使用。
	 */
	GEWUSHANHE_API TArray<FString> AufbauOrder();

	/**
	 * 由原子序数按构造原理生成基态电子排布字符串，如 Z=11 -> "1s2 2s2 2p6 3s1"。
	 * 包含 Cr/Cu 等常见反常（半充满/全充满 d 亚层）修正。
	 */
	GEWUSHANHE_API FString ElectronConfiguration(int32 AtomicNumber);

	/** 单个亚层最大容量：2*(2l+1)，l: s=0,p=1,d=2,f=3。 */
	GEWUSHANHE_API int32 SubshellCapacity(int32 OrbitalL);

	/** 由亚层符号取角量子数 l："s"->0，"p"->1，"d"->2，"f"->3，其它 -1。 */
	GEWUSHANHE_API int32 SubshellLFromLetter(const FString& Letter);

	GEWUSHANHE_API FString SolverVersion();
}
