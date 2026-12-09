// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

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

/** Kinds of two-terminal circuit elements the topology solver understands. */
UENUM(BlueprintType)
enum class EGwsCircuitElementKind : uint8
{
	Resistor,          // fixed resistor
	Slider,            // sliding rheostat: ResistanceOhm * SliderFraction
	ResistanceBox,     // decade box: set ResistanceOhm directly
	VoltageSource,     // EMF with optional internal resistance
	IdealAmmeter,      // zero resistance, measures current
	IdealVoltmeter     // infinite resistance, measures voltage
};

/** A two-terminal circuit element for topology solving. */
USTRUCT(BlueprintType)
struct FGwsCircuitElement
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Id;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString NodeA;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString NodeB;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) double ResistanceOhm = 1.0;
	/** Ideal voltage source EMF in volts; 0 means a passive resistor. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) double EmfVolt = 0.0;
	/** Internal resistance of a source, in ohms. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) double InternalResistanceOhm = 0.0;
	/** Element kind; defaults to Resistor for backward compatibility. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) EGwsCircuitElementKind Kind = EGwsCircuitElementKind::Resistor;
	/** Sliding rheostat position 0..1: effective R = ResistanceOhm * this. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) double SliderFraction = 1.0;
};

/** 12.6.2: a physical binding post on an instrument; colors follow international code. */
UENUM(BlueprintType)
enum class EGwsTerminalColor : uint8
{
	Red,            // positive
	Black,          // negative / common
	YellowGreen     // earth
};

/** 12.6.2: one real terminal that a wire can attach to. */
USTRUCT(BlueprintType)
struct FGwsInstrumentPort
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString PortId;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) EGwsTerminalColor Color = EGwsTerminalColor::Black;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bIsEarth = false;
};

/** 12.6.2: a wire connecting two real terminals; reversed polarity has real consequences. */
USTRUCT(BlueprintType)
struct FGwsPortConnection
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString PortId;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString WireId;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Polarity = 1;   // +1 normal, -1 reversed
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bConnected = false;
};

/** 7.A.5: instrument nameplate data (shown on the 3D model / UI). */
USTRUCT(BlueprintType)
struct FGwsApparatusNameplate
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Model;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FString> RangeSteps;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString AccuracyClass;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FGwsInstrumentPort> Ports;
};

/** Solved branch currents keyed by element Id (same order as input elements). */
USTRUCT(BlueprintType)
struct FGwsCircuitSolution
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FString> ElementIds;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<double> CurrentsAmp;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<double> VoltageDropsVolt;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) double TotalPowerWatt = 0.0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Error;
};
