// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "lab/gwsfit.h"

namespace
{
	/** 变换后的点：只保留有限值。 */
	bool GwsFitValidPoint(double U, double V)
	{
		return FMath::IsFinite(U) && FMath::IsFinite(V);
	}
}

EGwsFitType GwsFit::ParseFitType(const FString& Name)
{
	const FString L = Name.ToLower();
	if (L == TEXT("inverse")) return EGwsFitType::Inverse;
	if (L == TEXT("exponential") || L == TEXT("exp")) return EGwsFitType::Exponential;
	if (L == TEXT("power")) return EGwsFitType::Power;
	return EGwsFitType::Linear;
}

FGwsFitResult GwsFit::FitLinearTransformed(const TArray<double>& U, const TArray<double>& V)
{
	FGwsFitResult R;
	R.Type = EGwsFitType::Linear;
	const int32 N = FMath::Min(U.Num(), V.Num());
	if (N < 2)
	{
		return R;
	}

	double Su = 0.0, Sv = 0.0, Suu = 0.0, Suv = 0.0;
	int32 Count = 0;
	for (int32 i = 0; i < N; ++i)
	{
		if (!GwsFitValidPoint(U[i], V[i]))
		{
			++R.SkippedPoints;
			continue;
		}
		Su += U[i];
		Sv += V[i];
		Suu += U[i] * U[i];
		Suv += U[i] * V[i];
		++Count;
	}
	R.ValidPoints = Count;
	if (Count < 2)
	{
		return R;
	}

	const double Denom = Count * Suu - Su * Su;
	if (FMath::IsNearlyZero(Denom))
	{
		return R;   // u 全相同，无法定斜率
	}
	R.A = (Count * Suv - Su * Sv) / Denom;
	R.B = (Sv - R.A * Su) / Count;

	// R² 与残差（在变换后的空间计算，指数/幂律即对线性化数据）。
	const double MeanV = Sv / Count;
	double SsRes = 0.0, SsTot = 0.0;
	R.Residuals.Reserve(Count);
	for (int32 i = 0; i < N; ++i)
	{
		if (!GwsFitValidPoint(U[i], V[i])) continue;
		const double FitV = R.A * U[i] + R.B;
		const double Residual = V[i] - FitV;
		R.Residuals.Add(Residual);
		SsRes += Residual * Residual;
		SsTot += (V[i] - MeanV) * (V[i] - MeanV);
	}
	R.RSquared = SsTot > 0.0 ? 1.0 - SsRes / SsTot : 1.0;
	R.bValid = true;
	return R;
}

FGwsFitResult GwsFit::Fit(const TArray<double>& X, const TArray<double>& Y, EGwsFitType Type)
{
	const int32 N = FMath::Min(X.Num(), Y.Num());
	TArray<double> U, V;
	U.Reserve(N);
	V.Reserve(N);

	for (int32 i = 0; i < N; ++i)
	{
		const double XValue = X[i];
		const double YValue = Y[i];
		switch (Type)
		{
		case EGwsFitType::Linear:
			U.Add(XValue); V.Add(YValue); break;
		case EGwsFitType::Inverse:
			if (FMath::IsNearlyZero(XValue)) continue;   // x=0 不可取倒数
			U.Add(1.0 / XValue); V.Add(YValue); break;
		case EGwsFitType::Exponential:
			if (YValue <= 0.0) continue;                 // ln y 需 y>0
			U.Add(XValue); V.Add(FMath::LogX(FMath::e, YValue)); break;
		case EGwsFitType::Power:
			if (XValue <= 0.0 || YValue <= 0.0) continue; // ln 需正
			U.Add(FMath::LogX(FMath::e, XValue)); V.Add(FMath::LogX(FMath::e, YValue)); break;
		}
	}

	FGwsFitResult R = FitLinearTransformed(U, V);
	R.Type = Type;
	if (!R.bValid)
	{
		return R;
	}

	/*
	 * 变换空间拟合结果： v = slope*u + intercept，其中 slope 暂存在 R.A、intercept 在 R.B。
	 * 统一对外语义：A = 前系数 a，B = 幂/斜率 b：
	 *   linear      y = a*x + b            -> a=slope,  b=intercept
	 *   inverse     y = a/x + b            -> a=slope,  b=intercept
	 *   exponential y = a*e^(b*x)          -> b=slope,  a=exp(intercept)
	 *   power       y = a*x^b              -> b=slope,  a=exp(intercept)
	 */
	const double Slope = R.A;
	const double Intercept = R.B;
	if (Type == EGwsFitType::Exponential || Type == EGwsFitType::Power)
	{
		R.A = FMath::Exp(Intercept);   // 前系数 a
		R.B = Slope;                   // 指数/幂 b
	}
	else
	{
		R.A = Slope;
		R.B = Intercept;
	}

	// 原始空间残差（用于图表显示）。R² 仍在变换空间（线性化后的决定系数，标准做法）。
	R.Residuals.Reset();
	for (int32 i = 0; i < N; ++i)
	{
		const double XValue = X[i], YValue = Y[i];
		bool bOk = true;
		if (Type == EGwsFitType::Inverse && FMath::IsNearlyZero(XValue)) bOk = false;
		if (Type == EGwsFitType::Exponential && YValue <= 0.0) bOk = false;
		if (Type == EGwsFitType::Power && (XValue <= 0.0 || YValue <= 0.0)) bOk = false;
		if (!bOk) { continue; }   // SkippedPoints 已在 FitLinearTransformed 计入
		R.Residuals.Add(YValue - Evaluate(R, XValue));
	}
	return R;
}

double GwsFit::Evaluate(const FGwsFitResult& Fit, double X)
{
	if (!Fit.bValid)
	{
		return 0.0;
	}
	switch (Fit.Type)
	{
	case EGwsFitType::Linear:      return Fit.A * X + Fit.B;
	case EGwsFitType::Inverse:     return FMath::IsNearlyZero(X) ? 0.0 : Fit.A / X + Fit.B;
	case EGwsFitType::Exponential: return Fit.A * FMath::Exp(Fit.B * X);
	case EGwsFitType::Power:       return X > 0.0 ? Fit.A * FMath::Pow(X, Fit.B) : 0.0;
	default: return 0.0;
	}
}

FString GwsFit::SolverVersion()
{
	return TEXT("GwsFit 1.0 (linear/inverse/exponential/power least-squares + R^2 + residuals)");
}
