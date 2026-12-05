// Copyright HerryABU. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "gwsgeoqueryinterface.h"
#include "gwsgeoqueryservice.generated.h"

/** Analytic implementation of the read-only geo service. Data-heavy layers can be added behind this facade. */
UCLASS(BlueprintType)
class GEWUSHANHE_API UGwsGeoQueryService : public UObject, public IGwsGeoQueryInterface
{
	GENERATED_BODY()

public:
	virtual FGwsSunState GetSun(double JulianDay, double LatitudeDeg, double LongitudeDeg, double AltitudeM) const override;
	virtual FGwsMoonState GetMoon(double JulianDay, double LatitudeDeg, double LongitudeDeg) const override;
	virtual double GetSolarElevation(double JulianDay, double LatitudeDeg, double LongitudeDeg, double AltitudeM) const override;
	virtual double GetSolarAzimuth(double JulianDay, double LatitudeDeg, double LongitudeDeg, double AltitudeM) const override;
	virtual FGwsKoppenClass GetClimate(double LatitudeDeg, double LongitudeDeg) const override;
	virtual FGwsTemperatureState GetTemperature(double LatitudeDeg, double LongitudeDeg, double JulianDay) const override;
	virtual FGwsWindState GetWind(double LatitudeDeg, double LongitudeDeg, double JulianDay) const override;
	virtual FGwsOceanState GetOcean(double LatitudeDeg, double LongitudeDeg, double JulianDay) const override;
	virtual FGwsTideState GetTide(double LatitudeDeg, double LongitudeDeg, double JulianDay) const override;
	virtual FGwsLightProbeState GetTerrainShadow(const FVector& LightDirection, const FGwsTerrainProbe& Probe) const override;
};
