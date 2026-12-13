// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "lab/gwsorbitalsampler.h"

using namespace GwsOrbitalSampler;

namespace
{
	/* ---- 确定性 PRNG：xorshift32 + 32-bit 均匀/标准正态，全整数无全局随机源 ---- */
	constexpr uint32 GwsOsXorshift(uint32 X)
	{
		X ^= X << 13;
		X ^= X >> 17;
		X ^= X << 5;
		return X;
	}

	double GwsOsUniform(FGwsSamplerState& S)
	{
		S.Seed = GwsOsXorshift(S.Seed);
		// 2^32 精确表示为 double，无精度丢失
		return static_cast<double>(S.Seed) / 4294967296.0;
	}

	/** 球面均匀方向（接受拒绝不需要它，但作为 fallback 与 s 轨道采样用）。 */
	FVector GwsOsRandomUnit(FGwsSamplerState& S)
	{
		const double U = GwsOsUniform(S) * 2.0 - 1.0;
		const double Phi = GwsOsUniform(S) * 6.283185307179586;
		const double R = FMath::Sqrt(FMath::Max(0.0, 1.0 - U * U));
		return FVector(R * FMath::Cos(Phi), U, R * FMath::Sin(Phi));
	}

	/* ---- 径向权重 w(r)，与 GwsOrbitalSolver 的解析波函数同源（未归一化） ---- */
	double GwsOsRadialWeight(EGwsOrbitalId Id, double R)
	{
		if (R < 0.0)
		{
			return 0.0;
		}
		switch (Id)
		{
		case EGwsOrbitalId::S1s:
			return R * R * FMath::Exp(-2.0 * R);                        // 最可几 a0
		case EGwsOrbitalId::S2s:
		{
			const double D = R - 2.0;
			return R * R * D * D * FMath::Exp(-R);                      // r=2a0 径向节面
		}
		case EGwsOrbitalId::P2px:
		case EGwsOrbitalId::P2py:
		case EGwsOrbitalId::P2pz:
			return FMath::Pow(R, 4.0) * FMath::Exp(-R);                 // 最可几 4a0
		case EGwsOrbitalId::D3dxy:
		case EGwsOrbitalId::D3dyz:
		case EGwsOrbitalId::D3dxz:
		case EGwsOrbitalId::D3dz2:
		case EGwsOrbitalId::D3dx2y2:
			return FMath::Pow(R, 6.0) * FMath::Exp(-2.0 * R / 3.0);
		default:
			return 0.0;
		}
	}

	/** 每种径向分布的定义域上限（a0）。 */
	double GwsOsRadiusMax(EGwsOrbitalId Id)
	{
		switch (Id)
		{
		case EGwsOrbitalId::S1s: return 16.0;
		case EGwsOrbitalId::S2s: return 20.0;
		case EGwsOrbitalId::P2px:
		case EGwsOrbitalId::P2py:
		case EGwsOrbitalId::P2pz: return 20.0;
		default: return 28.0;   // 3d
		}
	}

	/**
	 * 构造径向 CDF 并反变换采样。CDF 表在首次使用时按 ID 缓存（线程安全由调用方保证；
	 * 求解器为纯函数式，可在 UI 线程预建后只读）。
	 */
	struct FGwsOsCdf
	{
		static constexpr int32 BinCount = 2048;
		double Step = 0.0;
		TArray<double> Cumulative;   // 长度 BinCount+1，归一化到 [0,1]

		void Build(EGwsOrbitalId Id)
		{
			const double RMax = GwsOsRadiusMax(Id);
			Step = RMax / BinCount;
			Cumulative.SetNum(BinCount + 1);
			double Acc = 0.0;
			Cumulative[0] = 0.0;
			for (int32 i = 0; i < BinCount; ++i)
			{
				Acc += GwsOsRadialWeight(Id, (i + 0.5) * Step) * Step;
				Cumulative[i + 1] = Acc;
			}
			const double Inv = Acc > 0.0 ? 1.0 / Acc : 0.0;
			for (int32 i = 1; i <= BinCount; ++i)
			{
				Cumulative[i] *= Inv;
			}
		}

		double Inverse(double U) const
		{
			if (Cumulative.Num() < BinCount + 1)
			{
				return 0.0;
			}
			U = FMath::Clamp(U, 0.0, 1.0);
			int32 Lo = 0, Hi = BinCount;
			while (Hi - Lo > 1)
			{
				const int32 Mid = (Lo + Hi) >> 1;
				if (Cumulative[Mid] < U) Lo = Mid; else Hi = Mid;
			}
			const double D = Cumulative[Lo + 1] - Cumulative[Lo];
			const double Frac = D > 0.0 ? (U - Cumulative[Lo]) / D : 0.0;
			return (Lo + Frac) * Step;
		}
	};

