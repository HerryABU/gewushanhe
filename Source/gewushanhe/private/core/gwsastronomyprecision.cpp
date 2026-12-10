// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "core/gwsastronomyprecision.h"

namespace
{
	constexpr double GwsAstPi = 3.14159265358979323846;
	constexpr double GwsAstDegPerRad = 180.0 / GwsAstPi;
	constexpr double GwsAstRadPerDeg = GwsAstPi / 180.0;
	constexpr double GwsAstJ2000 = 2451545.0;
	constexpr double GwsAstTropicalYear = 365.2421897;
	constexpr double GwsAstSolarRadiusAu = 0.00465047;   // 太阳半径（AU）

	double GwsAstNorm360(double Degrees)
	{
		double R = FMath::Fmod(Degrees, 360.0);
		if (R < 0.0) R += 360.0;
		return R;
	}

	/** 从 J2000 起算的儒略世纪数。 */
	double GwsAstCenturies(double JD)
	{
		return (JD - GwsAstJ2000) / 36525.0;
	}

	/** 日地距离（AU）——低精度但满足视直径差演示。 */
	double GwsAstEarthSunDistanceAu(double JD)
	{
		const double T = GwsAstCenturies(JD);
		const double M = GwsAstNorm360(357.52911 + 35999.05029 * T - 0.0001537 * T * T) * GwsAstRadPerDeg;
		return 1.000001018 * (1.0 - 0.016708634 * FMath::Cos(M) - 0.000042037 * FMath::Cos(2.0 * M));
	}
}

double GwsAstroPrecision::J2000JulianDay() { return GwsAstJ2000; }
double GwsAstroPrecision::TropicalYearDays() { return GwsAstTropicalYear; }

double GwsAstroPrecision::GMSTDeg(double JD)
{
	const double T = GwsAstCenturies(JD);
	// IAU 1982：误差在 J2000 附近数十年内 < 1″。
	const double Gmst = 280.46061837
		+ 360.98564736629 * (JD - GwsAstJ2000)
		+ 0.000387933 * T * T
		- T * T * T / 38710000.0;
	return GwsAstNorm360(Gmst);
}

double GwsAstroPrecision::GASTDeg(double JD)
{
	const double T = GwsAstCenturies(JD);
	// 低精度章动 in longitude（IAU 1980 主项），用于真恒星时示意。
	const double Omega = GwsAstNorm360(125.04452 - 1934.136261 * T) * GwsAstRadPerDeg;
	const double L = GwsAstNorm360(280.4665 + 36000.7698 * T) * GwsAstRadPerDeg;
	const double LPrime = GwsAstNorm360(218.3165 + 481267.8813 * T) * GwsAstRadPerDeg;
	const double DPsiArcsec = -17.20 * FMath::Sin(Omega) - 1.32 * FMath::Sin(2.0 * L)
		- 0.23 * FMath::Sin(2.0 * LPrime) + 0.21 * FMath::Sin(2.0 * Omega);
	const double ObliquityDeg = 23.439291 - 0.0130042 * T;
	return GwsAstNorm360(GMSTDeg(JD) + (DPsiArcsec / 3600.0) * FMath::Cos(ObliquityDeg * GwsAstRadPerDeg));
}

double GwsAstroPrecision::RefractionArcmin(double TrueAltitudeDeg)
{
	if (TrueAltitudeDeg <= 0.0)
	{
		return 0.0;
	}
	// Saemundsson 公式：R(角分) = 1.02 / tan(h + 10.3/(h+5.11))，h 为视高度（度）。
	const double H = TrueAltitudeDeg;
	const double Denom = FMath::Tan((H + 10.3 / (H + 5.11)) * GwsAstRadPerDeg);
	if (FMath::IsNearlyZero(Denom)) return 0.0;
	return 1.02 / Denom;
}

double GwsAstroPrecision::ApparentAltitudeDeg(double TrueAltitudeDeg)
{
	if (TrueAltitudeDeg <= 0.0) return TrueAltitudeDeg;
	return TrueAltitudeDeg + RefractionArcmin(TrueAltitudeDeg) / 60.0;
}

double GwsAstroPrecision::SolarAngularDiameterArcsec(double JD)
{
	const double D = GwsAstEarthSunDistanceAu(JD);
	// 角半径 = asin(R_sun / d)，直径 * 2，转角秒。
	const double RadiusRad = FMath::Asin(FMath::Clamp(GwsAstSolarRadiusAu / D, -1.0, 1.0));
	return 2.0 * RadiusRad * GwsAstDegPerRad * 3600.0;
}

double GwsAstroPrecision::SolarIrradianceRatio(double JD)
{
	const double D = GwsAstEarthSunDistanceAu(JD);
	return 1.0 / (D * D);   // 平方反比
}

double GwsAstroPrecision::SolarEclipticLongitudeDeg(double JD)
{
	const double T = GwsAstCenturies(JD);
	// 太阳几何平黄经 + 平近点角（Meeus 低精度，精度约 0.01°）。
	const double L0 = GwsAstNorm360(280.46646 + 36000.76983 * T + 0.0003032 * T * T);
	const double M = GwsAstNorm360(357.52911 + 35999.05029 * T - 0.0001537 * T * T) * GwsAstRadPerDeg;
	const double C = (1.914602 - 0.004817 * T - 0.000014 * T * T) * FMath::Sin(M)
		+ (0.019993 - 0.000101 * T) * FMath::Sin(2.0 * M)
		+ 0.000289 * FMath::Sin(3.0 * M);
	return GwsAstNorm360(L0 + C);
}

