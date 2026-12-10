// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "core/gwsplanetephemeris.h"

namespace
{
	constexpr double GwsEphPi = 3.14159265358979323846;
	constexpr double GwsEphDeg = 180.0 / GwsEphPi;
	constexpr double GwsEphRad = GwsEphPi / 180.0;

	double GwsEphNorm360(double Degrees)
	{
		double R = FMath::Fmod(Degrees, 360.0);
		if (R < 0.0) R += 360.0;
		return R;
	}

	/** 按逗号切割一行 CSV（数据无引号/无转义，直接切）。 */
	TArray<FString> GwsEphSplitCsvLine(const FString& Line)
	{
		TArray<FString> Out;
		int32 Start = 0;
		for (int32 i = 0; i <= Line.Len(); ++i)
		{
			if (i == Line.Len() || Line[i] == TCHAR(','))
			{
				Out.Add(Line.Mid(Start, i - Start).TrimStartAndEnd());
				Start = i + 1;
			}
		}
		return Out;
	}
}

double GwsPlanetEphemeris::EvaluateSeries(const FVsopSeries& Series, double T)
{
	double Sum = 0.0;
	for (int32 Power = 0; Power < 6; ++Power)
	{
		double TermSum = 0.0;
		for (const FVsopTerm& Term : Series.ByPower[Power])
		{
			TermSum += Term.Amp * FMath::Cos(Term.Phase + Term.Freq * T);
		}
		Sum += FMath::Pow(T, static_cast<double>(Power)) * TermSum;
	}
	return Sum;
}

GwsPlanetEphemeris::FHelioPosition GwsPlanetEphemeris::Heliocentric(
	const FPlanetVsop& Planet, double JulianDay)
{
	const double T = (JulianDay - 2451545.0) / 36525.0;
	FHelioPosition P;
	P.LongitudeDeg = GwsEphNorm360(EvaluateSeries(Planet.L, T) * GwsEphDeg);
	P.LatitudeDeg = EvaluateSeries(Planet.B, T) * GwsEphDeg;
	P.RadiusAu = EvaluateSeries(Planet.R, T);
	return P;
}

double GwsPlanetEphemeris::GeocentricLongitudeDeg(const FPlanetVsop& Planet,
	const FPlanetVsop& Earth, double JulianDay)
{
	const FHelioPosition P = Heliocentric(Planet, JulianDay);
	const FHelioPosition E = Heliocentric(Earth, JulianDay);
	const double Pl = P.LongitudeDeg * GwsEphRad;
	const double El = E.LongitudeDeg * GwsEphRad;
	const double X = P.RadiusAu * FMath::Cos(Pl) - E.RadiusAu * FMath::Cos(El);
	const double Y = P.RadiusAu * FMath::Sin(Pl) - E.RadiusAu * FMath::Sin(El);
	return GwsEphNorm360(FMath::Atan2(Y, X) * GwsEphDeg);
}

double GwsPlanetEphemeris::SynodicPeriodDays(double PlanetSemiMajorAu)
{
	// 会合周期：1/S = |1/P_earth - 1/P_planet|；P = a^1.5 年。
	const double Pe = 365.2422;
	const double Pp = Pe * FMath::Pow(PlanetSemiMajorAu, 1.5);
	return 1.0 / FMath::Abs(1.0 / Pe - 1.0 / Pp);
}

bool GwsPlanetEphemeris::IsAtOpposition(const FPlanetVsop& Planet,
	const FPlanetVsop& Earth, double JulianDay, double ToleranceDeg)
{
	const double GeoLon = GeocentricLongitudeDeg(Planet, Earth, JulianDay);
	const double SunGeoLon = Heliocentric(Earth, JulianDay).LongitudeDeg;
	double Diff = FMath::Abs(GeoLon - SunGeoLon);
	if (Diff > 180.0) Diff = 360.0 - Diff;
	return FMath::Abs(Diff - 180.0) <= ToleranceDeg;
}

bool GwsPlanetEphemeris::ParseVsopCsv(const FString& CsvText,
	TMap<FString, FPlanetVsop>& OutPlanets, FString& OutError)
{
	OutPlanets.Reset();
	TArray<FString> Lines;
	CsvText.ParseIntoArrayLines(Lines);
	int32 ParsedTerms = 0;
	for (const FString& Line : Lines)
	{
		const FString Trimmed = Line.TrimStartAndEnd();
		if (Trimmed.IsEmpty() || Trimmed.StartsWith(TEXT("#"))) continue;
		const TArray<FString> Fields = GwsEphSplitCsvLine(Trimmed);
		if (Fields.Num() < 6)
		{
			OutError = FString::Printf(TEXT("VSOP CSV 字段不足：%s"), *Trimmed);
			return false;
		}
		const FString& PlanetName = Fields[0];
		const FString& Var = Fields[1];
		const int32 Power = FCString::Atoi(*Fields[2]);
		if (Power < 0 || Power > 5 || (Var != TEXT("L") && Var != TEXT("B") && Var != TEXT("R")))
		{
			OutError = FString::Printf(TEXT("VSOP CSV 变量/幂次非法：%s"), *Trimmed);
			return false;
		}
		FPlanetVsop& Planet = OutPlanets.FindOrAdd(PlanetName);
		Planet.Name = PlanetName;
		FVsopSeries* Series = Var == TEXT("L") ? &Planet.L : (Var == TEXT("B") ? &Planet.B : &Planet.R);
		FVsopTerm Term;
		Term.Amp = FCString::Atod(*Fields[3]);
		Term.Phase = FCString::Atod(*Fields[4]);
		Term.Freq = FCString::Atod(*Fields[5]);
		Series->ByPower[Power].Add(Term);
		++ParsedTerms;
	}
	if (ParsedTerms == 0)
	{
		OutError = TEXT("VSOP CSV 无有效系数");
		return false;
	}
	OutError.Empty();
	return true;
}
