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
 * 行星星历纯核心（需求 8.A.2）：基于 VSOP87B 截断级数（真实 IMCCE 系数）。
 * 数据资产：Content/geo/astronomy/planets/VSOP87-truncated.json
 *   来源 VSOP87B (Bretagnon & Francou, IMCCE)，每变量每 T 幂取幅度最大的 6 项。
 *   精度：角分~角秒级（视项数与年份），非完整 VSOP87（数百项），不足以航天导航。
 *
 * 公式：L,B,R = Σ_{n=0..5} T^n · Σ_i A_i·cos(B_i + C_i·T)，T=儒略世纪。
 * 全 double；确定性；零 UE 框架依赖（UE6 可迁移）。只写代码不启动。
 */
namespace GwsPlanetEphemeris
{
	/** 一个 VSOP87 截断项：amp·cos(phase + freq·T)。 */
	struct FVsopTerm
	{
		double Amp = 0.0;     // 振幅（弧度或 AU）
		double Phase = 0.0;   // 相位（弧度）
		double Freq = 0.0;    // 频率（弧度/世纪）
	};

	/** 一个变量的级数（按 T 幂分层）。 */
	struct FVsopSeries
	{
		std::vector<FVsopTerm> ByPower[6];
	};

	/** 一颗行星的 VSOP87B 级数。 */
	struct FPlanetVsop
	{
		std::string Name;
		FVsopSeries L;   // 日心黄经（弧度）
		FVsopSeries B;   // 日心黄纬（弧度）
		FVsopSeries R;   // 日心距（AU）
	};

	/** 行星日心位置。 */
	struct FHelioPosition
	{
		double LongitudeDeg = 0.0;
		double LatitudeDeg = 0.0;
		double RadiusAu = 0.0;
	};

	/** 求 VSOP87B 级数在某 T 的值。 */
	double EvaluateSeries(const FVsopSeries& Series, double T);

	/** 计算行星日心位置。 */
	FHelioPosition Heliocentric(const FPlanetVsop& Planet, double JulianDay);

	/**
	 * 地心视黄经（度）：由行星日心黄经/距与地球日心位置合成。
	 * @param Earth 地球 VSOP 级数（VSOP87B Earth）
	 */
	double GeocentricLongitudeDeg(const FPlanetVsop& Planet,
		const FPlanetVsop& Earth, double JulianDay);

	/** 会合周期（日）：1/S = |1/P_earth - 1/P_planet|，P 用开普勒第三定律。 */
	double SynodicPeriodDays(double PlanetSemiMajorAu);

	/** 冲日（outer planet）判定：地心黄经与日心黄经相差约 180°。 */
	bool IsAtOpposition(const FPlanetVsop& Planet,
		const FPlanetVsop& Earth, double JulianDay, double ToleranceDeg = 1.0);

	/**
	 * 从扁平化 CSV 文本解析行星级数（轻量解析，纯 C++，无 JSON 库依赖）。
	 * 格式：planet,var(L/B/R),power(0-5),amp,phase(rad),freq(rad/century)
	 * 数据文件 Content/geo/astronomy/planets/VSOP87-truncated.csv（由真实 VSOP87B 提取）。
	 */
	bool ParseVsopCsv(const std::string& CsvText,
		std::map<std::string, FPlanetVsop>& OutPlanets, std::string& OutError);
}
