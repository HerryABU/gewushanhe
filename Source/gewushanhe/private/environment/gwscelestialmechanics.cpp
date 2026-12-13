// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "environment/gwscelestialmechanics.h"
#include "environment/gwsastronomy.h"
#include "gwssymbolicmath.h"

namespace
{
	constexpr double GwsCelPi = 3.14159265358979323846;
	constexpr double GwsCelRad = GwsCelPi / 180.0;
	constexpr double GwsCelDeg = 180.0 / GwsCelPi;
	constexpr double GwsCelAuKm = 149597870.7;

	double GwsCelNorm360(double D)
	{
		double R = FMath::Fmod(D, 360.0);
		if (R < 0.0) R += 360.0;
		return R;
	}

	double GwsCelNorm180(double D)
	{
		const double R = GwsCelNorm360(D);
		return R > 180.0 ? R - 360.0 : R;
	}

	/** 春分点进动/章动用的简化太阳黄经；与 ComputeSolarDeclinationDeg 的历元一致。 */
	double GwsCelSolarLongitude(double Jd)
	{
		const double T = (Jd - 2451545.0) / 36525.0;
		const double L = GwsCelNorm360(280.46646 + T * (36000.76983 + T * 0.0003032));
		const double Omega = 125.04 - 1934.136 * T;
		return GwsCelNorm360(L - 0.00569 - 0.00478 * FMath::Sin(Omega * GwsCelRad));
	}

	struct FPlanetElements
	{
		const TCHAR* Name;
		double A, E, I, Omega, ArgP, M0, Period;
	};

	const FPlanetElements PlanetTable[] = {
		{ TEXT("Mercury"), 0.38709927, 0.20563593, 7.00497902,  48.33076593,  77.45779628,  252.25032350,   87.9691 },
		{ TEXT("Venus"),   0.72333566, 0.00677672, 3.39467605,  76.67984255, 131.60246718,  181.97909950,  224.7010 },
		{ TEXT("Earth"),   1.00000261, 0.01671123, 0.00000000,  -11.26064000, 102.93768193,  100.46457166,  365.2564 },
		{ TEXT("Mars"),    1.52371034, 0.09339410, 1.84969142,  49.55953891, -23.94362959,   -4.55343205,  686.9800 },
		{ TEXT("Jupiter"), 5.20288700, 0.04838624, 1.30439695, 100.47390909,  14.72847983,   34.39644051, 4332.5890 },
		{ TEXT("Saturn"),  9.53667594, 0.05386179, 2.48599187, 113.66242448,  92.59887831,   49.95424423,10759.2200 },
		{ TEXT("Uranus"), 19.18916464, 0.04725744, 0.77263783,  74.01692503, 170.95427630,  313.23810451,30685.4000 },
		{ TEXT("Neptune"),30.06992276, 0.00859048, 1.77004347, 131.78422574,  44.96476227,  -55.12002969,60189.0000 }
	};

	/** 限制性三体共线点的有效势导数；x 为质心归一化坐标。 */
	double CollinearDerivative(double X, double Mu)
	{
		const double R1 = FMath::Abs(X + Mu);
		const double R2 = FMath::Abs(X - (1.0 - Mu));
		if (R1 < 1e-9 || R2 < 1e-9)
			return TNumericLimits<double>::Max();
		return X - (1.0 - Mu) * (X + Mu) / (R1 * R1 * R1)
		         - Mu * (X - (1.0 - Mu)) / (R2 * R2 * R2);
	}

	bool SolveCollinear(double Initial, double Mu, double& OutX)
	{
		double X = Initial;
		for (int32 I = 0; I < 128; ++I)
		{
			const double F = CollinearDerivative(X, Mu);
			const double H = 1e-7;
			const double Fp = (CollinearDerivative(X + H, Mu) - CollinearDerivative(X - H, Mu)) / (2.0 * H);
			if (!FMath::IsFinite(F) || !FMath::IsFinite(Fp) || FMath::Abs(Fp) < 1e-12)
				return false;
			const double Delta = F / Fp;
			X -= Delta;
			if (FMath::Abs(Delta) < 1e-13)
			{
				OutX = X;
				return true;
			}
		}
		OutX = X;
		return false;
	}
}

FVector GwsCelestialMechanics::RightHandedFromEcliptic(double LongitudeDeg, double LatitudeDeg)
{
	const double L = LongitudeDeg * GwsCelRad;
	const double B = LatitudeDeg * GwsCelRad;
	return FVector(FMath::Cos(B) * FMath::Cos(L), FMath::Cos(B) * FMath::Sin(L), FMath::Sin(B));
}

