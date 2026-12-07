// Copyright HerryABU. All Rights Reserved.

#include "lab/gwschemistrysolver.h"

namespace
{
	/** Parse a formula like "Ca(OH)2" into {Ca:1, O:2, H:2}. */
	TMap<FString, int32> ParseFormula(const FString& Formula)
	{
		TMap<FString, int32> Counts;
		TArray<FString> Stack;
		int32 I = 0;
		const int32 Len = Formula.Len();
		while (I < Len)
		{
			const TCHAR C = Formula[I];
			if (C == TCHAR('('))
			{
				Stack.Add(TEXT(""));
				++I;
			}
			else if (C == TCHAR(')'))
			{
				FString Group = Stack.Pop();
				++I;
				int32 Mult = 0;
				while (I < Len && FChar::IsDigit(Formula[I]))
				{
					Mult = Mult * 10 + (Formula[I] - TCHAR('0'));
					++I;
				}
				if (Mult == 0) Mult = 1;
				if (Stack.Num() > 0)
				{
					Stack.Last() += Group; // nested groups are flattened into the token stream
				}
				else
				{
					// Apply group multiplier to every element parsed inside.
					int32 J = 0;
					while (J < Group.Len())
					{
						if (FChar::IsUpper(Group[J]))
						{
							FString Elem;
							Elem += Group[J++];
							while (J < Group.Len() && FChar::IsLower(Group[J])) Elem += Group[J++];
							int32 N = 0;
							while (J < Group.Len() && FChar::IsDigit(Group[J]))
							{
								N = N * 10 + (Group[J] - TCHAR('0'));
								++J;
							}
							Counts.FindOrAdd(Elem) += (N == 0 ? 1 : N) * Mult;
						}
						else ++J;
					}
				}
			}
			else if (FChar::IsUpper(C))
			{
				FString Elem;
				Elem += C;
				++I;
				while (I < Len && FChar::IsLower(Formula[I])) Elem += Formula[I++];
				int32 N = 0;
				while (I < Len && FChar::IsDigit(Formula[I]))
				{
					N = N * 10 + (Formula[I] - TCHAR('0'));
					++I;
				}
				Counts.FindOrAdd(Elem) += (N == 0 ? 1 : N);
			}
			else
			{
				++I; // skip separators like '.'
			}
		}
		return Counts;
	}

	bool SolveHomogeneous(TArray<TArray<double>>& A, TArray<double>& OutX)
	{
		const int32 Rows = A.Num();
		if (Rows == 0) return false;
		const int32 Cols = A[0].Num();
		TArray<TArray<double>> M = A;
		TArray<int32> PivotCol;
		int32 Row = 0;
		for (int32 Col = 0; Col < Cols && Row < Rows; ++Col)
		{
			int32 Pivot = Row;
			for (int32 R = Row + 1; R < Rows; ++R)
			{
				if (FMath::Abs(M[R][Col]) > FMath::Abs(M[Pivot][Col])) Pivot = R;
			}
			if (FMath::Abs(M[Pivot][Col]) < 1e-9) continue;
			Swap(M[Row], M[Pivot]);
			const double Div = M[Row][Col];
			for (int32 J = Col; J < Cols; ++J) M[Row][J] /= Div;
			for (int32 R = 0; R < Rows; ++R)
			{
				if (R == Row) continue;
				const double F = M[R][Col];
				for (int32 J = Col; J < Cols; ++J) M[R][J] -= F * M[Row][J];
			}
			PivotCol.Add(Col);
			++Row;
		}
		if (PivotCol.Num() != Cols - 1) return false; // expect 1-dim nullspace
		// Free variable = last column; set it to 1.
		OutX.SetNumZeroed(Cols);
		OutX[Cols - 1] = 1.0;
		for (int32 R = PivotCol.Num() - 1; R >= 0; --R)
		{
			double Sum = 0.0;
			for (int32 J = PivotCol[R] + 1; J < Cols; ++J) Sum += M[R][J] * OutX[J];
			OutX[PivotCol[R]] = -Sum;
		}
		return true;
	}
}

