// Copyright HerryABU. All Rights Reserved.

#include "lab/gwscircuittopology.h"

namespace
{
	/** Effective resistance for slider / resistance box / ideal meters. */
	double EffectiveResistance(const FGwsCircuitElement& E)
	{
		switch (E.Kind)
		{
		case EGwsCircuitElementKind::Slider:
			return FMath::Max(1e-6, E.ResistanceOhm * FMath::Clamp(E.SliderFraction, 0.0, 1.0));
		case EGwsCircuitElementKind::IdealAmmeter:
			return 1e-6;   // effectively zero: no voltage drop
		case EGwsCircuitElementKind::IdealVoltmeter:
			return 1e9;    // effectively infinite: no current
		default:
			return E.ResistanceOhm;
		}
	}

	/** Gaussian elimination with partial pivoting. Returns false on singular matrix. */
	bool SolveLinearSystem(TArray<TArray<double>>& A, TArray<double>& B, TArray<double>& OutX)
	{
		const int32 N = B.Num();
		if (N == 0)
		{
			return true;
		}
		for (int32 Col = 0; Col < N; ++Col)
		{
			int32 Pivot = Col;
			for (int32 Row = Col + 1; Row < N; ++Row)
			{
				if (FMath::Abs(A[Row][Col]) > FMath::Abs(A[Pivot][Col]))
				{
					Pivot = Row;
				}
			}
			if (FMath::Abs(A[Pivot][Col]) < 1e-12)
			{
				return false;
			}
			if (Pivot != Col)
			{
				Swap(A[Col], A[Pivot]);
				Swap(B[Col], B[Pivot]);
			}
			const double Div = A[Col][Col];
			for (int32 J = Col; J < N; ++J)
			{
				A[Col][J] /= Div;
			}
			B[Col] /= Div;
			for (int32 Row = 0; Row < N; ++Row)
			{
				if (Row == Col)
				{
					continue;
				}
				const double Factor = A[Row][Col];
				if (FMath::IsNearlyZero(Factor))
				{
					continue;
				}
				for (int32 J = Col; J < N; ++J)
				{
					A[Row][J] -= Factor * A[Col][J];
				}
				B[Row] -= Factor * B[Col];
			}
		}
		OutX = B;
		return true;
	}
}

