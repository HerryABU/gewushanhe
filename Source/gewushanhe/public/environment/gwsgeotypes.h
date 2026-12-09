// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include "CoreMinimal.h"
#include "gwsgeotypes.generated.h"

USTRUCT(BlueprintType)
struct FGwsSunState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) double JulianDay = 0.0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) double DeclinationDeg = 0.0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) double RightAscensionDeg = 0.0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) double DistanceAu = 1.0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) double ElevationDeg = 0.0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) double AzimuthDeg = 0.0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) double RefractedElevationDeg = 0.0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) double SunriseUtcHours = -1.0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) double SunsetUtcHours = -1.0;
	/** Daylight length in hours: 0 in polar night, 24 in polar day, -1 if undefined. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) double DayLengthHours = -1.0;
	/** Half the solar day arc in degrees; defines the terminator's latitude cut. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) double SunriseHourAngleDeg = -1.0;
};

USTRUCT(BlueprintType)
struct FGwsMoonState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) double JulianDay = 0.0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) double PhaseDeg = 0.0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) double IlluminationFraction = 0.0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) double DistanceKm = 384400.0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) double ElevationDeg = 0.0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) double AzimuthDeg = 0.0;
};

USTRUCT(BlueprintType)
struct FGwsKoppenClass
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Code;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString DisplayNameKey;
};

USTRUCT(BlueprintType)
struct FGwsTemperatureState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) double MeanCelsius = 0.0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) double DiurnalRangeCelsius = 0.0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) double SeasonalAmplitudeCelsius = 0.0;
};

USTRUCT(BlueprintType)
struct FGwsWindState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) double SpeedMps = 0.0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) double DirectionDeg = 0.0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString RegimeKey;
};

USTRUCT(BlueprintType)
struct FGwsOceanState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) double SeaSurfaceTemperatureCelsius = 0.0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) double CurrentSpeedMps = 0.0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) double CurrentDirectionDeg = 0.0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) double SeaIceFraction = 0.0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString RegimeKey;
};

USTRUCT(BlueprintType)
struct FGwsTideState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) double AmplitudeM = 0.0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) double NextHighTideHours = 0.0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString TideKindKey;
};

USTRUCT(BlueprintType)
struct FGwsTerrainProbe
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector Location = FVector::ZeroVector;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector Normal = FVector::UpVector;
};

USTRUCT(BlueprintType)
struct FGwsLightProbeState
{
	GENERATED_BODY()

	// 1.0 = fully lit, 0.0 = fully shadowed.
	UPROPERTY(EditAnywhere, BlueprintReadWrite) double ShadowFactor = 1.0;
};
