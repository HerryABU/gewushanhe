// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include "CoreMinimal.h"

/**
 * CHEM-ORBITAL 电子云与轨道求解器（需求 7.A.4.1(4)，验收：径向/角度节点数符合量子数）。
 * 纯静态函数、double 精度、不依赖 Actor/World。
 * 覆盖：径向节点 n-l-1、角度节点 l、Y_lm 离散采样表（实球谐）、sp/sp2/sp3 杂化几何角。
 * 延伸方向严格按 m 量子数对齐坐标轴，p_x/p_y/p_z 不任意旋转。
 */
namespace GwsOrbitalSolver
{
	/** 径向节点数 = n - l - 1；非法量子数返回 0。 */
	GEWUSHANHE_API int32 RadialNodes(int32 N, int32 L);

	/** 角度节点数 = l。 */
	GEWUSHANHE_API int32 AngularNodes(int32 L);

	/** 总节点数 = n - 1。 */
	GEWUSHANHE_API int32 TotalNodes(int32 N);

	/** 轨道形状 ID："s-spherical"/"p-dumbbell"/"d-clover"/"f-8lobe"。 */
	GEWUSHANHE_API FString ShapeId(int32 L);

	/**
	 * 实球谐函数 Y_lm(theta, phi) 采样（theta 极角弧度、phi 方位角弧度）。
	 * 使用实形式：m=0 为 z 轴；m>0 取 cos(m*phi)，m<0 取 sin(|m|*phi)。
	 * 只实现 l<=2（s/p/d），更高 l 返回 0；返回值未归一化（形状正确即可）。
	 */
	GEWUSHANHE_API double RealSphericalHarmonic(int32 L, int32 M, double ThetaRad, double PhiRad);

	/** 氢原子径向波函数 R_nl(r)（玻尔半径 a0=1 单位），未归一化，r 为 a0 倍数。 */
	GEWUSHANHE_API double HydrogenRadialWavefunction(int32 N, int32 L, double ROverA0);

	/** 杂化几何角（度）：sp=180、sp2=120、sp3=109.47；非法返回 0。 */
	GEWUSHANHE_API double HybridAngleDeg(const FString& HybridName);

	/** 电子云密度 |psi|^2 = |R|^2 * |Y|^2（未归一化，供等值面采样）。 */
	GEWUSHANHE_API double ElectronDensity(int32 N, int32 L, int32 M, double ROverA0, double ThetaRad, double PhiRad);

	GEWUSHANHE_API FString SolverVersion();
}