FGwsCircuitSolution GwsCircuitTopology::Solve(const TArray<FGwsCircuitElement>& Elements)
{
	FGwsCircuitSolution Solution;
	if (Elements.Num() == 0)
	{
		Solution.Error = TEXT("empty circuit");
		return Solution;
	}

	// Collect node names, GND is reference (index -1).
	TArray<FString> Nodes;
	for (const FGwsCircuitElement& E : Elements)
	{
		if (E.NodeA != TEXT("GND") && !Nodes.Contains(E.NodeA)) Nodes.Add(E.NodeA);
		if (E.NodeB != TEXT("GND") && !Nodes.Contains(E.NodeB)) Nodes.Add(E.NodeB);
	}
	const int32 N = Nodes.Num();
	Solution.ElementIds.Reserve(Elements.Num());
	for (const FGwsCircuitElement& E : Elements)
	{
		Solution.ElementIds.Add(E.Id);
	}

	// MNA: for each resistor add conductance to diagonal/off-diagonal.
	// For each voltage source add an extra unknown (its branch current).
	TArray<TArray<double>> A;
	TArray<double> B;
	A.SetNumZeroed(N);
	for (int32 I = 0; I < N; ++I) A[I].SetNumZeroed(N);
	B.SetNumZeroed(N);

	TArray<int32> SourceUnknownIndex;
	SourceUnknownIndex.SetNum(Elements.Num());
	for (int32 I = 0; I < Elements.Num(); ++I)
	{
		SourceUnknownIndex[I] = INDEX_NONE;
	}

	// Voltage sources need extra unknowns; expand matrix.
	TArray<int32> SourceElemIndices;
	for (int32 I = 0; I < Elements.Num(); ++I)
	{
		if (!FMath::IsNearlyZero(Elements[I].EmfVolt))
		{
			SourceUnknownIndex[I] = N + SourceElemIndices.Num();
			SourceElemIndices.Add(I);
		}
	}
	const int32 M = N + SourceElemIndices.Num();
	A.SetNum(M);
	for (int32 I = 0; I < M; ++I)
	{
		A[I].SetNumZeroed(M);
		if (I >= N) B.Add(0.0);
	}

	auto NodeIndex = [&Nodes](const FString& Name) -> int32
	{
		if (Name == TEXT("GND")) return INDEX_NONE;
		return Nodes.Find(Name);
	};

	for (int32 I = 0; I < Elements.Num(); ++I)
	{
		const FGwsCircuitElement& E = Elements[I];
		const int32 IA = NodeIndex(E.NodeA);
		const int32 IB = NodeIndex(E.NodeB);
		if (!FMath::IsNearlyZero(E.EmfVolt))
		{
			// Voltage source constraint (MNA): V_A - V_B - I*r = Emf.
			// KCL rows carry +I at node A and -I at node B (current leaving A
			// through the source). Terminal voltage is V = Emf - I_out*r, so
			// the current-unknown coefficient must be -r. Using +r here is a
			// classic sign slip that silently drops the internal resistance
			// (10V/1r+4+6 would give 1.111A instead of 0.909A).
			const int32 K = SourceUnknownIndex[I];
			if (IA != INDEX_NONE) A[IA][K] += 1.0;
			if (IB != INDEX_NONE) A[IB][K] -= 1.0;
			const double R = E.InternalResistanceOhm;
			A[K][K] = -R;
			if (IA != INDEX_NONE) A[K][IA] += 1.0;
			if (IB != INDEX_NONE) A[K][IB] -= 1.0;
			B[K] = E.EmfVolt;
		}
		else
		{
			const double EffectiveR = EffectiveResistance(E);
			const double G = EffectiveR > 1e-9 ? 1.0 / EffectiveR : 1e9;
			if (IA != INDEX_NONE) A[IA][IA] += G;
			if (IB != INDEX_NONE) A[IB][IB] += G;
			if (IA != INDEX_NONE && IB != INDEX_NONE)
			{
				A[IA][IB] -= G;
				A[IB][IA] -= G;
			}
		}
	}

	TArray<double> X;
	if (!SolveLinearSystem(A, B, X))
	{
		Solution.Error = TEXT("singular matrix: check topology and GND node");
		return Solution;
	}

	auto NodeVoltage = [&X, &Nodes](const FString& Name) -> double
	{
		if (Name == TEXT("GND")) return 0.0;
		const int32 Idx = Nodes.Find(Name);
		return Idx != INDEX_NONE ? X[Idx] : 0.0;
	};

	Solution.CurrentsAmp.SetNumZeroed(Elements.Num());
	Solution.VoltageDropsVolt.SetNumZeroed(Elements.Num());
	for (int32 I = 0; I < Elements.Num(); ++I)
	{
		const FGwsCircuitElement& E = Elements[I];
		const double VA = NodeVoltage(E.NodeA);
		const double VB = NodeVoltage(E.NodeB);
		Solution.VoltageDropsVolt[I] = VA - VB;
		if (!FMath::IsNearlyZero(E.EmfVolt))
		{
			const int32 K = SourceUnknownIndex[I];
			Solution.CurrentsAmp[I] = X[K];
		}
		else
		{
			const double R = EffectiveResistance(E);
			Solution.CurrentsAmp[I] = (VA - VB) / R;
		}
		Solution.TotalPowerWatt += FMath::Abs(Solution.CurrentsAmp[I] * Solution.VoltageDropsVolt[I]);
	}
	return Solution;
}

FGwsCircuitElement GwsCircuitTopology::SeriesEquivalent(const TArray<FGwsCircuitElement>& Resistors, const FString& NodeA, const FString& NodeB)
{
	FGwsCircuitElement Result;
	Result.Id = TEXT("series-equivalent");
	Result.NodeA = NodeA;
	Result.NodeB = NodeB;
	for (const FGwsCircuitElement& R : Resistors)
	{
		Result.ResistanceOhm += R.ResistanceOhm;
	}
	return Result;
}

FGwsCircuitElement GwsCircuitTopology::ParallelEquivalent(const TArray<FGwsCircuitElement>& Resistors, const FString& NodeA, const FString& NodeB)
{
	FGwsCircuitElement Result;
	Result.Id = TEXT("parallel-equivalent");
	Result.NodeA = NodeA;
	Result.NodeB = NodeB;
	double Conductance = 0.0;
	for (const FGwsCircuitElement& R : Resistors)
	{
		if (R.ResistanceOhm > 1e-9)
		{
			Conductance += 1.0 / R.ResistanceOhm;
		}
	}
	Result.ResistanceOhm = Conductance > 0.0 ? 1.0 / Conductance : 0.0;
	return Result;
}

