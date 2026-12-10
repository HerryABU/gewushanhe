// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include "gwsstdtypes.h"

#include <string>
#include <vector>
#include <map>
#include <cstdint>
#include <cmath>

struct FGwsSunState
{ double JulianDay = 0.0; double DeclinationDeg = 0.0; double RightAscensionDeg = 0.0; double DistanceAu = 1.0; double ElevationDeg = 0.0; double AzimuthDeg = 0.0; double RefractedElevationDeg = 0.0; double SunriseUtcHours = -1.0; double SunsetUtcHours = -1.0;
	/** Daylight length in hours: 0 in polar night, 24 in polar day, -1 if undefined. */ double DayLengthHours = -1.0;
	/** Half the solar day arc in degrees; defines the terminator's latitude cut. */ double SunriseHourAngleDeg = -1.0;
};

struct FGwsMoonState
{ double JulianDay = 0.0; double PhaseDeg = 0.0; double IlluminationFraction = 0.0; double DistanceKm = 384400.0; double ElevationDeg = 0.0; double AzimuthDeg = 0.0;
};

struct FGwsKoppenClass
{ std::string Code; std::string DisplayNameKey;
};

struct FGwsTemperatureState
{ double MeanCelsius = 0.0; double DiurnalRangeCelsius = 0.0; double SeasonalAmplitudeCelsius = 0.0;
};

struct FGwsWindState
{ double SpeedMps = 0.0; double DirectionDeg = 0.0; std::string RegimeKey;
};

struct FGwsOceanState
{ double SeaSurfaceTemperatureCelsius = 0.0; double CurrentSpeedMps = 0.0; double CurrentDirectionDeg = 0.0; double SeaIceFraction = 0.0; std::string RegimeKey;
};

struct FGwsTideState
{ double AmplitudeM = 0.0; double NextHighTideHours = 0.0; std::string TideKindKey;
};

struct FGwsTerrainProbe
{ GwsStdVec3 Location = GwsStdVec3::ZeroVector(); GwsStdVec3 Normal = GwsStdVec3::UpVector();
};

struct FGwsLightProbeState
{

	// 1.0 = fully lit, 0.0 = fully shadowed. double ShadowFactor = 1.0;
};