GwsChemistrySolver::FGwsBalanceResult GwsChemistrySolver::Balance(const FGwsReactionTemplate& Reaction)
{
	FGwsBalanceResult Result;
	const int32 N = Reaction.Reactants.Num() + Reaction.Products.Num();
	if (N < 2)
	{
		Result.Error = TEXT("too few species");
		return Result;
	}

	TArray<FString> Elements;
	auto Collect = [&Elements](const FGwsSpecies& S)
	{
		for (const TPair<FString, int32>& P : ParseFormula(S.Formula))
		{
			if (!Elements.Contains(P.Key)) Elements.Add(P.Key);
		}
	};
	for (const FGwsSpecies& S : Reaction.Reactants) Collect(S);
	for (const FGwsSpecies& S : Reaction.Products) Collect(S);

	// Build element-balance matrix: reactants positive, products negative.
	TArray<TArray<double>> A;
	for (int32 E = 0; E < Elements.Num(); ++E)
	{
		TArray<double> Row;
		Row.SetNumZeroed(N);
		for (int32 I = 0; I < Reaction.Reactants.Num(); ++I)
		{
			Row[I] = static_cast<double>(ParseFormula(Reaction.Reactants[I].Formula).FindRef(Elements[E]));
		}
		for (int32 I = 0; I < Reaction.Products.Num(); ++I)
		{
			Row[Reaction.Reactants.Num() + I] = -static_cast<double>(ParseFormula(Reaction.Products[I].Formula).FindRef(Elements[E]));
		}
		A.Add(Row);
	}

	if (!SolveHomogeneous(A, Result.Coefficients))
	{
		Result.Error = TEXT("cannot balance (element matrix rank mismatch)");
		return Result;
	}

	// Scale to smallest positive integer.
	double MinAbs = MAX_dbl;
	for (double C : Result.Coefficients)
	{
		if (C > 1e-9) MinAbs = FMath::Min(MinAbs, C);
	}
	for (double& C : Result.Coefficients)
	{
		if (MinAbs > 0.0) C /= MinAbs;
	}
	return Result;
}

double GwsChemistrySolver::ReactionEnthalpy(const FGwsReactionTemplate& Reaction)
{
	return Reaction.EnthalpyKJPerMol;
}

bool GwsChemistrySolver::WillProceed(const FGwsReactionTemplate& Reaction, double TemperatureKelvin)
{
	if (TemperatureKelvin <= 0.0) return false;
	// Simplified: exothermic reactions proceed; endothermic need thermal energy
	// above activation barrier (T approximated in Kelvin * 0.008314 kJ/mol).
	const double ThermalKJ = TemperatureKelvin * 0.008314;
	return Reaction.EnthalpyKJPerMol < 0.0 || ThermalKJ >= Reaction.ActivationEnergyKJ;
}

FString GwsChemistrySolver::DescribeObservation(const FGwsReactionTemplate& Reaction)
{
	TArray<FString> Parts;
	for (const FGwsSpecies& S : Reaction.Products)
	{
		if (S.bPrecipitate) Parts.Add(FString::Printf(TEXT("生成%s沉淀"), *S.Name));
		if (S.bGasEvolution) Parts.Add(FString::Printf(TEXT("放出%s气体"), *S.Name));
		if (S.Phase == EGwsPhase::Aqueous && S.Color != FLinearColor::White)
		{
			Parts.Add(FString::Printf(TEXT("溶液呈 %.2f,%.2f,%.2f"), S.Color.R, S.Color.G, S.Color.B));
		}
	}
	return Parts.Num() > 0 ? FString::Join(Parts, TEXT("，")) : TEXT("无明显现象");
}

