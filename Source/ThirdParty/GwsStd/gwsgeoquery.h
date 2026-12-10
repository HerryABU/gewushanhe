// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include "gwsstdtypes.h"

#include <string>
#include <vector>
#include <map>
#include <cmath>
#include <cstdint>
#include <algorithm>
#include "gwsgeotypes.h"   // data protocol structs (value semantics only)

/**
 * 地理查询纯核心（零 UE 逻辑依赖）：从 UGwsGeoQueryService 抽出全部 10 个查询函数。
 * 原实现本就只调 纯数学函数，无 UObject 状态——整类即纯逻辑。
 * UObject 壳（UGwsGeoQueryService）只做 引擎侧接口实现与转发。
 * gwsgeotypes.h 仅作数据协议（纯数据值语义），核心不作反射/序列化。
 * 见 docs/architecture-pure-core.md。
 */
namespace GwsGeoQueryCore
{
	FGwsSunState GetSun(double JulianDay, double LatitudeDeg, double LongitudeDeg, double AltitudeM);
	FGwsMoonState GetMoon(double JulianDay, double LatitudeDeg, double LongitudeDeg);
	double GetSolarElevation(double JulianDay, double LatitudeDeg, double LongitudeDeg, double AltitudeM);
	double GetSolarAzimuth(double JulianDay, double LatitudeDeg, double LongitudeDeg, double AltitudeM);
	FGwsKoppenClass GetClimate(double LatitudeDeg, double LongitudeDeg);
	FGwsTemperatureState GetTemperature(double LatitudeDeg, double LongitudeDeg, double JulianDay);
	FGwsWindState GetWind(double LatitudeDeg, double LongitudeDeg, double JulianDay);
	FGwsOceanState GetOcean(double LatitudeDeg, double LongitudeDeg, double JulianDay);
	FGwsTideState GetTide(double LatitudeDeg, double LongitudeDeg, double JulianDay);
	FGwsLightProbeState GetTerrainShadow(const GwsStdVec3& LightDirection, const FGwsTerrainProbe& Probe);
}
