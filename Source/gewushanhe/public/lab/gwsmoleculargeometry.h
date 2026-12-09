// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include "CoreMinimal.h"

/**
 * VSEPR 分子几何求解器（价层电子对互斥理论）。
 * 按中心原子的成键电子对 + 孤电子对数量，给出理想构型与原子坐标。
 *
 * 输出坐标在 UE 左手系（用 GwsFrame 约定），可直接驱动棍棒模型/空间填充模型。
 */
namespace GwsMolecularGeometry
{
	enum class EGwsGeometry : uint8
	{
		Linear,          // AX2        180°
		TrigonalPlanar,  // AX3        120°
		Bent,            // AX2E       104.5°
		Tetrahedral,     // AX4        109.47°
		TrigonalPyramidal, // AX3E     107°
		AngularBent2E,   // AX2E2      104.5°
		TrigonalBipyramidal, // AX5
		Octahedral       // AX6
	};

	struct FGwsGeometryResult
	{
		EGwsGeometry Geometry = EGwsGeometry::Tetrahedral;
		FString Label;                 // e.g. "AX4"
		int32 BondPairs = 0;
		int32 LonePairs = 0;
		double IdealBondAngleDeg = 109.47;
		TArray<FVector> BondDirections; // unit vectors for bonded atoms
		TArray<FVector> LonePairDirections;
	};

	/** 由成键对 + 孤对数量求 VSEPR 构型与方向向量。 */
	GEWUSHANHE_API FGwsGeometryResult Predict(int32 BondPairs, int32 LonePairs);

	/**
	 * 由中心原子的价电子数、配位原子数、电荷推算孤对数。
	 * lone = (valence - bonds - charge) / 2，向下取整且不小于 0。
	 */
	GEWUSHANHE_API int32 LonePairCount(int32 CenterValenceElectrons, int32 BondCount, int32 FormalCharge);

	/** 棍棒模型：返回球体位置与连接关系（球半径按共价半径缩放）。 */
	GEWUSHANHE_API void StickModel(const FGwsGeometryResult& Geometry, float BondLength,
		TArray<FVector>& OutAtomPositions, TArray<FVector2D>& OutBonds);

	/** 空间填充模型：返回各原子的球半径（范德华半径比例）。 */
	GEWUSHANHE_API TArray<float> SpaceFillingRadii(const FGwsGeometryResult& Geometry, float BaseRadius);

	GEWUSHANHE_API FString SolverVersion();
}
