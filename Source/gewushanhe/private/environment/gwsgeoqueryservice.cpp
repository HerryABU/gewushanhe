// Copyright HerryABU. All Rights Reserved.

#include "environment/gwsgeoqueryservice.h"
#include "environment/gwsastronomy.h"

FGwsSunState UGwsGeoQueryService::GetSun(double JulianDay, double LatitudeDeg, double LongitudeDeg, double AltitudeM) const
{
	return GwsAstronomy::ComputeSun(JulianDay, LatitudeDeg, LongitudeDeg, AltitudeM);
}

FGwsMoonState UGwsGeoQueryService::GetMoon(double JulianDay, double LatitudeDeg, double LongitudeDeg) const
{
	return GwsAstronomy::ComputeMoon(JulianDay, LatitudeDeg, LongitudeDeg);
}

double UGwsGeoQueryService::GetSolarElevation(double JulianDay, double LatitudeDeg, double LongitudeDeg, double AltitudeM) const
{
	return GwsAstronomy::ComputeSun(JulianDay, LatitudeDeg, LongitudeDeg, AltitudeM).ElevationDeg;
}

double UGwsGeoQueryService::GetSolarAzimuth(double JulianDay, double LatitudeDeg, double LongitudeDeg, double AltitudeM) const
{
	return GwsAstronomy::ComputeSun(JulianDay, LatitudeDeg, LongitudeDeg, AltitudeM).AzimuthDeg;
}

FGwsKoppenClass UGwsGeoQueryService::GetClimate(double LatitudeDeg, double LongitudeDeg) const
{
	FGwsKoppenClass Result;
	const double AbsLat = FMath::Abs(LatitudeDeg);
	if (AbsLat < 10.0)
	{
		Result.Code = TEXT("Af");
		Result.DisplayNameKey = TEXT("climate.tropical_rainforest");
	}
	else if (AbsLat < 20.0)
	{
		Result.Code = TEXT("Aw");
		Result.DisplayNameKey = TEXT("climate.tropical_savanna");
	}
	else if (AbsLat < 30.0)
	{
		Result.Code = LongitudeDeg > 0.0 && LongitudeDeg < 60.0 ? TEXT("BWh") : TEXT("Cfa");
		Result.DisplayNameKey = TEXT("climate.subtropical");
	}
	else if (AbsLat < 45.0)
	{
		Result.Code = TEXT("Cfb");
		Result.DisplayNameKey = TEXT("climate.temperate_oceanic");
	}
	else if (AbsLat < 60.0)
	{
		Result.Code = TEXT("Dfb");
		Result.DisplayNameKey = TEXT("climate.humid_continental");
	}
	else if (AbsLat < 70.0)
	{
		Result.Code = TEXT("Dfc");
		Result.DisplayNameKey = TEXT("climate.subarctic");
	}
	else
	{
		Result.Code = TEXT("ET");
		Result.DisplayNameKey = TEXT("climate.polar_tundra");
	}
	return Result;
}

FGwsTemperatureState UGwsGeoQueryService::GetTemperature(double LatitudeDeg, double LongitudeDeg, double JulianDay) const
{
	FGwsTemperatureState State;
	const double AbsLat = FMath::Abs(LatitudeDeg);
	const double Declination = GwsAstronomy::ComputeSolarDeclinationDeg(JulianDay);
	const double HemisphereSign = LatitudeDeg >= 0.0 ? 1.0 : -1.0;
	State.MeanCelsius = 30.0 - 0.55 * AbsLat + 12.0 * HemisphereSign * Declination * FMath::Cos(LatitudeDeg * PI / 180.0) / 23.44;
	State.DiurnalRangeCelsius = 4.0 + 8.0 * FMath::Clamp(AbsLat / 60.0, 0.0, 1.0);
	State.SeasonalAmplitudeCelsius = 3.0 + 0.45 * AbsLat;
	return State;
}

