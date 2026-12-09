// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include "CoreMinimal.h"
#include "gwscelestialtypes.generated.h"

UENUM(BlueprintType)
enum class EGwsEclipseKind : uint8
{
	None,
	SolarPartial,
	SolarTotal,
	SolarAnnular,
	LunarPartial,
	LunarTotal,
	LunarPenumbral
};

/** 月球轨道（白道）状态，全部为右手黄道系量。 */
USTRUCT(BlueprintType)
struct FGwsLunarOrbitState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) double JulianDay = 0.0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) double EclipticLongitudeDeg = 0.0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) double EclipticLatitudeDeg = 0.0;
	/** 白道升交点黄经；约 18.6 年退行一周。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) double AscendingNodeDeg = 0.0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) double InclinationDeg = 5.145;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) double DistanceKm = 384400.0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector RightHandedDirection = FVector::ZeroVector;
	/** 白道极（右手黄道系单位矢量）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector RightHandedPole = FVector::ZeroVector;
};

/** 日月食状态。Magnitude 为食分，Obscuration 为遮掩比例。 */
USTRUCT(BlueprintType)
struct FGwsEclipseState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) double JulianDay = 0.0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) EGwsEclipseKind Kind = EGwsEclipseKind::None;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) double SeparationDeg = 0.0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) double Magnitude = 0.0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) double Obscuration = 0.0;
};

/** 圆型限制性三体问题的拉格朗日点（质心为原点，主星在 -μ，副星在 1-μ，单位：km）。 */
USTRUCT(BlueprintType)
struct FGwsLagrangeState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) double MassRatio = 0.0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) double SeparationKm = 0.0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FVector> PositionsKm;
};

/** 行星的日心黄道位置（AU，右手系）。 */
USTRUCT(BlueprintType)
struct FGwsPlanetPosition
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Name;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector RightHandedAu = FVector::ZeroVector;
};
