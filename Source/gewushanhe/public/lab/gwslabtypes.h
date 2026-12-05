// Copyright HerryABU. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "gwslabtypes.generated.h"

UENUM(BlueprintType)
enum class EGwsSimMode : uint8
{
	Realtime,
	SolvedAdvance,
	Recorded
};

/** Display value + true value + quantization error, required by 7.A.5 / 12.6.2. */
USTRUCT(BlueprintType)
struct FGwsMeasurement
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) double DisplayValue = 0.0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) double TrueValue = 0.0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) double QuantizationError = 0.0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Unit;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bOutOfRange = false;
};

USTRUCT(BlueprintType)
struct FGwsInstrumentSpec
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) double MinRange = 0.0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) double MaxRange = 20.0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) double AccuracyClassPercent = 0.5;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 DisplayDigits = 3;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Unit = TEXT("V");
};

/** Deterministic experiment parameters. Every non-default value must be declared by the experiment data asset. */
USTRUCT(BlueprintType)
struct FGwsLabParameters
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) double GravityMps2 = 9.80665;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) double SourceEmfVolt = 5.0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) double InternalResistanceOhm = 1.0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) double LoadResistanceOhm = 9.0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) double CapacitanceFarad = 0.001;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) double PendulumLengthM = 1.0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) double FixedStepSeconds = 1.0 / 240.0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) double DurationSeconds = 2.0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) EGwsSimMode SimMode = EGwsSimMode::Realtime;
};

USTRUCT(BlueprintType)
struct FGwsLabResult
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString SolverVersion;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<double> Samples;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) double FinalValue = 0.0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) double EnergyError = 0.0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) double ComputeTimeMs = 0.0;
};
