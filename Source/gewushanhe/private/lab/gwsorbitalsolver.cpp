// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "lab/gwsorbitalsolver.h"

namespace
{
	/** 广义拉盖尔多项式 L_k^alpha(x)，小阶数迭代实现，a0 单位。 */
	double AssocLaguerre(int32 K, int32 Alpha, double X)
	{
		if (K <= 0)
		{
			return 1.0;
		}
		double L0 = 1.0;
		double L1 = 1.0 + Alpha - X;
		if (K == 1)
		{
			return L1;
		}
		double Lk = L1;
		for (int32 i = 2; i <= K; ++i)
		{
			Lk = ((2.0 * i - 1 + Alpha - X) * L1 - (i - 1 + Alpha) * L0) / i;
			L0 = L1;
			L1 = Lk;
		}
		return Lk;
	}
}

int32 GwsOrbitalSolver::RadialNodes(int32 N, int32 L)
{
	if (N < 1 || L < 0 || L >= N)
	{
		return 0;
	}
	return N - L - 1;
}

int32 GwsOrbitalSolver::AngularNodes(int32 L)
{
	return FMath::Max(0, L);
}

int32 GwsOrbitalSolver::TotalNodes(int32 N)
{
	return FMath::Max(0, N - 1);
}

FString GwsOrbitalSolver::ShapeId(int32 L)
{
	switch (L)
	{
	case 0: return TEXT("s-spherical");
	case 1: return TEXT("p-dumbbell");
	case 2: return TEXT("d-clover");
	case 3: return TEXT("f-8lobe");
	default: return TEXT("unknown");
	}
}

double GwsOrbitalSolver::RealSphericalHarmonic(int32 L, int32 M, double ThetaRad, double PhiRad)
{
	const int32 AbsM = FMath::Abs(M);
	if (L < 0 || L > 2 || AbsM > L)
	{
		return 0.0;
	}
	const double CosTheta = FMath::Cos(ThetaRad);
	const double SinTheta = FMath::Sin(ThetaRad);

	// 实形式角向部分；归一化常数省略（形状/节点/朝向正确即可）。
	switch (L)
	{
	case 0:
		return 1.0;
	case 1:
		if (AbsM == 0) return CosTheta;					// p_z
		if (M > 0) return SinTheta * FMath::Cos(PhiRad);	// p_x
		return SinTheta * FMath::Sin(PhiRad);				// p_y
	case 2:
		if (AbsM == 0) return 3.0 * CosTheta * CosTheta - 1.0;				// dz2
		if (AbsM == 1)
		{
			const double Base = SinTheta * CosTheta;
			return M > 0 ? Base * FMath::Cos(PhiRad) : Base * FMath::Sin(PhiRad);	// dxz / dyz
		}
		// m=2: dxy / dx2-y2
		return M > 0 ? SinTheta * SinTheta * FMath::Sin(2.0 * PhiRad)
			         : SinTheta * SinTheta * FMath::Cos(2.0 * PhiRad);
	default:
		return 0.0;
	}
}

double GwsOrbitalSolver::HydrogenRadialWavefunction(int32 N, int32 L, double ROverA0)
{
	if (N < 1 || L < 0 || L >= N)
	{
		return 0.0;
	}
	const double Rho = 2.0 * ROverA0 / N;
	const int32 LaguerreK = N - L - 1;
	const int32 LaguerreAlpha = 2 * L + 1;
	return FMath::Exp(-Rho * 0.5) * FMath::Pow(Rho, L) * AssocLaguerre(LaguerreK, LaguerreAlpha, Rho);
}

double GwsOrbitalSolver::HybridAngleDeg(const FString& HybridName)
{
	if (HybridName == TEXT("sp")) return 180.0;
	if (HybridName == TEXT("sp2")) return 120.0;
	if (HybridName == TEXT("sp3")) return 109.47;
	return 0.0;
}

double GwsOrbitalSolver::ElectronDensity(int32 N, int32 L, int32 M, double ROverA0, double ThetaRad, double PhiRad)
{
	const double R = HydrogenRadialWavefunction(N, L, ROverA0);
	const double Y = RealSphericalHarmonic(L, M, ThetaRad, PhiRad);
	return R * R * Y * Y;
}

FString GwsOrbitalSolver::SolverVersion()
{
	return TEXT("GwsOrbitalSolver 1.0 (nodes n-l-1/l, real spherical harmonics, hybrid angles)");
}
