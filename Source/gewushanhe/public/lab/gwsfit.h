// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include "CoreMinimal.h"

/**
 * 实验数据拟合求解器（需求 7.A.8：线性/反比/指数/幂律 + R² + 残差）。
 * 纯静态函数、double、不依赖 Actor/World（UE6 可迁移薄壳架构）。
 * 四种模型都化为「线性最小二乘」闭式解，避免迭代与随机：
 *   linear      y = a*x + b
 *   inverse     y = a/x + b        （u = 1/x）
 *   exponential y = a*e^(b*x)      （v = ln y）
 *   power       y = a*x^b          （u = ln x, v = ln y）
 * 变换前先检查定义域（x≠0、y>0），非法点跳过并计数。
 */
namespace GwsFit
{
	enum class EGwsFitType : uint8
	{
		Linear,
		Inverse,
		Exponential,
		Power
	};

	/** 拟合结果：系数（依模型解释）、R²、残差数组、有效点数、跳过点数。 */
	struct FGwsFitResult
	{
		EGwsFitType Type = EGwsFitType::Linear;
		double A = 0.0;                    // 斜率/系数
		double B = 0.0;                    // 截距/指数
		double RSquared = 0.0;             // 决定系数 0..1
		TArray<double> Residuals;          // 每个有效点 y_i - y_fit(x_i)
		int32 ValidPoints = 0;
		int32 SkippedPoints = 0;
		bool bValid = false;
	};

	/** 由脚本/数据表字符串取拟合类型（"linear"/"inverse"/"exponential"/"power"）。 */
	GEWUSHANHE_API EGwsFitType ParseFitType(const FString& Name);

	/** 一般线性最小二乘：对已变换的 (u,v) 求 v = A*u + B。 */
	GEWUSHANHE_API FGwsFitResult FitLinearTransformed(const TArray<double>& U, const TArray<double>& V);

	/** 按指定模型拟合原始数据 (X,Y)。 */
	GEWUSHANHE_API FGwsFitResult Fit(const TArray<double>& X, const TArray<double>& Y, EGwsFitType Type);

	/** 用拟合结果预测 y(x)。 */
	GEWUSHANHE_API double Evaluate(const FGwsFitResult& Fit, double X);

	GEWUSHANHE_API FString SolverVersion();
}