FVector GwsCelestialMechanics::UeFromRightHandedEcliptic(const FVector& Ecliptic)
{
	// 右手黄道 +X(春分)→地理北、+Y→地理东、+Z→上；只经 GwsFrame 做手性转换。
	const FVector Unit = Ecliptic.GetSafeNormal();
	const double LongitudeDeg = FMath::Atan2(Unit.Y, Unit.X) * GwsCelDeg;
	const double LatitudeDeg = FMath::Asin(FMath::Clamp(Unit.Z, -1.0, 1.0)) * GwsCelDeg;
	return GwsFrame::LeftHandedDirection(LongitudeDeg, LatitudeDeg);
}

double GwsCelestialMechanics::ComputeSolarEclipticLongitudeDeg(double JulianDay)
{
	return GwsCelSolarLongitude(JulianDay);
}

FGwsLunarOrbitState GwsCelestialMechanics::ComputeLunarOrbit(double JulianDay)
{
	FGwsLunarOrbitState S;
	S.JulianDay = JulianDay;
	const double D = JulianDay - 2451545.0;

	// Meeus 低精度项：平均黄经、平近点角、交点退行、白道纬度幅角。
	const double MeanLongitude = GwsCelNorm360(218.3164477 + 13.17639648 * D);
	const double MeanAnomaly = GwsCelNorm360(134.9633964 + 13.06499295 * D);
	const double Node = GwsCelNorm360(125.08 - 0.0529538083 * D);
	const double ArgumentOfLatitude = GwsCelNorm360(93.2720950 + 13.22935024 * D);

	S.EclipticLongitudeDeg = GwsCelNorm360(MeanLongitude + 6.289 * FMath::Sin(MeanAnomaly * GwsCelRad));
	S.EclipticLatitudeDeg = 5.128 * FMath::Sin(ArgumentOfLatitude * GwsCelRad);
	S.AscendingNodeDeg = Node;
	S.InclinationDeg = 5.145;
	S.DistanceKm = 385001.0 - 20905.0 * FMath::Cos(MeanAnomaly * GwsCelRad);

	S.RightHandedDirection = RightHandedFromEcliptic(S.EclipticLongitudeDeg, S.EclipticLatitudeDeg);
	const double I = S.InclinationDeg * GwsCelRad;
	const double O = Node * GwsCelRad;
	// 白道极：绕黄经节点把黄道北极倾斜 I。
	S.RightHandedPole = FVector(FMath::Sin(I) * FMath::Sin(O), -FMath::Sin(I) * FMath::Cos(O), FMath::Cos(I)).GetSafeNormal();
	return S;
}

