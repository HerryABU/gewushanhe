// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "lab/gwsatomspectrasolver.h"

namespace
{
	constexpr double SpRydbergInfinity = 10973731.568160;	// m^-1, CODATA 2018
	constexpr double SpElectronMassKg = 9.1093837015e-31;
	constexpr double SpProtonMassKg = 1.67262192369e-27;
	constexpr double SpBohrEnergyEv = 13.605693122994;		// eV, Rydberg energy
	constexpr double SpNmPerMeter = 1.0e9;
}

double GwsAtomSpectraSolver::RydbergConstantPerMeter(int32 AtomicNumber)
{
	// Reduced-mass correction: R_Z = R_inf / (1 + m_e/M_nucleus).
	// Approximate nuclear mass as Z protons (adequate for game accuracy <= 0.1 nm).
	const double NuclearMassKg = FMath::Max<double>(AtomicNumber, 1) * SpProtonMassKg;
	const double MuFactor = 1.0 / (1.0 + SpElectronMassKg / NuclearMassKg);
	return SpRydbergInfinity * MuFactor;
}

double GwsAtomSpectraSolver::WavelengthNanometer(int32 AtomicNumber, int32 NLow, int32 NHigh)
{
	if (NLow < 1 || NHigh <= NLow || AtomicNumber < 1)
	{
		return 0.0;
	}
	const double Rz = RydbergConstantPerMeter(AtomicNumber);
	const double InvLambda = Rz * (1.0 / (NLow * NLow) - 1.0 / (NHigh * NHigh));
	if (InvLambda <= 0.0)
	{
		return 0.0;
	}
	return SpNmPerMeter / InvLambda;
}

double GwsAtomSpectraSolver::BohrEnergyEv(int32 AtomicNumber, int32 PrincipalQuantumNumber)
{
	if (PrincipalQuantumNumber < 1 || AtomicNumber < 1)
	{
		return 0.0;
	}
	return -SpBohrEnergyEv * AtomicNumber * AtomicNumber / (PrincipalQuantumNumber * PrincipalQuantumNumber);
}

double GwsAtomSpectraSolver::TransitionEnergyEv(int32 AtomicNumber, int32 NLow, int32 NHigh)
{
	return FMath::Abs(BohrEnergyEv(AtomicNumber, NHigh) - BohrEnergyEv(AtomicNumber, NLow));
}

FString GwsAtomSpectraSolver::LineFamilyName(int32 NLow)
{
	switch (NLow)
	{
	case 1: return TEXT("lyman");
	case 2: return TEXT("balmer");
	case 3: return TEXT("paschen");
	case 4: return TEXT("brackett");
	case 5: return TEXT("pfund");
	default: return TEXT("other");
	}
}

TArray<FString> GwsAtomSpectraSolver::AufbauOrder()
{
	// Madelung (n+l, then n) up to 7p: 1s 2s 2p 3s 3p 4s 3d 4p 5s 4d 5p 6s 4f 5d 6p 7s 5f 6d 7p
	static const TCHAR* Order[] = {
		TEXT("1s"), TEXT("2s"), TEXT("2p"), TEXT("3s"), TEXT("3p"), TEXT("4s"), TEXT("3d"),
		TEXT("4p"), TEXT("5s"), TEXT("4d"), TEXT("5p"), TEXT("6s"), TEXT("4f"), TEXT("5d"),
		TEXT("6p"), TEXT("7s"), TEXT("5f"), TEXT("6d"), TEXT("7p")
	};
	TArray<FString> Out;
	for (const TCHAR* Item : Order)
	{
		Out.Add(Item);
	}
	return Out;
}

FString GwsAtomSpectraSolver::ElectronConfiguration(int32 AtomicNumber)
{
	if (AtomicNumber < 1)
	{
		return FString();
	}
	const TArray<FString> Order = AufbauOrder();
	TArray<int32> Filled;
	Filled.SetNum(Order.Num());
	int32 Remaining = AtomicNumber;
	for (int32 i = 0; i < Order.Num() && Remaining > 0; ++i)
	{
		const int32 L = SubshellLFromLetter(Order[i].Right(1));
		const int32 Cap = SubshellCapacity(L);
		const int32 Take = FMath::Min(Remaining, Cap);
		Filled[i] = Take;
		Remaining -= Take;
	}

	// 反常修正：Cr(24)=[Ar]3d5 4s1、Cu(29)=[Ar]3d10 4s1，及同族 Mo(42)/Ag(47)/Au(79)。
	const int32 Anomalies[] = { 24, 29, 42, 47, 79 };
	bool bIsAnomaly = false;
	for (int32 Z : Anomalies)
	{
		if (Z == AtomicNumber) { bIsAnomaly = true; break; }
	}
	if (bIsAnomaly)
	{
		// 把 4s/5s/6s 的 2 个电子各挪 1 个到 (n-1)d，形成 d5 或 d9->d10
		for (int32 i = 0; i < Order.Num(); ++i)
		{
			if (Order[i].EndsWith(TEXT("s")) && Filled[i] == 2 && i + 1 < Order.Num()
				&& Order[i + 1].EndsWith(TEXT("d")))
			{
				--Filled[i];
				++Filled[i + 1];
				break;
			}
		}
	}

	FString Out;
	for (int32 i = 0; i < Order.Num(); ++i)
	{
		if (Filled[i] > 0)
		{
			if (!Out.IsEmpty()) Out += TCHAR(' ');
			Out += Order[i];
			Out += FString::FromInt(Filled[i]);
		}
	}
	return Out;
}

int32 GwsAtomSpectraSolver::SubshellCapacity(int32 OrbitalL)
{
	if (OrbitalL < 0)
	{
		return 0;
	}
	return 2 * (2 * OrbitalL + 1);
}

int32 GwsAtomSpectraSolver::SubshellLFromLetter(const FString& Letter)
{
	if (Letter == TEXT("s")) return 0;
	if (Letter == TEXT("p")) return 1;
	if (Letter == TEXT("d")) return 2;
	if (Letter == TEXT("f")) return 3;
	return -1;
}

FString GwsAtomSpectraSolver::SolverVersion()
{
	return TEXT("GwsAtomSpectraSolver 1.0 (Rydberg+Bohr+Aufbau, reduced-mass corrected)");
}
