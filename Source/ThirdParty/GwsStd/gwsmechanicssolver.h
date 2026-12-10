// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include "gwsstdtypes.h"

#include <cmath>

/**
 * 物理力学计算核心（纯标准 C++，零 UE 头、零 UE 库）。
 * UE 侧的 GwsMechanicsSolver（public/lab/gwsmechanicssolver.h）只做数据协议适配与转发。
 * 全部 double；确定性；可独立编译、独立单测（不依赖 UE6）。
 */
namespace GwsMechanicsStd
{
	/** 单摆小角度周期 T = 2π√(L/g)（秒）。 */
	inline double PendulumPeriodSeconds(double LengthM, double GravityMps2)
	{
		if (LengthM <= 0.0 || GravityMps2 <= 0.0) return 0.0;
		constexpr double Pi = 3.14159265358979323846;
		return 2.0 * Pi * std::sqrt(LengthM / GravityMps2);
	}

	/** 自由落体距离 s = ½gt²（米）。 */
	inline double FreeFallDistanceM(double TimeSeconds, double GravityMps2)
	{
		if (TimeSeconds <= 0.0) return 0.0;
		return 0.5 * GravityMps2 * TimeSeconds * TimeSeconds;
	}

	/** 匀加速末速度 v = v0 + at（米/秒）。 */
	inline double FinalVelocity(double V0Mps, double AccelerationMps2, double TimeSeconds)
	{
		return V0Mps + AccelerationMps2 * TimeSeconds;
	}

	/** 动能 E = ½mv²（焦耳）。 */
	inline double KineticEnergyJ(double MassKg, double VelocityMps)
	{
		return 0.5 * MassKg * VelocityMps * VelocityMps;
	}
}
