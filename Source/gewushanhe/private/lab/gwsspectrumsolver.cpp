// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "lab/gwsspectrumsolver.h"
#include "lab/gwsatomspectrasolver.h"

using namespace GwsSpectrumSolver;

namespace
{
	constexpr double SpVisibleMinNm = 380.0;
	constexpr double SpVisibleMaxNm = 780.0;

	/** 分段线性波长→RGB（可见区），与参考演示一致；边缘做亮度衰减。 */
	FLinearColor GwsSpVisibleRgb(double Wl)
	{
		double R = 0.0, G = 0.0, B = 0.0;
		if (Wl < 440.0)          { R = -(Wl - 440.0) / 60.0; B = 1.0; }
		else if (Wl < 490.0)     { G = (Wl - 440.0) / 50.0; B = 1.0; }
		else if (Wl < 510.0)     { G = 1.0; B = -(Wl - 510.0) / 20.0; }
		else if (Wl < 580.0)     { R = (Wl - 510.0) / 70.0; G = 1.0; }
		else if (Wl < 645.0)     { R = 1.0; G = -(Wl - 645.0) / 65.0; }
		else                     { R = 1.0; }

		double F = 1.0;
		if (Wl < 420.0)       F = 0.35 + 0.65 * (Wl - 380.0) / 40.0;
		else if (Wl > 700.0)  F = 0.35 + 0.65 * (780.0 - Wl) / 80.0;
		F = FMath::Clamp(F, 0.0, 1.0);

		auto Gamma = [F](double V) -> double
		{
			return FMath::Pow(FMath::Clamp(FMath::Max(0.0, V) * F, 0.0, 1.0), 0.8);
		};
		return FLinearColor(Gamma(R), Gamma(G), Gamma(B), 1.0);
	}
}

bool GwsSpectrumSolver::IsVisible(double WavelengthNm)
{
	return WavelengthNm >= SpVisibleMinNm && WavelengthNm <= SpVisibleMaxNm;
}

FString GwsSpectrumSolver::BandName(double WavelengthNm)
{
	if (WavelengthNm < SpVisibleMinNm) return TEXT("ultraviolet");
	if (WavelengthNm > SpVisibleMaxNm) return TEXT("infrared");
	return TEXT("visible");
}

FLinearColor GwsSpectrumSolver::WavelengthToRgb(double WavelengthNm)
{
	if (WavelengthNm < SpVisibleMinNm)
	{
		return FLinearColor(0.55f, 0.55f, 0.80f, 1.0f);   // 紫外：淡紫
	}
	if (WavelengthNm > SpVisibleMaxNm)
	{
		return FLinearColor(0.76f, 0.53f, 0.37f, 1.0f);   // 红外：淡棕
	}
	return GwsSpVisibleRgb(WavelengthNm);
}

TArray<FGwsElementFingerprint> GwsSpectrumSolver::FingerprintLibrary()
{
	TArray<FGwsElementFingerprint> Lib;

	FGwsElementFingerprint H;
	H.Symbol = TEXT("H");
	H.DisplayNameKey = TEXT("spectrum.element.hydrogen");
	const double HL[] = { 102.6, 121.6, 410.2, 434.0, 486.1, 656.3, 1282.0, 1875.0 };
	const double HI[] = { 0.9, 1.0, 0.55, 0.70, 0.85, 1.0, 0.60, 0.50 };
	for (int32 i = 0; i < 8; ++i)
	{
		FGwsSpectralLine L;
		L.WavelengthNm = HL[i];
		L.RelativeIntensity = HI[i];
		L.bVisible = IsVisible(HL[i]);
		H.Lines.Add(L);
	}
	Lib.Add(H);

	FGwsElementFingerprint Na;
	Na.Symbol = TEXT("Na");
	Na.DisplayNameKey = TEXT("spectrum.element.sodium");
	const double NaL[] = { 330.3, 498.3, 515.3, 568.8, 589.0, 589.6, 615.4 };
	const double NaI[] = { 0.30, 0.25, 0.25, 0.40, 1.00, 0.95, 0.30 };
	for (int32 i = 0; i < 7; ++i)
	{
		FGwsSpectralLine L;
		L.WavelengthNm = NaL[i];
		L.RelativeIntensity = NaI[i];
		L.bVisible = IsVisible(NaL[i]);
		Na.Lines.Add(L);
	}
	Lib.Add(Na);

	FGwsElementFingerprint Hg;
	Hg.Symbol = TEXT("Hg");
	Hg.DisplayNameKey = TEXT("spectrum.element.mercury");
	const double HgL[] = { 253.7, 404.7, 435.8, 546.1, 577.0, 579.1 };
	const double HgI[] = { 0.50, 0.50, 0.75, 0.90, 0.70, 0.70 };
	for (int32 i = 0; i < 6; ++i)
	{
		FGwsSpectralLine L;
		L.WavelengthNm = HgL[i];
		L.RelativeIntensity = HgI[i];
		L.bVisible = IsVisible(HgL[i]);
		Hg.Lines.Add(L);
	}
	Lib.Add(Hg);

	return Lib;
}

double GwsSpectrumSolver::HydrogenTransitionNm(int32 NLow, int32 NHigh)
{
	return GwsAtomSpectraSolver::WavelengthNanometer(1, NLow, NHigh);
}

double GwsSpectrumSolver::ScreenYForWavelength(double WavelengthNm, double ScreenTopPx, double ScreenBottomPx)
{
	// 参考演示：可见区映射 380->底(350) / 780->顶(150)，红上紫下。
	const double Mid = (ScreenTopPx + ScreenBottomPx) * 0.5;
	const double Half = (ScreenBottomPx - ScreenTopPx) * 0.5;
	if (WavelengthNm >= SpVisibleMinNm && WavelengthNm <= SpVisibleMaxNm)
	{
		// 长波(红)在上，短波(紫)在下
		const double T = (WavelengthNm - SpVisibleMinNm) / (SpVisibleMaxNm - SpVisibleMinNm);
		return Mid + Half - T * (2.0 * Half);
	}
	if (WavelengthNm < SpVisibleMinNm)
	{
		// 紫外：可见区下方窄带
		const double T = FMath::Clamp((SpVisibleMinNm - WavelengthNm) / 280.0, 0.0, 1.0);
		return (Mid + Half) + T * Half * 0.25;
	}
	// 红外：可见区上方窄带
	const double T = FMath::Clamp((WavelengthNm - SpVisibleMaxNm) / 1220.0, 0.0, 1.0);
	return (Mid - Half) - T * Half * 0.25;
}

double GwsSpectrumSolver::SpectrumXForWavelength(double WavelengthNm, double LMinNm, double LMaxNm,
	double X0Px, double X1Px)
{
	if (LMaxNm <= LMinNm)
	{
		return X0Px;
	}
	const double T = FMath::Clamp((WavelengthNm - LMinNm) / (LMaxNm - LMinNm), 0.0, 1.0);
	return X0Px + T * (X1Px - X0Px);
}

FString GwsSpectrumSolver::SolverVersion()
{
	return TEXT("GwsSpectrumSolver 1.0 (wavelength-to-RGB / fingerprints / screen mapping, vacuum nm)");
}
