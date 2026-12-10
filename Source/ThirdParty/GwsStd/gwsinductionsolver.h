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

/**
 * PHY-FIELD 进阶：法拉第电磁感应、霍尔效应、电磁波（需求 7.A.3，验收：感应电动势与 dPhi/dt 一致误差 <= 3%）。
 * 纯静态函数、SI 单位、double 精度、不依赖 Actor/World。
 */
namespace GwsInductionSolver
{
	/** 法拉第定律：单匝感应电动势幅值 |emf| = |dPhi/dt|；N 匝乘 N。Phi 单位 Wb。 */
	double FaradayEmfVolt(double FluxWeberStart, double FluxWeberEnd, double DeltaSeconds, int32_t Turns);

	/** 磁通量 Phi = B*A*cos(theta)，B 特斯拉、A 平方米、theta 为法线与场夹角（度）。 */
	double MagneticFluxWeber(double FieldTesla, double AreaM2, double AngleDeg);

	/** 运动电动势：emf = B*L*v（导体棒长 L 米、速度 v m/s、B 特斯拉、互相垂直）。 */
	double MotionalEmfVolt(double FieldTesla, double LengthM, double SpeedMps);

	/**
	 * 霍尔电压：V_H = I*B/(n*q*t)。
	 * I 安培、B 特斯拉、n 载流子密度 m^-3、q 电荷 C、t 厚度 m。
	 */
	double HallVoltageVolt(double CurrentAmp, double FieldTesla, double CarrierDensityPerM3,
		double ChargeCoulomb, double ThicknessM);

	/** 电磁波在真空中的波长 lambda = c / f（米）。 */
	double WaveLengthM(double FrequencyHz);

	/** 位移电流密度对应的电场变化率：dE/dt = J_d / epsilon0。 */
	double ElectricFieldRateFromDisplacementCurrent(double DisplacementCurrentDensityApm2);

	std::string SolverVersion();
}