TArray<GwsChemistrySolver::FGwsReactionTemplate> GwsChemistrySolver::BuiltinReactions()
{
	TArray<FGwsReactionTemplate> Out;

	FGwsReactionTemplate Neutralization;
	Neutralization.Id = TEXT("neutralization-hcl-naoh");
	Neutralization.Name = TEXT("盐酸 + 氢氧化钠 → 氯化钠 + 水（中和）");
	FGwsSpecies HCl; HCl.Formula = TEXT("HCl"); HCl.Name = TEXT("盐酸"); HCl.Phase = EGwsPhase::Aqueous; HCl.Stoichiometry = 1;
	FGwsSpecies NaOH; NaOH.Formula = TEXT("NaOH"); NaOH.Name = TEXT("氢氧化钠"); NaOH.Phase = EGwsPhase::Aqueous;
	FGwsSpecies NaCl; NaCl.Formula = TEXT("NaCl"); NaCl.Name = TEXT("氯化钠"); NaCl.Phase = EGwsPhase::Aqueous;
	FGwsSpecies H2O; H2O.Formula = TEXT("H2O"); H2O.Name = TEXT("水"); H2O.Phase = EGwsPhase::Liquid;
	Neutralization.Reactants.Add(HCl); Neutralization.Reactants.Add(NaOH);
	Neutralization.Products.Add(NaCl); Neutralization.Products.Add(H2O);
	Neutralization.EnthalpyKJPerMol = -57.3;
	Out.Add(Neutralization);

	FGwsReactionTemplate Precipitation;
	Precipitation.Id = TEXT("precipitation-agcl");
	Precipitation.Name = TEXT("硝酸银 + 氯化钠 → 氯化银沉淀（复分解）");
	FGwsSpecies AgNO3; AgNO3.Formula = TEXT("AgNO3"); AgNO3.Name = TEXT("硝酸银"); AgNO3.Phase = EGwsPhase::Aqueous;
	FGwsSpecies NaCl2; NaCl2.Formula = TEXT("NaCl"); NaCl2.Name = TEXT("氯化钠"); NaCl2.Phase = EGwsPhase::Aqueous;
	FGwsSpecies AgCl; AgCl.Formula = TEXT("AgCl"); AgCl.Name = TEXT("氯化银"); AgCl.Phase = EGwsPhase::Solid; AgCl.bPrecipitate = true; AgCl.Color = FLinearColor::White;
	FGwsSpecies NaNO3; NaNO3.Formula = TEXT("NaNO3"); NaNO3.Name = TEXT("硝酸钠"); NaNO3.Phase = EGwsPhase::Aqueous;
	Precipitation.Reactants.Add(AgNO3); Precipitation.Reactants.Add(NaCl2);
	Precipitation.Products.Add(AgCl); Precipitation.Products.Add(NaNO3);
	Precipitation.EnthalpyKJPerMol = -65.0;
	Out.Add(Precipitation);

	FGwsReactionTemplate Combustion;
	Combustion.Id = TEXT("combustion-methane");
	Combustion.Name = TEXT("甲烷燃烧 → 二氧化碳 + 水");
	FGwsSpecies CH4; CH4.Formula = TEXT("CH4"); CH4.Name = TEXT("甲烷"); CH4.Phase = EGwsPhase::Gas;
	FGwsSpecies O2; O2.Formula = TEXT("O2"); O2.Name = TEXT("氧气"); O2.Phase = EGwsPhase::Gas;
	FGwsSpecies CO2; CO2.Formula = TEXT("CO2"); CO2.Name = TEXT("二氧化碳"); CO2.Phase = EGwsPhase::Gas; CO2.bGasEvolution = true;
	FGwsSpecies H2O2; H2O2.Formula = TEXT("H2O"); H2O2.Name = TEXT("水"); H2O2.Phase = EGwsPhase::Gas;
	Combustion.Reactants.Add(CH4); Combustion.Reactants.Add(O2);
	Combustion.Products.Add(CO2); Combustion.Products.Add(H2O2);
	Combustion.EnthalpyKJPerMol = -890.3;
	Out.Add(Combustion);

	return Out;
}

FString GwsChemistrySolver::SolverVersion()
{
	return TEXT("GwsChemistrySolver 1.0 (data-driven templates, linear algebra balancing)");
}
