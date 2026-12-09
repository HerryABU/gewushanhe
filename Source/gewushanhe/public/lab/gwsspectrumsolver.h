// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include "CoreMinimal.h"

/**
 * CHEM-SPECTRA 光谱呈现求解器（参考「氢原子发射光谱交互演示」设计）。
 * 与 GwsAtomSpectraSolver 的分工：
 *   - GwsAtomSpectraSolver 给严格 Rydberg 波长（真空值，nm）与 Bohr 能级；
 *   - 本模块给「呈现层」：波长→RGB、谱线指纹库、跃迁权重、光谱屏坐标映射。
 *
 * 全部纯静态函数、double、不依赖 Actor/World。
 * 波长一律用真空值（nm）；可见区 380–780 nm，紫外 <380、红外 >780 单独标记。
 */
namespace GwsSpectrumSolver
{
	/** 元素谱线（指纹库一条）：波长 nm、相对强度 0..1、是否可见。 */
	struct FGwsSpectralLine
	{
		double WavelengthNm = 0.0;
		double RelativeIntensity = 1.0;
		bool bVisible = false;
	};

	/** 元素指纹条目：元素符号 + 谱线表。 */
	struct FGwsElementFingerprint
	{
		FString Symbol;                 // "H" / "Na" / "Hg"
		FString DisplayNameKey;         // 本地化 key
		TArray<FGwsSpectralLine> Lines;
	};

	/** 波长是否可见（380..780 nm）。 */
	GEWUSHANHE_API bool IsVisible(double WavelengthNm);

	/** 波段名："ultraviolet"/"visible"/"infrared"。 */
	GEWUSHANHE_API FString BandName(double WavelengthNm);

	/**
	 * 可见光波长→sRGB 近似（参考演示的分段线性 + 边缘衰减方案）。
	 * 返回 0..1 的 (R,G,B)；不可见光返回淡紫（紫外）/淡棕（红外）以便标注。
	 */
	GEWUSHANHE_API FLinearColor WavelengthToRgb(double WavelengthNm);

	/** 氢/钠/汞谱线指纹库（数据来自 NIST ASD，经 gen-lab-data.py 生成同款）。 */
	GEWUSHANHE_API TArray<FGwsElementFingerprint> FingerprintLibrary();

	/**
	 * 氢原子跃迁→波长（nm），封装 GwsAtomSpectraSolver 的严格 Rydberg 值，
	 * 方便呈现层直接调用。nHigh>nLow>=1，否则 0。
	 */
	GEWUSHANHE_API double HydrogenTransitionNm(int32 NLow, int32 NHigh);

	/**
	 * 光谱屏纵坐标：给定画布高/上下边距，映射波长到 y（可见区红上紫下）。
	 * 紫外/红外落在可见区之外的窄带。返回值单位像素。
	 */
	GEWUSHANHE_API double ScreenYForWavelength(double WavelengthNm, double ScreenTopPx, double ScreenBottomPx);

	/** 光谱对比图横坐标：波长 lmin..lmax 线性映射到 x0..x1。 */
	GEWUSHANHE_API double SpectrumXForWavelength(double WavelengthNm, double LMinNm, double LMaxNm,
		double X0Px, double X1Px);

	GEWUSHANHE_API FString SolverVersion();
}
