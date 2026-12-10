// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include "CoreMinimal.h"

/**
 * 天文精度纯核心（需求 8.A.2 / 8.A.3，验收对照天文年历）。
 * 零 UE 框架依赖，自带算法，不依赖 environment/gwsastronomy（保持 core 解耦）。
 *
 * 实现项：
 *   - GMST/GAST：IAU 1982 格林尼治平/真恒星时（误差 < 1″）；
 *   - Saemundsson 大气折射（目视太阳高度修正）；
 *   - 太阳视直径（近日/远日 ±1.7% 差）+ 视辐照度差；
 *   - 行星逆行：地心视黄经导数判号（非脚本写死）；
 *   - IAU 1976 黄经岁差（数千年尺度漂移）；
 *   - 24 节气：太阳视黄经每 15° 交点。
 *
 * 全部 double；π 用本地 double 常量（不用 UE 的 float PI 宏）；确定性、无随机。
 */
namespace GwsAstroPrecision
{
	/** IAU 1982 格林尼治平恒星时（度，0..360）。 */
	GEWUSHANHE_API double GMSTDeg(double JulianDay);

	/** 格林尼治真恒星时（度，含低精度章动 in longitude * cos(obliquity)）。 */
	GEWUSHANHE_API double GASTDeg(double JulianDay);

	/** Saemundsson 大气折射量（角分）；h 为真地平高度（度）。h<0 返回 0。 */
	GEWUSHANHE_API double RefractionArcmin(double TrueAltitudeDeg);

	/** 施加大气折射后的视地平高度（度）。 */
	GEWUSHANHE_API double ApparentAltitudeDeg(double TrueAltitudeDeg);

	/** 太阳视直径（角秒）；随日地距离变化。 */
	GEWUSHANHE_API double SolarAngularDiameterArcsec(double JulianDay);

	/** 相对平均距离的辐照度比（近日点约 +6.9%，远日点约 -6.3%）。 */
	GEWUSHANHE_API double SolarIrradianceRatio(double JulianDay);

	/** 太阳视黄经（度，低精度公式，足够节气判定）。 */
	GEWUSHANHE_API double SolarEclipticLongitudeDeg(double JulianDay);

	/** IAU 1976 黄经岁差量（度，相对 J2000）。 */
	GEWUSHANHE_API double PrecessionLongitudeDeg(double JulianDay);

	/** 行星轨道根数（J2000 近似，用于逆行判定）。 */
	struct FPlanetOrbit
	{
		double SemiMajorAu = 0.0;
		double Eccentricity = 0.0;
		double InclinationDeg = 0.0;
		double LongitudePerihelionDeg = 0.0;
		double LongitudeNodeDeg = 0.0;
		double MeanAnomalyJ2000Deg = 0.0;
	};

	/** 地心视黄经对时间的导数（度/日）；负为逆行。 */
	GEWUSHANHE_API double GeocentricLongitudeRateDegPerDay(const FPlanetOrbit& Planet, double JulianDay);

	/** 该时刻行星是否逆行（导数 < 0）。 */
	GEWUSHANHE_API bool IsRetrograde(const FPlanetOrbit& Planet, double JulianDay);

	/** 24 节气名称（索引 0=春分(黄经0°), 1=清明(15°), ... 23=惊蛰(345°)）。 */
	GEWUSHANHE_API FString SolarTermName(int32 TermIndex);

	/**
	 * 求某年某节气的儒略日（二分迭代，误差 < 0.01 日）。
	 * @param Year 公历年（如 2026）
	 * @param TermIndex 0..23（0=春分，黄经 0°）
	 */
	GEWUSHANHE_API double SolarTermJulianDay(int32 Year, int32 TermIndex);

	/** 常量：回归年长度（日）、J2000 儒略日。 */
	GEWUSHANHE_API double TropicalYearDays();
	GEWUSHANHE_API double J2000JulianDay();
}