double GwsAstroPrecision::PrecessionLongitudeDeg(double JD)
{
	const double T = GwsAstCenturies(JD);
	// IAU 1976 黄经**总岁差** p（度，T 为儒略世纪）：
	//   p = 5028.796″/世纪 + ...
	// 即 50.28796″/年 = 1.3968878°/世纪。
	// 注意：1.2812323 是 (zeta+z)/2 的旋转系数，不是黄经总岁差率，勿混用。
	return 1.3968878 * T + 0.0003864 * T * T + 0.0000183 * T * T * T;
}

double GwsAstroPrecision::GeocentricLongitudeRateDegPerDay(const FPlanetOrbit& Planet, double JD)
{
	// 数值微分地心视黄经：用开普勒轨道求行星与地球的日心黄经，再算地心视方向。
	const double Step = 0.5;   // 半日步长
	const auto GeocentricLongitude = [&](double J) -> double
	{
		const double T = GwsAstCenturies(J);
		// 地球轨道（近似）。
		const double Me = GwsAstNorm360(357.529 + 0.98560028 * (J - GwsAstJ2000)) * GwsAstRadPerDeg;
		const double Le = GwsAstNorm360(280.459 + 0.98564736 * (J - GwsAstJ2000));
		const double Re = 1.000001018 * (1.0 - 0.016708634 * FMath::Cos(Me));
		const FVector Earth(Re * FMath::Cos(Le * GwsAstRadPerDeg), Re * FMath::Sin(Le * GwsAstRadPerDeg), 0.0);

		// 行星轨道（开普勒，忽略倾角的黄道投影）。
		const double N = Planet.MeanAnomalyJ2000Deg + 360.0 / (GwsAstTropicalYear
			* FMath::Pow(Planet.SemiMajorAu, 1.5)) * (J - GwsAstJ2000);
		const double Mp = GwsAstNorm360(N) * GwsAstRadPerDeg;
		const double E = Mp + Planet.Eccentricity * FMath::Sin(Mp) * (1.0 + Planet.Eccentricity * FMath::Cos(Mp));
		const double Nu = 2.0 * FMath::Atan2(
			FMath::Sqrt(1.0 + Planet.Eccentricity) * FMath::Sin(E / 2.0),
			FMath::Sqrt(1.0 - Planet.Eccentricity) * FMath::Cos(E / 2.0));
		const double R = Planet.SemiMajorAu * (1.0 - Planet.Eccentricity * FMath::Cos(E));
		const double Lp = Planet.LongitudePerihelionDeg + Nu * GwsAstDegPerRad;
		const FVector PlanetPos(R * FMath::Cos(Lp * GwsAstRadPerDeg), R * FMath::Sin(Lp * GwsAstRadPerDeg), 0.0);

		const FVector Geo = PlanetPos - Earth;
		return GwsAstNorm360(FMath::Atan2(Geo.Y, Geo.X) * GwsAstDegPerRad);
	};
	double Before = GeocentricLongitude(JD - Step);
	double After = GeocentricLongitude(JD + Step);
	// 处理 360->0 跨越。
	double Delta = After - Before;
	if (Delta > 180.0) Delta -= 360.0;
	if (Delta < -180.0) Delta += 360.0;
	return Delta / (2.0 * Step);
}

bool GwsAstroPrecision::IsRetrograde(const FPlanetOrbit& Planet, double JD)
{
	return GeocentricLongitudeRateDegPerDay(Planet, JD) < 0.0;
}

FString GwsAstroPrecision::SolarTermName(int32 TermIndex)
{
	static const TCHAR* Names[24] = {
		TEXT("春分"), TEXT("清明"), TEXT("谷雨"), TEXT("立夏"), TEXT("小满"), TEXT("芒种"),
		TEXT("夏至"), TEXT("小暑"), TEXT("大暑"), TEXT("立秋"), TEXT("处暑"), TEXT("白露"),
		TEXT("秋分"), TEXT("寒露"), TEXT("霜降"), TEXT("立冬"), TEXT("小雪"), TEXT("大雪"),
		TEXT("冬至"), TEXT("小寒"), TEXT("大寒"), TEXT("立春"), TEXT("雨水"), TEXT("惊蛰")
	};
	const int32 Index = ((TermIndex % 24) + 24) % 24;
	return FString(Names[Index]);
}

double GwsAstroPrecision::SolarTermJulianDay(int32 Year, int32 TermIndex)
{
	// 目标太阳视黄经 = 15° * TermIndex（0=春分）。
	const double TargetLongitude = GwsAstNorm360(15.0 * TermIndex);
	// 初始估计：以该年春分为锚点，节气按回归年等分。
	// JD of Jan 1 of Year (Gregorian), using Meeus formula.
	const int32 Y = Year;
	const int32 M = 1;
	const double JDJan1 = 367.0 * Y - FMath::Floor(7.0 * (Y + FMath::Floor((M + 9.0) / 12.0)) / 4.0)
		+ FMath::Floor(275.0 * M / 9.0) + 1721013.5;
	const double Guess = JDJan1 + GwsAstTropicalYear * (15.0 * TermIndex) / 360.0 + 80.0;

	// 二分：太阳黄经单调增（每日约 1°），窗口 ±20 日。
	double Lo = Guess - 20.0;
	double Hi = Guess + 20.0;
	auto LongDiff = [&](double JD)
	{
		double Diff = SolarEclipticLongitudeDeg(JD) - TargetLongitude;
		if (Diff > 180.0) Diff -= 360.0;
		if (Diff < -180.0) Diff += 360.0;
		return Diff;
	};
	for (int32 i = 0; i < 60; ++i)
	{
		const double Mid = (Lo + Hi) * 0.5;
		if (LongDiff(Mid) < 0.0) Lo = Mid;
		else Hi = Mid;
	}
	return (Lo + Hi) * 0.5;
}
