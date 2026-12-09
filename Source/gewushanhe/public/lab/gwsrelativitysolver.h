// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include "CoreMinimal.h"

/**
 * PHY-REL 相对论求解器（需求 7.A.3，验收：gamma 与公式误差 <= 1%，v <= 0.9c）。
 * 纯静态函数、SI 单位、double 精度、不依赖 Actor/World。
 * 覆盖：时间膨胀、长度收缩、同时的相对性(洛伦兹变换)、质能、光子红移/蓝移、弱场引力透镜。
 */
namespace GwsRelativitySolver
{
	/** 真空光速 m/s（SI 定义值）。 */
	GEWUSHANHE_API double LightSpeedMps();

	/** 无量纲速度 beta = v / c；v >= c 时钳制到 1。 */
	GEWUSHANHE_API double Beta(double SpeedMps);

	/** 洛伦兹因子 gamma = 1 / sqrt(1 - beta^2)；beta >= 1 返回 INFINITY。 */
	GEWUSHANHE_API double LorentzFactor(double SpeedMps);

	/** 时间膨胀：运动时钟观测到的时间 dt = gamma * dt0（固有时 dt0）。 */
	GEWUSHANHE_API double DilatedTimeSeconds(double ProperSeconds, double SpeedMps);

	/** 长度收缩：运动方向长度 L = L0 / gamma（固有长度 L0）。 */
	GEWUSHANHE_API double ContractedLengthM(double ProperLengthM, double SpeedMps);

	/**
	 * 洛伦兹时间变换（同时的相对性）：t' = gamma*(t - v*x/c^2)。
	 * x 为沿运动方向坐标（米），t 为实验室系时间（秒）。
	 */
	GEWUSHANHE_API double LorentzTransformTimeSeconds(double LabTimeSeconds, double PositionM, double SpeedMps);

	/** 质能关系：E = m*c^2（焦耳）。 */
	GEWUSHANHE_API double MassEnergyJoule(double MassKg);

	/** 相对论多普勒红移因子 sqrt((1+beta)/(1-beta))；退行 beta>0 为红移。 */
	GEWUSHANHE_API double RelativisticDopplerFactor(double RecessionSpeedMps);

	/** 弱场引力红移 z ≈ GM/(r*c^2)。 */
	GEWUSHANHE_API double GravitationalRedshift(double MassKg, double RadiusM);

	/** 弱场引力透镜偏折角（弧度）：alpha = 4*G*M / (r*c^2)。 */
	GEWUSHANHE_API double GravitationalLensingAngleRad(double MassKg, double ImpactParameterM);

	GEWUSHANHE_API FString SolverVersion();
}