FGwsEclipseState GwsCelestialMechanics::ComputeEclipse(double JulianDay)
{
	FGwsEclipseState E;
	E.JulianDay = JulianDay;

	const FGwsLunarOrbitState Moon = ComputeLunarOrbit(JulianDay);
	const double SunLongitude = GwsCelSolarLongitude(JulianDay);
	const double SunDistanceAu = GwsAstronomy::ComputeEarthSunDistanceAu(JulianDay);
	const double SunDistanceKm = SunDistanceAu * GwsCelAuKm;

	// 视半径（度）：太阳 959.63"，月球用 1737.4 km / 地月距离。
	const double SunRadiusDeg = (959.63 / 3600.0) / SunDistanceAu;
	const double MoonRadiusDeg = FMath::Atan(1737.4 / Moon.DistanceKm) * GwsCelDeg;

	const double DeltaLongitude = GwsCelNorm180(Moon.EclipticLongitudeDeg - SunLongitude) * FMath::Cos(Moon.EclipticLatitudeDeg * GwsCelRad);
	const double DeltaLatitude = Moon.EclipticLatitudeDeg;

	// 日食：朔（Δλ≈0）
	const double SolarSeparation = FMath::Sqrt(DeltaLongitude * DeltaLongitude + DeltaLatitude * DeltaLatitude);
	E.SeparationDeg = SolarSeparation;
	if (SolarSeparation <= SunRadiusDeg + MoonRadiusDeg)
	{
		E.Kind = (MoonRadiusDeg > SunRadiusDeg && SolarSeparation <= MoonRadiusDeg - SunRadiusDeg)
			? EGwsEclipseKind::SolarTotal
			: ((SunRadiusDeg > MoonRadiusDeg && SolarSeparation <= SunRadiusDeg - MoonRadiusDeg)
				? EGwsEclipseKind::SolarAnnular : EGwsEclipseKind::SolarPartial);
		E.Magnitude = FMath::Clamp((SunRadiusDeg + MoonRadiusDeg - SolarSeparation) / (2.0 * SunRadiusDeg), 0.0, 2.0);
		E.Obscuration = FMath::Clamp(E.Magnitude, 0.0, 1.0);
		return E;
	}

	// 月食：望（Δλ≈180）。地影在月球处：本影半径约 4600 km，半影约 8100 km。
	const double OppositionLongitude = GwsCelNorm180(Moon.EclipticLongitudeDeg - SunLongitude - 180.0)
		* FMath::Cos(Moon.EclipticLatitudeDeg * GwsCelRad);
	const double LunarSeparation = FMath::Sqrt(OppositionLongitude * OppositionLongitude + DeltaLatitude * DeltaLatitude);
	const double UmbraRadiusDeg = FMath::Atan(4600.0 / Moon.DistanceKm) * GwsCelDeg;
	const double PenumbraRadiusDeg = FMath::Atan(8100.0 / Moon.DistanceKm) * GwsCelDeg;
	E.SeparationDeg = LunarSeparation;
	if (LunarSeparation <= PenumbraRadiusDeg + MoonRadiusDeg)
	{
		if (LunarSeparation + MoonRadiusDeg <= UmbraRadiusDeg)
		{
			E.Kind = EGwsEclipseKind::LunarTotal;
			E.Magnitude = 1.0;
		}
		else if (LunarSeparation <= UmbraRadiusDeg + MoonRadiusDeg)
		{
			E.Kind = EGwsEclipseKind::LunarPartial;
			E.Magnitude = FMath::Clamp((UmbraRadiusDeg + MoonRadiusDeg - LunarSeparation) / (2.0 * MoonRadiusDeg), 0.0, 1.0);
		}
		else
		{
			E.Kind = EGwsEclipseKind::LunarPenumbral;
			E.Magnitude = FMath::Clamp((PenumbraRadiusDeg + MoonRadiusDeg - LunarSeparation) / (2.0 * MoonRadiusDeg), 0.0, 1.0);
		}
		E.Obscuration = E.Magnitude;
	}
	return E;
}

FGwsLagrangeState GwsCelestialMechanics::ComputeLagrangePoints(double MassRatio, double SeparationKm)
{
	FGwsLagrangeState S;
	const double Mu = FMath::Clamp(MassRatio, 1e-12, 0.5);
	S.MassRatio = Mu;
	S.SeparationKm = SeparationKm;

	// 精确常数走 GwsSym：1/3 用于 Hill 半径初值，√3/2 用于三角点。
	const double OneThird = GwsSym::Fraction(1, 3).Approximate();
	const double HalfSqrt3 = (GwsSym::Sqrt(3) / GwsSym::Integer(2)).Approximate();
	const double Hill = FMath::Pow(Mu * OneThird, OneThird);

	double X1 = 0.0, X2 = 0.0, X3 = 0.0;
	SolveCollinear((1.0 - Mu) - Hill, Mu, X1);
	SolveCollinear((1.0 - Mu) + Hill, Mu, X2);
	SolveCollinear(-(1.0 + 5.0 * Mu / 12.0), Mu, X3);

	const double X4 = 0.5 - Mu;
	S.PositionsKm.Add(FVector(X1, 0.0, 0.0) * SeparationKm);
	S.PositionsKm.Add(FVector(X2, 0.0, 0.0) * SeparationKm);
	S.PositionsKm.Add(FVector(X3, 0.0, 0.0) * SeparationKm);
	S.PositionsKm.Add(FVector(X4,  HalfSqrt3, 0.0) * SeparationKm);
	S.PositionsKm.Add(FVector(X4, -HalfSqrt3, 0.0) * SeparationKm);
	return S;
}

TArray<FGwsPlanetPosition> GwsCelestialMechanics::ComputeSolarSystem(double JulianDay)
{
	TArray<FGwsPlanetPosition> Out;
	for (const FPlanetElements& P : PlanetTable)
	{
		FGwsKeplerElements E;
		E.SemiMajorAxisAu = P.A;
		E.Eccentricity = P.E;
		E.InclinationDeg = P.I;
		E.RaanDeg = P.Omega;
		E.ArgumentOfPeriapsisDeg = P.ArgP;
		E.MeanAnomalyAtEpochDeg = P.M0;
		E.EpochJulianDay = 2451545.0;
		E.PeriodDays = P.Period;
		FGwsPlanetPosition Item;
		Item.Name = P.Name;
		Item.RightHandedAu = GwsAstronomy::ComputeOrbitalPositionAu(E, JulianDay);
		Out.Add(MoveTemp(Item));
	}
	return Out;
}