	/** 角向 |Y|^2 的接受概率，输入单位向量，值域 [0,1]。 */
	double GwsOsAngularAccept(EGwsOrbitalId Id, const FVector& D)
	{
		const double X = D.X, Y = D.Y, Z = D.Z;
		switch (Id)
		{
		case EGwsOrbitalId::S1s:
		case EGwsOrbitalId::S2s:
			return 1.0;                                     // 球形，各向同性
		case EGwsOrbitalId::P2px: return X * X;             // p_x 两瓣沿 x
		case EGwsOrbitalId::P2py: return Y * Y;
		case EGwsOrbitalId::P2pz: return Z * Z;
		case EGwsOrbitalId::D3dxy: return 4.0 * X * X * Y * Y;
		case EGwsOrbitalId::D3dyz: return 4.0 * Y * Y * Z * Z;
		case EGwsOrbitalId::D3dxz: return 4.0 * X * X * Z * Z;
		case EGwsOrbitalId::D3dz2:
		{
			const double T = (3.0 * Z * Z - 1.0) / 2.0;    // 双瓣+环
			return T * T;
		}
		case EGwsOrbitalId::D3dx2y2:
		{
			const double T = X * X - Y * Y;
			return T * T;
		}
		default: return 1.0;
		}
	}

	/** 接受-拒绝采样方向；上限保护防死循环。 */
	FVector GwsOsSampleDirection(FGwsSamplerState& S, EGwsOrbitalId Id)
	{
		if (Id == EGwsOrbitalId::S1s || Id == EGwsOrbitalId::S2s)
		{
			return GwsOsRandomUnit(S);
		}
		for (int32 Guard = 0; Guard < 2000; ++Guard)
		{
			const FVector D = GwsOsRandomUnit(S);
			if (GwsOsUniform(S) < GwsOsAngularAccept(Id, D))
			{
				return D;
			}
		}
		// 兜底：沿主轴，保证有输出（理论上不可达）
		return FVector(1.0, 0.0, 0.0);
	}
}

TArray<FGwsOrbitalMeta> GwsOrbitalSampler::OrbitalCatalog()
{
	TArray<FGwsOrbitalMeta> Out;
	Out.Add(Metadata(EGwsOrbitalId::S1s));
	Out.Add(Metadata(EGwsOrbitalId::S2s));
	Out.Add(Metadata(EGwsOrbitalId::P2px));
	Out.Add(Metadata(EGwsOrbitalId::P2py));
	Out.Add(Metadata(EGwsOrbitalId::P2pz));
	Out.Add(Metadata(EGwsOrbitalId::D3dxy));
	Out.Add(Metadata(EGwsOrbitalId::D3dyz));
	Out.Add(Metadata(EGwsOrbitalId::D3dxz));
	Out.Add(Metadata(EGwsOrbitalId::D3dz2));
	Out.Add(Metadata(EGwsOrbitalId::D3dx2y2));
	return Out;
}

FGwsOrbitalMeta GwsOrbitalSampler::Metadata(EGwsOrbitalId Id)
{
	FGwsOrbitalMeta M;
	M.Id = Id;
	switch (Id)
	{
	case EGwsOrbitalId::S1s:
		M.Label = TEXT("1s"); M.Shell = TEXT("K"); M.ColorRgb = 0x6FD8FF; M.BoundaryA0 = 2.8; break;
	case EGwsOrbitalId::S2s:
		M.Label = TEXT("2s"); M.Shell = TEXT("L"); M.ColorRgb = 0xB79BFF; M.BoundaryA0 = 10.0;
		M.NodeIds.Add(TEXT("r2")); break;
	case EGwsOrbitalId::P2px:
		M.Label = TEXT("2px"); M.Shell = TEXT("L"); M.ColorRgb = 0xFFD166;
		M.NodeIds.Add(TEXT("pl:x")); break;
	case EGwsOrbitalId::P2py:
		M.Label = TEXT("2py"); M.Shell = TEXT("L"); M.ColorRgb = 0xFF9F68;
		M.NodeIds.Add(TEXT("pl:y")); break;
	case EGwsOrbitalId::P2pz:
		M.Label = TEXT("2pz"); M.Shell = TEXT("L"); M.ColorRgb = 0xFFE066;
		M.NodeIds.Add(TEXT("pl:z")); break;
	case EGwsOrbitalId::D3dxy:
		M.Label = TEXT("3dxy"); M.Shell = TEXT("M"); M.ColorRgb = 0x6FE0A0;
		M.NodeIds.Add(TEXT("pl:x")); M.NodeIds.Add(TEXT("pl:y")); break;
	case EGwsOrbitalId::D3dyz:
		M.Label = TEXT("3dyz"); M.Shell = TEXT("M"); M.ColorRgb = 0x6FC9E0;
		M.NodeIds.Add(TEXT("pl:y")); M.NodeIds.Add(TEXT("pl:z")); break;
	case EGwsOrbitalId::D3dxz:
		M.Label = TEXT("3dxz"); M.Shell = TEXT("M"); M.ColorRgb = 0xFF9F7F;
		M.NodeIds.Add(TEXT("pl:x")); M.NodeIds.Add(TEXT("pl:z")); break;
	case EGwsOrbitalId::D3dz2:
		M.Label = TEXT("3dz2"); M.Shell = TEXT("M"); M.ColorRgb = 0xFFD98A;
		M.NodeIds.Add(TEXT("cone")); break;
	case EGwsOrbitalId::D3dx2y2:
		M.Label = TEXT("3dx2y2"); M.Shell = TEXT("M"); M.ColorRgb = 0xD49FFF;
		M.NodeIds.Add(TEXT("pl:d1")); M.NodeIds.Add(TEXT("pl:d2")); break;
	default: break;
	}
	return M;
}

