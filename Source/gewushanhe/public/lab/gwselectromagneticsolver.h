// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include "CoreMinimal.h"
#include "lab/gwslabtypes.h"

/**
 * 电磁学求解器：电场力、洛伦兹力、库仑力。
 *
 * 方向约定统一走 GwsFrame：调用方用地理/数学右手量（方位角、仰角）表达方向，
 * 函数内部转成 UE 左手向量。本文件只暴露力的大小与右手约定下的方向参数。
 *
 * 所有输入用 SI 单位：库仑 C、伏特 V、特斯拉 T、米 m、安培 A。
 */
namespace GwsElectromagneticsSolver
{
	/** F = qE，电场力的大小（牛顿）。E 单位 V/m。 */
	GEWUSHANHE_API double ElectricForceNewton(double ChargeCoulomb, double FieldVm);

	/** F = |q| v B sin(theta)，洛伦兹力（磁场部分）大小。v 单位 m/s，B 单位 T。 */
	GEWUSHANHE_API double MagneticForceNewton(double ChargeCoulomb, double SpeedMps, double FieldTesla, double AngleDeg);

	/** F = k q1 q2 / r^2，点电荷之间的库仑力（牛顿，带符号：正为斥力）。 */
	GEWUSHANHE_API double CoulombForceNewton(double Charge1Coulomb, double Charge2Coulomb, double DistanceMeters);

	/**
	 * 电场力矢量（UE 左手系）。场方向用右手方位角+仰角表达，
	 * 内部经 GwsFrame::LeftHandedDirection 转换，调用处零转码。
	 */
	GEWUSHANHE_API FVector ElectricForceVector(double ChargeCoulomb, double FieldVm, double FieldAzimuthDeg, double FieldElevationDeg);

	/** 电场强度 E = F / q，从测得的力反解场强大小与方向（实验测量用）。 */
	GEWUSHANHE_API void FieldFromForce(const FVector& ForceNewton, double ChargeCoulomb, double& OutFieldVm, double& OutAzimuthDeg, double& OutElevationDeg);

	/** 均匀电场中的电势差 U = E d cos(theta)。 */
	GEWUSHANHE_API double PotentialDifferenceVolt(double FieldVm, double DistanceMeters, double AngleDeg);

	/** 带电粒子在电场中的加速度 a = qE/m。 */
	GEWUSHANHE_API double AccelerationMps2(double ChargeCoulomb, double FieldVm, double MassKg);

	GEWUSHANHE_API FString SolverVersion();
}