FGwsWindState UGwsGeoQueryService::GetWind(double LatitudeDeg, double LongitudeDeg, double JulianDay) const
{
	FGwsWindState State;
	const double AbsLat = FMath::Abs(LatitudeDeg);
	const int32 Month = GwsAstronomy::UtcFromJulianDate(JulianDay).GetMonth();
	const bool bNorthernSummer = Month >= 5 && Month <= 9;

	if (AbsLat < 30.0)
	{
		State.RegimeKey = TEXT("wind.trade_winds");
		State.DirectionDeg = LatitudeDeg >= 0.0 ? 45.0 : 135.0;
		State.SpeedMps = 6.0;
	}
	else if (AbsLat < 60.0)
	{
		State.RegimeKey = TEXT("wind.westerlies");
		State.DirectionDeg = LatitudeDeg >= 0.0 ? 240.0 : 120.0;
		State.SpeedMps = 9.0;
	}
	else
	{
		State.RegimeKey = TEXT("wind.polar_easterlies");
		State.DirectionDeg = LatitudeDeg >= 0.0 ? 30.0 : 150.0;
		State.SpeedMps = 5.0;
	}

	// Asian monsoon: summer flow from the ocean, winter flow from the continent.
	if (LongitudeDeg >= 60.0 && LongitudeDeg <= 150.0 && AbsLat >= 5.0 && AbsLat <= 35.0)
	{
		State.RegimeKey = bNorthernSummer ? TEXT("wind.summer_monsoon") : TEXT("wind.winter_monsoon");
		State.DirectionDeg = bNorthernSummer ? 180.0 : 0.0;
		State.SpeedMps = bNorthernSummer ? 11.0 : 8.0;
	}
	return State;
}

FGwsOceanState UGwsGeoQueryService::GetOcean(double LatitudeDeg, double LongitudeDeg, double JulianDay) const
{
	FGwsOceanState State;
	State.SeaSurfaceTemperatureCelsius = FMath::Clamp(GetTemperature(LatitudeDeg, LongitudeDeg, JulianDay).MeanCelsius, -1.8, 32.0);
	const double AbsLat = FMath::Abs(LatitudeDeg);
	if (AbsLat < 10.0)
	{
		State.RegimeKey = TEXT("ocean.equatorial_current");
		State.CurrentSpeedMps = 0.7;
		State.CurrentDirectionDeg = 270.0;
	}
	else if (AbsLat < 45.0)
	{
		State.RegimeKey = TEXT("ocean.western_boundary_current");
		State.CurrentSpeedMps = 1.2;
		State.CurrentDirectionDeg = LatitudeDeg >= 0.0 ? 20.0 : 200.0;
	}
	else
	{
		State.RegimeKey = TEXT("ocean.westerly_drift");
		State.CurrentSpeedMps = 0.4;
		State.CurrentDirectionDeg = 90.0;
	}
	State.SeaIceFraction = FMath::Clamp((AbsLat - 65.0) / 20.0, 0.0, 1.0);
	return State;
}

FGwsTideState UGwsGeoQueryService::GetTide(double LatitudeDeg, double LongitudeDeg, double JulianDay) const
{
	FGwsTideState State;
	const FGwsMoonState Moon = GwsAstronomy::ComputeMoon(JulianDay, LatitudeDeg, LongitudeDeg);
	const double Syzygy = FMath::Abs(FMath::Cos(Moon.PhaseDeg * PI / 180.0));
	State.AmplitudeM = FMath::Lerp(0.35, 1.20, Syzygy);
	State.TideKindKey = Syzygy > 0.9 ? TEXT("tide.spring") : (Syzygy < 0.1 ? TEXT("tide.neap") : TEXT("tide.normal"));
	State.NextHighTideHours = FMath::Fmod(12.42 - LongitudeDeg / 15.0 + 24.0, 24.0);
	return State;
}

FGwsLightProbeState UGwsGeoQueryService::GetTerrainShadow(const FVector& LightDirection, const FGwsTerrainProbe& Probe) const
{
	FGwsLightProbeState State;
	const FVector Normal = Probe.Normal.GetSafeNormal();
	const double Dot = FVector::DotProduct(LightDirection.GetSafeNormal(), Normal);
	State.ShadowFactor = Dot <= 0.0 ? 0.0 : FMath::Clamp(Dot, 0.0, 1.0);
	return State;
}
