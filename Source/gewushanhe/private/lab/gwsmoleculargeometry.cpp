// Copyright HerryABU. All Rights Reserved.

#include "lab/gwsmoleculargeometry.h"

namespace
{
	// Ideal electron-pair directions (electron geometry), in UE left-handed coords.
	TArray<FVector> ElectronDirections(int32 TotalPairs)
	{
		TArray<FVector> D;
		switch (TotalPairs)
		{
		case 2: // linear
			D.Add(FVector(1, 0, 0)); D.Add(FVector(-1, 0, 0));
			break;
		case 3: // trigonal planar
			for (int32 I = 0; I < 3; ++I)
			{
				const double A = 2.0 * PI * I / 3.0;
				D.Add(FVector(FMath::Cos(A), FMath::Sin(A), 0));
			}
			break;
		case 4: // tetrahedral (normalised cube diagonals)
			D.Add(FVector(1, 1, 1).GetSafeNormal());
			D.Add(FVector(1, -1, -1).GetSafeNormal());
			D.Add(FVector(-1, 1, -1).GetSafeNormal());
			D.Add(FVector(-1, -1, 1).GetSafeNormal());
			break;
		case 5: // trigonal bipyramidal
			D.Add(FVector(0, 0, 1)); D.Add(FVector(0, 0, -1));
			for (int32 I = 0; I < 3; ++I)
			{
				const double A = 2.0 * PI * I / 3.0;
				D.Add(FVector(FMath::Cos(A), FMath::Sin(A), 0));
			}
			break;
		case 6: // octahedral
			D.Add(FVector(1, 0, 0)); D.Add(FVector(-1, 0, 0));
			D.Add(FVector(0, 1, 0)); D.Add(FVector(0, -1, 0));
			D.Add(FVector(0, 0, 1)); D.Add(FVector(0, 0, -1));
			break;
		default:
			D.Add(FVector(1, 0, 0));
			break;
		}
		return D;
	}

	// Lone pairs occupy equatorial positions first (less repulsion) in AX5,
	// and choose maximally separated positions otherwise.
	TArray<int32> LonePairSlots(int32 TotalPairs, int32 LonePairs)
	{
		TArray<int32> Slots;
		if (TotalPairs == 5)
		{
			// indices 2,3,4 are equatorial
			for (int32 I = 2; I < 5 && Slots.Num() < LonePairs; ++I) Slots.Add(I);
		}
		else if (TotalPairs == 6)
		{
			// opposite positions first
			const int32 Order[] = {0, 1, 2, 3, 4, 5};
			for (int32 I = 0; I < 6 && Slots.Num() < LonePairs; ++I) Slots.Add(Order[I]);
		}
		else
		{
			for (int32 I = 0; I < TotalPairs && Slots.Num() < LonePairs; ++I) Slots.Add(I);
		}
		return Slots;
	}
}

GwsMolecularGeometry::FGwsGeometryResult GwsMolecularGeometry::Predict(int32 BondPairs, int32 LonePairs)
{
	FGwsGeometryResult R;
	R.BondPairs = BondPairs;
	R.LonePairs = LonePairs;
	const int32 Total = FMath::Max(2, BondPairs + LonePairs);

	if (BondPairs == 2 && LonePairs == 0)
	{
		R.Geometry = EGwsGeometry::Linear; R.Label = TEXT("AX2"); R.IdealBondAngleDeg = 180.0;
	}
	else if (BondPairs == 3 && LonePairs == 0)
	{
		R.Geometry = EGwsGeometry::TrigonalPlanar; R.Label = TEXT("AX3"); R.IdealBondAngleDeg = 120.0;
	}
	else if (BondPairs == 2 && LonePairs == 1)
	{
		R.Geometry = EGwsGeometry::Bent; R.Label = TEXT("AX2E"); R.IdealBondAngleDeg = 119.0;
	}
	else if (BondPairs == 4 && LonePairs == 0)
	{
		R.Geometry = EGwsGeometry::Tetrahedral; R.Label = TEXT("AX4"); R.IdealBondAngleDeg = 109.47;
	}
	else if (BondPairs == 3 && LonePairs == 1)
	{
		R.Geometry = EGwsGeometry::TrigonalPyramidal; R.Label = TEXT("AX3E"); R.IdealBondAngleDeg = 107.0;
	}
	else if (BondPairs == 2 && LonePairs == 2)
	{
		R.Geometry = EGwsGeometry::AngularBent2E; R.Label = TEXT("AX2E2"); R.IdealBondAngleDeg = 104.5;
	}
	else if (BondPairs == 5 && LonePairs == 0)
	{
		R.Geometry = EGwsGeometry::TrigonalBipyramidal; R.Label = TEXT("AX5"); R.IdealBondAngleDeg = 120.0;
	}
	else if (BondPairs == 6 && LonePairs == 0)
	{
		R.Geometry = EGwsGeometry::Octahedral; R.Label = TEXT("AX6"); R.IdealBondAngleDeg = 90.0;
	}
	else
	{
		R.Label = FString::Printf(TEXT("AX%dE%d"), BondPairs, LonePairs);
	}

	const TArray<FVector> All = ElectronDirections(Total);
	const TArray<int32> LoneSlots = LonePairSlots(Total, LonePairs);
	for (int32 I = 0; I < All.Num(); ++I)
	{
		if (LoneSlots.Contains(I)) R.LonePairDirections.Add(All[I]);
		else R.BondDirections.Add(All[I]);
	}
	return R;
}

int32 GwsMolecularGeometry::LonePairCount(int32 CenterValenceElectrons, int32 BondCount, int32 FormalCharge)
{
	const int32 Remaining = CenterValenceElectrons - BondCount - FormalCharge;
	return FMath::Max(0, Remaining / 2);
}

void GwsMolecularGeometry::StickModel(const FGwsGeometryResult& Geometry, float BondLength,
	TArray<FVector>& OutAtomPositions, TArray<FVector2D>& OutBonds)
{
	OutAtomPositions.Reset();
	OutBonds.Reset();
	OutAtomPositions.Add(FVector::ZeroVector); // central atom
	for (int32 I = 0; I < Geometry.BondDirections.Num(); ++I)
	{
		OutAtomPositions.Add(Geometry.BondDirections[I] * BondLength);
		OutBonds.Add(FVector2D(0, I + 1));
	}
}

TArray<float> GwsMolecularGeometry::SpaceFillingRadii(const FGwsGeometryResult& Geometry, float BaseRadius)
{
	TArray<float> R;
	R.Add(BaseRadius * 1.2f); // central slightly larger
	for (int32 I = 0; I < Geometry.BondDirections.Num(); ++I)
	{
		R.Add(BaseRadius);
	}
	return R;
}

FString GwsMolecularGeometry::SolverVersion()
{
	return TEXT("GwsMolecularGeometry 1.0 (VSEPR, GwsFrame left-handed coordinates)");
}
