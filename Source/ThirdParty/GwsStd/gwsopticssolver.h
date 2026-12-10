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
 * PHY-OPTICS 几何/波动光学求解器（需求 7.A.3，验收：几何光学误差 <= 2%）。
 * 纯静态函数、SI 单位、double 精度、不依赖 Actor/World。
 * 覆盖：斯涅尔定律、全反射、薄透镜成像、棱镜色散(Cauchy)、双缝干涉、偏振(Malus)、光行时 1/c。
 */
namespace GwsOpticsSolver
{
	/** 真空光速 m/s（SI 定义值）。 */
	double VacuumLightSpeedMps();

	/** 光在介质中的速度：v = c / n。 */
	double SpeedInMediumMps(double RefractiveIndex);

	/**
	 * 斯涅尔定律折射角（度）。n1*sin(theta1) = n2*sin(theta2)。
	 * 若发生全反射（sin(theta2) > 1）返回 -1 表示无折射光线。
	 */
	double RefractionAngleDeg(double IncidentDeg, double N1, double N2);

	/** 全反射临界角（度）：theta_c = asin(n2/n1)，n1 > n2；否则返回 -1。 */
	double CriticalAngleDeg(double N1, double N2);

	/** 薄透镜成像：1/f = 1/u + 1/v。返回像距 v（米）；u==f 时返回 INFINITY。 */
	double ThinLensImageDistanceM(double FocalLengthM, double ObjectDistanceM);

	/** 薄透镜横向放大率 m = -v/u。 */
	double ThinLensMagnification(double FocalLengthM, double ObjectDistanceM);

	/** Cauchy 色散公式：n(lambda) = A + B/lambda^2，lambda 单位微米。 */
	double CauchyRefractiveIndex(double A, double B, double WavelengthMicron);

	/** 双缝干涉条纹间距：delta_y = lambda * L / d（三者同单位，输出同单位）。 */
	double DoubleSlitFringeSpacing(double WavelengthM, double ScreenDistanceM, double SlitSeparationM);

	/** 双缝第 m 级亮纹位置：y_m = m * lambda * L / d。 */
	double DoubleSlitBrightFringePosition(int32_t Order, double WavelengthM, double ScreenDistanceM, double SlitSeparationM);

	/** 马吕斯定律：I = I0 * cos^2(theta)，theta 为偏振片夹角（度）。 */
	double MalusIntensity(double IncidentIntensity, double AngleDeg);

	/** 光行时：t = n * d / c（秒），体现 1/c 有限传播速度。 */
	double LightTravelTimeSeconds(double DistanceM, double RefractiveIndex);

	std::string SolverVersion();
}
