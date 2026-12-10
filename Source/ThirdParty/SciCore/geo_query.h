// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include "core_types.h"

#include <string>
#include <vector>
#include <map>
#include <cmath>
#include <cstdint>
#include <algorithm>
#include "geo_types.h"   // data protocol structs (value semantics only)

/**
 * 地理查询纯核心（零 UE 逻辑依赖）：从 UE shell 抽出全部 10 个查询函数。
 * 原实现本就只调 纯数学函数，无 UObject 状态——整类即纯逻辑。
 * UObject 壳（UE shell）只做 引擎侧接口实现与转发。
 * geo_types.h 仅作数据协议（纯数据值语义），核心不作反射/序列化。
 * 见 docs/architecture-pure-core.md。
 */
namespace GeoQuery
{
	FSunState GetSun(double JulianDay, double LatitudeDeg, double LongitudeDeg, double AltitudeM);
	FMoonState GetMoon(double JulianDay, double LatitudeDeg, double LongitudeDeg);
	double GetSolarElevation(double JulianDay, double LatitudeDeg, double LongitudeDeg, double AltitudeM);
	double GetSolarAzimuth(double JulianDay, double LatitudeDeg, double LongitudeDeg, double AltitudeM);
	FKoppenClass GetClimate(double LatitudeDeg, double LongitudeDeg);
	FTemperatureState GetTemperature(double LatitudeDeg, double LongitudeDeg, double JulianDay);
	FWindState GetWind(double LatitudeDeg, double LongitudeDeg, double JulianDay);
	FOceanState GetOcean(double LatitudeDeg, double LongitudeDeg, double JulianDay);
	FTideState GetTide(double LatitudeDeg, double LongitudeDeg, double JulianDay);
	FLightProbeState GetTerrainShadow(const Vec3& LightDirection, const FTerrainProbe& Probe);
}
