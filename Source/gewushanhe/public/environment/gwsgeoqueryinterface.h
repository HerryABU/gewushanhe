// Copyright HerryABU. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "gwsgeotypes.h"
#include "gwsgeoqueryinterface.generated.h"

UINTERFACE(MinimalAPI)
class UGwsGeoQueryInterface : public UInterface
{
	GENERATED_BODY()
};

/** Read-only geo service required by 8.A.10. All writers go through the narrative override channel. */
class GEWUSHANHE_API IGwsGeoQueryInterface
{
	GENERATED_BODY()

public:
	virtual FGwsSunState GetSun(double JulianDay, double LatitudeDeg, double LongitudeDeg, double AltitudeM) const = 0;
	virtual FGwsMoonState GetMoon(double JulianDay, double LatitudeDeg, double LongitudeDeg) const = 0;
	virtual double GetSolarElevation(double JulianDay, double LatitudeDeg, double LongitudeDeg, double AltitudeM) const = 0;
	virtual double GetSolarAzimuth(double JulianDay, double LatitudeDeg, double LongitudeDeg, double AltitudeM) const = 0;
	virtual FGwsKoppenClass GetClimate(double LatitudeDeg, double LongitudeDeg) const = 0;
	virtual FGwsTemperatureState GetTemperature(double LatitudeDeg, double LongitudeDeg, double JulianDay) const = 0;
	virtual FGwsWindState GetWind(double LatitudeDeg, double LongitudeDeg, double JulianDay) const = 0;
	virtual FGwsOceanState GetOcean(double LatitudeDeg, double LongitudeDeg, double JulianDay) const = 0;
	virtual FGwsTideState GetTide(double LatitudeDeg, double LongitudeDeg, double JulianDay) const = 0;
	virtual FGwsLightProbeState GetTerrainShadow(const FVector& LightDirection, const FGwsTerrainProbe& Probe) const = 0;
};
