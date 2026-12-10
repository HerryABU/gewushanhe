// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

// UE 薄壳：10 个查询全部转发到纯 C++ 核心 GwsGeoQueryCore；
// 本类只保留 UObject/UINTERFACE 蓝图可见性，无查询逻辑。

#include "environment/gwsgeoqueryservice.h"
#include "core/gwsgeoquery.h"

FGwsSunState UGwsGeoQueryService::GetSun(double JulianDay, double LatitudeDeg, double LongitudeDeg, double AltitudeM) const
{
	return GwsGeoQueryCore::GetSun(JulianDay, LatitudeDeg, LongitudeDeg, AltitudeM);
}

FGwsMoonState UGwsGeoQueryService::GetMoon(double JulianDay, double LatitudeDeg, double LongitudeDeg) const
{
	return GwsGeoQueryCore::GetMoon(JulianDay, LatitudeDeg, LongitudeDeg);
}

double UGwsGeoQueryService::GetSolarElevation(double JulianDay, double LatitudeDeg, double LongitudeDeg, double AltitudeM) const
{
	return GwsGeoQueryCore::GetSolarElevation(JulianDay, LatitudeDeg, LongitudeDeg, AltitudeM);
}

double UGwsGeoQueryService::GetSolarAzimuth(double JulianDay, double LatitudeDeg, double LongitudeDeg, double AltitudeM) const
{
	return GwsGeoQueryCore::GetSolarAzimuth(JulianDay, LatitudeDeg, LongitudeDeg, AltitudeM);
}

FGwsKoppenClass UGwsGeoQueryService::GetClimate(double LatitudeDeg, double LongitudeDeg) const
{
	return GwsGeoQueryCore::GetClimate(LatitudeDeg, LongitudeDeg);
}

FGwsTemperatureState UGwsGeoQueryService::GetTemperature(double LatitudeDeg, double LongitudeDeg, double JulianDay) const
{
	return GwsGeoQueryCore::GetTemperature(LatitudeDeg, LongitudeDeg, JulianDay);
}

FGwsWindState UGwsGeoQueryService::GetWind(double LatitudeDeg, double LongitudeDeg, double JulianDay) const
{
	return GwsGeoQueryCore::GetWind(LatitudeDeg, LongitudeDeg, JulianDay);
}

FGwsOceanState UGwsGeoQueryService::GetOcean(double LatitudeDeg, double LongitudeDeg, double JulianDay) const
{
	return GwsGeoQueryCore::GetOcean(LatitudeDeg, LongitudeDeg, JulianDay);
}

FGwsTideState UGwsGeoQueryService::GetTide(double LatitudeDeg, double LongitudeDeg, double JulianDay) const
{
	return GwsGeoQueryCore::GetTide(LatitudeDeg, LongitudeDeg, JulianDay);
}

FGwsLightProbeState UGwsGeoQueryService::GetTerrainShadow(const FVector& LightDirection, const FGwsTerrainProbe& Probe) const
{
	return GwsGeoQueryCore::GetTerrainShadow(LightDirection, Probe);
}
