// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include "CoreMinimal.h"
#include "gwsgeotypes.h"

/** J2000 orbital elements. Angles in degrees, distances in AU, period in days. */
struct FGwsKeplerElements
{
	double SemiMajorAxisAu = 1.0;
	double Eccentricity = 0.0;
	double InclinationDeg = 0.0;
	double RaanDeg = 0.0;
	double ArgumentOfPeriapsisDeg = 0.0;
	double MeanAnomalyAtEpochDeg = 0.0;
	double EpochJulianDay = 2451545.0;
	double PeriodDays = 365.256363;
};

namespace GwsAstronomy
{
	GEWUSHANHE_API double JulianDateFromUtc(const FDateTime& Utc);
	GEWUSHANHE_API FDateTime UtcFromJulianDate(double JulianDay);

	GEWUSHANHE_API double ComputeSolarDeclinationDeg(double JulianDay);
	GEWUSHANHE_API double ComputeEquationOfTimeMinutes(double JulianDay);
	GEWUSHANHE_API double ComputeEarthSunDistanceAu(double JulianDay);
	GEWUSHANHE_API double ComputeSolarElevationDeg(double JulianDay, double LatitudeDeg, double LongitudeDeg);
	GEWUSHANHE_API double ComputeSolarAzimuthDeg(double JulianDay, double LatitudeDeg, double LongitudeDeg);
	GEWUSHANHE_API FGwsSunState ComputeSun(double JulianDay, double LatitudeDeg, double LongitudeDeg, double AltitudeM);
	GEWUSHANHE_API FGwsMoonState ComputeMoon(double JulianDay, double LatitudeDeg, double LongitudeDeg);

	/** Solves M = E - e sin(E) with Newton iteration. Returns false if it does not converge. */
	GEWUSHANHE_API bool SolveKeplerEquation(double MeanAnomalyRad, double Eccentricity, double& OutEccentricAnomalyRad, int32 MaxIterations = 32);

	/** Heliocentric ecliptic position in AU from Kepler elements. */
	GEWUSHANHE_API FVector ComputeOrbitalPositionAu(const FGwsKeplerElements& Elements, double JulianDay);

	/** Sidereal time in degrees, GMST when LongitudeDeg = 0. */
	GEWUSHANHE_API double ComputeSiderealTimeDeg(double JulianDay, double LongitudeDeg);
}

/**
 * 全项目通用的"极坐标 <-> UE 左手系"转换入口：地理、天文、数学、物理实验共用。
 * 任何模块只需按下面的约定写角度，轴映射与手性只允许发生在这里。
 *
 * 【约定（调用方唯一需要记住的）】
 *   AzimuthDeg   : 从参考北（+Y）起顺时针的极角，北=0 东=+X=90 南=180 西=270。
 *                  数学/物理里的平面极角同理，只是把 +Y 当作 theta=0。
 *   ElevationDeg : 相对水平面的仰角，向上为正，天顶=+90，天底=-90。
 *   SpinDeg      : 绕本地 +Z 的旋转，从上往下看逆时针为正。
 *
 * 【UE 左手系（内部处理，外部不要碰）】
 *   +X = 东, +Y = 北, +Z = 上；actor yaw=0 朝 +X（东）。
 *   因此 Direction(90, 0) = (1,0,0)，Direction(0, 0) = (0,1,0)。
 *
 * 【为什么必须有这一层】
 *   地轴倾角符号、经纬网贴图手性、AddActorLocalRotation 每帧分解回欧拉角
 *   都曾导致"地球躺倒/贴图镜像"。这些约定写死在一个地方，维护者写物理实验、
 *   力学方向、轨道计算时直接调用，不必各自重写 sin/cos 或手动 +90。
 */
namespace GwsFrame
{
	/** 命名规则：LeftHanded = 输出 UE 左手系量；RightHanded = 输出地理/数学（右手）量。 */

	/** 右手极角(方位角+仰角) -> UE 左手方向（单位向量）。太阳、日出日落、风、洋流、力方向都用它。 */
	GEWUSHANHE_API FVector LeftHandedDirection(double AzimuthDeg, double ElevationDeg);

	/** 右手方位角 -> UE 左手水平方向（Z=0，单位向量）。地平线射线、平面内矢量用它。 */
	GEWUSHANHE_API FVector LeftHandedHorizontal(double AzimuthDeg);

	/** UE 左手向量 -> 右手方位角/仰角（LeftHandedDirection 的逆，物理实验反解测量结果时用）。 */
	GEWUSHANHE_API void RightHandedPolar(const FVector& UEDirection, double& OutAzimuthDeg, double& OutElevationDeg);

	/**
	 * 通用右手笛卡尔**位置** -> UE 左手位置（保留长度，不是只转方向）。
	 * 约定：右手系 +Z=上、+X/+Y=水平面；方位角从 +Y(北) 顺时针量、仰角自水平面起。
	 * 内部先解出 (方位角, 仰角, 长度)，再经 LeftHandedDirection 转换，
	 * 因此手性逻辑仍只有一处。动态几何/几何对象的点位置转换用它，不自行写 sin/cos。
	 */
	GEWUSHANHE_API FVector LeftHandedPosition(const FVector& RightHandedPosition);

	/** 右手方位角 -> UE actor yaw（左手）。yaw=0 朝东，故 yaw = 90 - azimuth。 */
	GEWUSHANHE_API double LeftHandedYaw(double AzimuthDeg);

	/** UE actor yaw（左手） -> 右手方位角（罗盘的 view azimuth）。azimuth = yaw + 90。 */
	GEWUSHANHE_API double RightHandedAzimuth(double UeYawDeg);

	/** 绕本地 +Z 的自转四元数（UE 左手）。绝不要用 AddActorLocalRotation(FRotator) 逐帧累加。 */
	GEWUSHANHE_API FQuat LeftHandedSpin(double SpinDeg);

	/** 固定倾斜基座 * 本地自转（均为 UE 左手四元数）。顺序不可交换，交换即"地球躺倒"。 */
	GEWUSHANHE_API FQuat LeftHandedTiltedSpin(const FQuat& BaseTiltQuat, double SpinDeg);
}
