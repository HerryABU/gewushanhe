// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include "CoreMinimal.h"
#include "gwscelestialtypes.h"

/** 日地月 / 太阳系的统一计算层。 */
namespace GwsCelestialMechanics
{
	/** 右手黄道坐标：+X 春分点，+Y 沿黄经增加方向，+Z 黄道北极。返回单位矢量。 */
	GEWUSHANHE_API FVector RightHandedFromEcliptic(double LongitudeDeg, double LatitudeDeg);

	/** 右手黄道矢量 -> UE 左手世界矢量。唯一的手性转换出口（内部走 GwsFrame）。 */
	GEWUSHANHE_API FVector UeFromRightHandedEcliptic(const FVector& Ecliptic);

	/** 太阳视黄经（度）。 */
	GEWUSHANHE_API double ComputeSolarEclipticLongitudeDeg(double JulianDay);

	/** 月球轨道（白道）状态：黄经/黄纬、升交点、倾角、极矢量与地月距离。 */
	GEWUSHANHE_API FGwsLunarOrbitState ComputeLunarOrbit(double JulianDay);

	/** 日月食判定（基于地心黄道坐标与影锥几何）。 */
	GEWUSHANHE_API FGwsEclipseState ComputeEclipse(double JulianDay);

	/** 圆型限制性三体问题的 L1..L5。PositionsKm 顺序即 L1,L2,L3,L4,L5。 */
	GEWUSHANHE_API FGwsLagrangeState ComputeLagrangePoints(double MassRatio, double SeparationKm);

	/** J2000 近似行星位置（日心黄道，AU）。 */
	GEWUSHANHE_API TArray<FGwsPlanetPosition> ComputeSolarSystem(double JulianDay);
}
