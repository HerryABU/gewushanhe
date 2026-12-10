// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include "CoreMinimal.h"
#include "environment/gwsgeotypes.h"   // data protocol structs (value semantics only)

/**
 * 地理查询纯核心（零 UE 逻辑依赖）：从 UGwsGeoQueryService 抽出全部 10 个查询函数。
 * 原实现本就只调 GwsAstronomy/FMath 纯函数，无 UObject 状态——整类即纯逻辑。
 * UObject 壳（UGwsGeoQueryService）只做 UINTERFACE 实现与蓝图转发。
 * gwsgeotypes.h 仅作数据协议（USTRUCT 值语义），核心不作反射/序列化。
 * 见 docs/architecture-pure-core.md。
 */
namespace GwsGeoQueryCore
{
	GEWUSHANHE_API FGwsSunState GetSun(double JulianDay, double LatitudeDeg, double LongitudeDeg, double AltitudeM);
	GEWUSHANHE_API FGwsMoonState GetMoon(double JulianDay, double LatitudeDeg, double LongitudeDeg);
	GEWUSHANHE_API double GetSolarElevation(double JulianDay, double LatitudeDeg, double LongitudeDeg, double AltitudeM);
	GEWUSHANHE_API double GetSolarAzimuth(double JulianDay, double LatitudeDeg, double LongitudeDeg, double AltitudeM);
	GEWUSHANHE_API FGwsKoppenClass GetClimate(double LatitudeDeg, double LongitudeDeg);
	GEWUSHANHE_API FGwsTemperatureState GetTemperature(double LatitudeDeg, double LongitudeDeg, double JulianDay);
	GEWUSHANHE_API FGwsWindState GetWind(double LatitudeDeg, double LongitudeDeg, double JulianDay);
	GEWUSHANHE_API FGwsOceanState GetOcean(double LatitudeDeg, double LongitudeDeg, double JulianDay);
	GEWUSHANHE_API FGwsTideState GetTide(double LatitudeDeg, double LongitudeDeg, double JulianDay);
	GEWUSHANHE_API FGwsLightProbeState GetTerrainShadow(const FVector& LightDirection, const FGwsTerrainProbe& Probe);
}