FGwsCircuitElement GwsCircuitTopology::MakeSlider(const FString& Id, const FString& NodeA, const FString& NodeB, double TotalResistanceOhm, double Fraction)
{
	FGwsCircuitElement E;
	E.Id = Id; E.NodeA = NodeA; E.NodeB = NodeB;
	E.ResistanceOhm = TotalResistanceOhm;
	E.SliderFraction = FMath::Clamp(Fraction, 0.0, 1.0);
	E.Kind = EGwsCircuitElementKind::Slider;
	return E;
}

FGwsCircuitElement GwsCircuitTopology::MakeResistanceBox(const FString& Id, const FString& NodeA, const FString& NodeB, double ResistanceOhm)
{
	FGwsCircuitElement E;
	E.Id = Id; E.NodeA = NodeA; E.NodeB = NodeB;
	E.ResistanceOhm = ResistanceOhm;
	E.Kind = EGwsCircuitElementKind::ResistanceBox;
	return E;
}

FGwsCircuitElement GwsCircuitTopology::MakeMeter(const FString& Id, const FString& NodeA, const FString& NodeB, bool bAmmeter, bool bIdeal)
{
	FGwsCircuitElement E;
	E.Id = Id; E.NodeA = NodeA; E.NodeB = NodeB;
	E.Kind = bAmmeter ? EGwsCircuitElementKind::IdealAmmeter : EGwsCircuitElementKind::IdealVoltmeter;
	// Non-ideal meters get realistic internal resistance: ammeter 0.1Ω, voltmeter 10kΩ.
	E.ResistanceOhm = bIdeal ? (bAmmeter ? 1e-6 : 1e9) : (bAmmeter ? 0.1 : 10000.0);
	return E;
}

FString GwsCircuitTopology::DescribeConnections(const TArray<FGwsCircuitElement>& Elements)
{
	// Wire format: id|nodeA|nodeB|R|EMF|rInternal|kind|slider; one element per line.
	// kind: 0=Resistor 1=Slider 2=ResistanceBox 3=VoltageSource 4=IdealAmmeter 5=IdealVoltmeter
	TArray<FString> Lines;
	Lines.Reserve(Elements.Num());
	for (const FGwsCircuitElement& E : Elements)
	{
		Lines.Add(FString::Printf(TEXT("%s|%s|%s|%.9f|%.9f|%.9f|%d|%.6f"),
			*E.Id, *E.NodeA, *E.NodeB, E.ResistanceOhm, E.EmfVolt, E.InternalResistanceOhm,
			static_cast<int32>(E.Kind), E.SliderFraction));
	}
	return FString::Join(Lines, TEXT("\n"));
}

bool GwsCircuitTopology::ParseConnections(const FString& Description, TArray<FGwsCircuitElement>& OutElements, FString& OutError)
{
	OutElements.Reset();
	TArray<FString> Lines;
	Description.ParseIntoArrayLines(Lines);
	for (const FString& Line : Lines)
	{
		if (Line.TrimStartAndEnd().IsEmpty())
		{
			continue;
		}
		TArray<FString> Parts;
		Line.ParseIntoArray(Parts, TEXT("|"));
		if (Parts.Num() < 6 || Parts.Num() > 8)
		{
			OutError = FString::Printf(TEXT("invalid connection line: %s"), *Line);
			return false;
		}
		FGwsCircuitElement E;
		E.Id = Parts[0];
		E.NodeA = Parts[1];
		E.NodeB = Parts[2];
		E.ResistanceOhm = FCString::Atod(*Parts[3]);
		E.EmfVolt = FCString::Atod(*Parts[4]);
		E.InternalResistanceOhm = FCString::Atod(*Parts[5]);
		// Backward compatible with the original 6-field format.
		if (Parts.Num() >= 7)
		{
			const int32 KindValue = FCString::Atoi(*Parts[6]);
			E.Kind = static_cast<EGwsCircuitElementKind>(FMath::Clamp(KindValue, 0, 5));
		}
		if (Parts.Num() >= 8)
		{
			E.SliderFraction = FCString::Atod(*Parts[7]);
		}
		OutElements.Add(E);
	}
	OutError.Empty();
	return true;
}

FString GwsCircuitTopology::SolverVersion()
{
	return TEXT("GwsCircuitTopology 1.0 (MNA + Gaussian elimination)");
}
