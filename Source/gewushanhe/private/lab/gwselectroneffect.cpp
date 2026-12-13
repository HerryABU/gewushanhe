// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "lab/gwselectroneffect.h"
#include "lab/gwsperiodictable.h"

using namespace GwsElectronicEffect;

namespace
{
	/* Pauling 电负性（教学常用值）。完整表在 DT-electronegativity.json；此处为独立可调用的精简表。 */
	double GwsEeElectronegativity(const FString& S)
{
	const GwsPeriodicTable::FElement* E = GwsPeriodicTable::Find(S);
	return E ? E->Electronegativity : 0.0;
}

	struct GwsEeGroupDef
	{
		const TCHAR* Id;
		EGwsEffectKind Kind;
		double Strength;
		const TCHAR* Label;
	};

	/* 基团效应内置表：−I/−M 吸电子，+I/+M 推电子（有机化学教学常用定性强度）。 */
	const GwsEeGroupDef GwsEeGroups[] = {
		{ TEXT("-NO2"),  EGwsEffectKind::Withdrawing, 1.6, TEXT("-I/-M") },
		{ TEXT("-CN"),   EGwsEffectKind::Withdrawing, 1.3, TEXT("-I/-M") },
		{ TEXT("-CHO"),  EGwsEffectKind::Withdrawing, 1.1, TEXT("-I/-M") },
		{ TEXT("-COOH"), EGwsEffectKind::Withdrawing, 1.2, TEXT("-I/-M") },
		{ TEXT("-COOR"), EGwsEffectKind::Withdrawing, 1.0, TEXT("-I/-M") },
		{ TEXT("-COR"),  EGwsEffectKind::Withdrawing, 1.0, TEXT("-I/-M") },
		{ TEXT("-Cl"),   EGwsEffectKind::Withdrawing, 0.8, TEXT("-I/+M") },
		{ TEXT("-Br"),   EGwsEffectKind::Withdrawing, 0.7, TEXT("-I/+M") },
		{ TEXT("-F"),    EGwsEffectKind::Withdrawing, 1.0, TEXT("-I/+M") },
		{ TEXT("-OH"),   EGwsEffectKind::Donating,    0.7, TEXT("+M/-I") },
		{ TEXT("-OR"),   EGwsEffectKind::Donating,    0.8, TEXT("+M/-I") },
		{ TEXT("-NH2"),  EGwsEffectKind::Donating,    1.0, TEXT("+M/-I") },
		{ TEXT("-NHR"),  EGwsEffectKind::Donating,    1.0, TEXT("+M/-I") },
		{ TEXT("-CH3"),  EGwsEffectKind::Donating,    0.3, TEXT("+I") },
		{ TEXT("-C2H5"), EGwsEffectKind::Donating,    0.35, TEXT("+I") },
		{ TEXT("-H"),    EGwsEffectKind::Neutral,     0.0, TEXT("ref") },
	};

	FGwsEffect GwsEeMakeEffect(const GwsEeGroupDef& Def)
	{
		FGwsEffect E;
		E.Kind = Def.Kind;
		E.Strength = Def.Strength;
		E.Label = Def.Label;
		return E;
	}
}

double GwsElectronicEffect::PaulingElectronegativity(const FString& Symbol)
{
	return GwsEeElectronegativity(Symbol);
}

FGwsBondPolarity GwsElectronicEffect::BondPolarity(const FString& SymbolA, const FString& SymbolB)
{
	FGwsBondPolarity P;
	P.ElectronegativityA = GwsEeElectronegativity(SymbolA);
	P.ElectronegativityB = GwsEeElectronegativity(SymbolB);
	P.DeltaElectronegativity = FMath::Abs(P.ElectronegativityA - P.ElectronegativityB);
	if (P.ElectronegativityA > P.ElectronegativityB)
	{
		P.NegativeEndSymbol = SymbolA;
		P.PositiveEndSymbol = SymbolB;
	}
	else if (P.ElectronegativityB > P.ElectronegativityA)
	{
		P.NegativeEndSymbol = SymbolB;
		P.PositiveEndSymbol = SymbolA;
	}
	return P;
}

FString GwsElectronicEffect::BondType(double DeltaElectronegativity)
{
	if (DeltaElectronegativity < 0.4) return TEXT("nonpolar");
	if (DeltaElectronegativity < 1.7) return TEXT("polar");
	return TEXT("ionic");
}

double GwsElectronicEffect::InductiveAtDistance(double Strength, int32 BondDistance, double DecayAlpha)
{
	if (BondDistance < 0)
	{
		return 0.0;
	}
	return Strength * FMath::Exp(-DecayAlpha * BondDistance);
}

FGwsEffect GwsElectronicEffect::SubstituentEffect(const FString& GroupId)
{
	for (const GwsEeGroupDef& Def : GwsEeGroups)
	{
		if (FString(Def.Id).Equals(GroupId, ESearchCase::IgnoreCase))
		{
			return GwsEeMakeEffect(Def);
		}
	}
	return FGwsEffect();
}

TArray<FGwsEffect> GwsElectronicEffect::SubstituentCatalog()
{
	TArray<FGwsEffect> Out;
	for (const GwsEeGroupDef& Def : GwsEeGroups)
	{
		Out.Add(GwsEeMakeEffect(Def));
	}
	return Out;
}

FLinearColor GwsElectronicEffect::ChargeColor(double SignedStrength)
{
	// 教学配色：负（吸电子/富电子 δ−）→红；正（推电子/缺电子 δ+）→蓝；0→灰。
	const double S = FMath::Clamp(SignedStrength, -1.0, 1.0);
	const FLinearColor Neutral(0.55f, 0.57f, 0.60f, 1.0f);
	const FLinearColor Negative(0.95f, 0.20f, 0.18f, 1.0f);   // δ− 红
	const FLinearColor Positive(0.20f, 0.45f, 0.95f, 1.0f);   // δ+ 蓝
	return S < 0.0
		? FMath::Lerp(Neutral, Negative, FMath::Abs(S))
		: FMath::Lerp(Neutral, Positive, S);
}

double GwsElectronicEffect::BondColorStrength(const FGwsBondPolarity& Polarity, bool bForAtomA)
{
	// 幅值按电负性差归一（差 2.0 视为满强度）；A 端符号由 A 相对 B 的电负性决定。
	const double Magnitude = FMath::Clamp(Polarity.DeltaElectronegativity / 2.0, 0.0, 1.0);
	const bool bAIsNegative = Polarity.ElectronegativityA > Polarity.ElectronegativityB;
	const bool bThisIsNegative = bForAtomA ? bAIsNegative : !bAIsNegative;
	return bThisIsNegative ? -Magnitude : Magnitude;
}

FString GwsElectronicEffect::SolverVersion()
{
	return TEXT("GwsElectronicEffect 1.0 (Pauling EN, inductive decay, donating/withdrawing charge colors)");
}