EGwsOrbitalId GwsOrbitalSampler::OrbitalIdFromLabel(const FString& Label)
{
	const FString L = Label.ToLower();
	if (L == TEXT("1s")) return EGwsOrbitalId::S1s;
	if (L == TEXT("2s")) return EGwsOrbitalId::S2s;
	if (L == TEXT("2px")) return EGwsOrbitalId::P2px;
	if (L == TEXT("2py")) return EGwsOrbitalId::P2py;
	if (L == TEXT("2pz")) return EGwsOrbitalId::P2pz;
	if (L == TEXT("3dxy")) return EGwsOrbitalId::D3dxy;
	if (L == TEXT("3dyz")) return EGwsOrbitalId::D3dyz;
	if (L == TEXT("3dxz")) return EGwsOrbitalId::D3dxz;
	if (L == TEXT("3dz2") || L == TEXT("3dz^2")) return EGwsOrbitalId::D3dz2;
	if (L == TEXT("3dx2y2") || L == TEXT("3dx2-y2")) return EGwsOrbitalId::D3dx2y2;
	return EGwsOrbitalId::S1s;
}

void GwsOrbitalSampler::Init(FGwsSamplerState& State, uint32 Seed)
{
	State.Seed = Seed == 0u ? 0x9E3779B9u : Seed;
}

FGwsFlashPoint GwsOrbitalSampler::Sample(FGwsSamplerState& State, EGwsOrbitalId Id)
{
	// CDF 每次重建（纯函数式、无静态可变状态；2048 bin 开销可接受）。
	FGwsOsCdf Cdf;
	Cdf.Build(Id);
	const double Radius = Cdf.Inverse(GwsOsUniform(State));
	const FVector Dir = GwsOsSampleDirection(State, Id);
	FGwsFlashPoint P;
	P.X = Radius * Dir.X;
	P.Y = Radius * Dir.Y;
	P.Z = Radius * Dir.Z;
	return P;
}

TArray<FGwsFlashPoint> GwsOrbitalSampler::SampleBatch(FGwsSamplerState& State, EGwsOrbitalId Id, int32 Count)
{
	TArray<FGwsFlashPoint> Out;
	const int32 SafeCount = FMath::Clamp(Count, 0, 100000);
	Out.Reserve(SafeCount);
	FGwsOsCdf Cdf;
	Cdf.Build(Id);                       // 批采样只建一次 CDF
	for (int32 i = 0; i < SafeCount; ++i)
	{
		const double Radius = Cdf.Inverse(GwsOsUniform(State));
		const FVector Dir = GwsOsSampleDirection(State, Id);
		FGwsFlashPoint P;
		P.X = Radius * Dir.X;
		P.Y = Radius * Dir.Y;
		P.Z = Radius * Dir.Z;
		Out.Add(P);
	}
	return Out;
}

double GwsOrbitalSampler::RadialWeight(EGwsOrbitalId Id, double RadiusA0)
{
	return GwsOsRadialWeight(Id, RadiusA0);
}

double GwsOrbitalSampler::MostProbableRadiusA0(EGwsOrbitalId Id)
{
	// 解析峰值：1s->1, 2s->约0.764与5.236(双峰，取外峰5.236), 2p->4, 3d->9
	switch (Id)
	{
	case EGwsOrbitalId::S1s: return 1.0;
	case EGwsOrbitalId::S2s: return 3.0 + FMath::Sqrt(5.0); // ≈5.236
	case EGwsOrbitalId::P2px:
	case EGwsOrbitalId::P2py:
	case EGwsOrbitalId::P2pz: return 4.0;
	default: return 9.0;   // 3d: r^6 e^(-2r/3) 峰值 r=9
	}
}

FString GwsOrbitalSampler::SolverVersion()
{
	return TEXT("GwsOrbitalSampler 1.0 (deterministic xorshift32 + radial CDF inverse + |Y|^2 rejection)");
}
