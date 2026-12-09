// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include "CoreMinimal.h"

/**
 * PHY-MECH 进阶：斜面、滑轮、碰撞、摩擦、流体压强、阿基米德浮力、伯努利（需求 7.A.3，
 * 验收：低摩擦场景能量误差 <= 2%）。纯静态函数、SI 单位、double 精度、不依赖 Actor/World。
 */
namespace GwsMechanicsAdvanced
{
	/** 无摩擦斜面加速度：a = g*sin(theta)，theta 度。 */
	GEWUSHANHE_API double InclineAccelerationMps2(double GravityMps2, double AngleDeg);

	/** 含摩擦斜面加速度：a = g*(sin - mu*cos)，为负表示不滑动。 */
	GEWUSHANHE_API double InclineWithFrictionMps2(double GravityMps2, double AngleDeg, double FrictionCoefficient);

	/** 滑动摩擦力：F = mu*N。 */
	GEWUSHANHE_API double FrictionForceNewton(double Coefficient, double NormalForceNewton);

	/** 阿特伍德机（两质量 m1>m2 经理想滑轮）加速度：a = g*(m1-m2)/(m1+m2)。 */
	GEWUSHANHE_API double AtwoodAccelerationMps2(double Mass1Kg, double Mass2Kg, double GravityMps2);

	/** 一维完全弹性碰撞后速度 v1' = ((m1-m2)v1 + 2*m2*v2)/(m1+m2)。 */
	GEWUSHANHE_API double ElasticCollisionVelocity1(double Mass1Kg, double Mass2Kg, double V1Mps, double V2Mps);

	/** 一维完全非弹性碰撞（粘在一起）共同速度 v' = (m1*v1+m2*v2)/(m1+m2)。 */
	GEWUSHANHE_API double InelasticCollisionVelocity(double Mass1Kg, double Mass2Kg, double V1Mps, double V2Mps);

	/** 弹簧势能：E = 0.5*k*x^2（焦耳）。 */
	GEWUSHANHE_API double SpringPotentialJoule(double SpringConstantNm, double DisplacementM);

	/** 流体静压强：P = rho*g*h（帕）。 */
	GEWUSHANHE_API double HydrostaticPressurePascal(double DensityKgm3, double GravityMps2, double DepthM);

	/** 阿基米德浮力：F = rho*g*V（牛顿）。 */
	GEWUSHANHE_API double BuoyantForceNewton(double FluidDensityKgm3, double GravityMps2, double DisplacedVolumeM3);

	/** 伯努利方程求末压强：P2 = P1 + 0.5*rho*(v1^2 - v2^2) + rho*g*(h1 - h2)。 */
	GEWUSHANHE_API double BernoulliPressurePascal(double P1Pascal, double DensityKgm3, double V1Mps, double V2Mps,
		double H1M, double H2M, double GravityMps2);

	GEWUSHANHE_API FString SolverVersion();
}
