// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include "core_types.h"

#include <string>
#include <vector>
#include <map>
#include <cstdint>
#include <cmath>

enum class ESimMode : uint8_t
{
	Realtime,
	SolvedAdvance,
	Recorded
};

/** Display value + true value + quantization error, required by 7.A.5 / 12.6.2. */

struct FMeasurement
{ double DisplayValue = 0.0; double TrueValue = 0.0; double QuantizationError = 0.0; std::string Unit; bool bOutOfRange = false;
};

struct FInstrumentSpec
{ double MinRange = 0.0; double MaxRange = 20.0; double AccuracyClassPercent = 0.5; int32_t DisplayDigits = 3; std::string Unit = "V";
};

/** Deterministic experiment parameters. Every non-default value must be declared by the experiment data asset. */

struct FLabParameters
{ double GravityMps2 = 9.80665; double SourceEmfVolt = 5.0; double InternalResistanceOhm = 1.0; double LoadResistanceOhm = 9.0; double CapacitanceFarad = 0.001; double PendulumLengthM = 1.0; double FixedStepSeconds = 1.0 / 240.0; double DurationSeconds = 2.0; ESimMode SimMode = ESimMode::Realtime;
};

struct FLabResult
{ std::string SolverVersion; std::vector<double> Samples; double FinalValue = 0.0; double EnergyError = 0.0; double ComputeTimeMs = 0.0;
};

/** Kinds of two-terminal circuit elements the topology solver understands. */

enum class ECircuitElementKind : uint8_t
{
	Resistor,          // fixed resistor
	Slider,            // sliding rheostat: ResistanceOhm * SliderFraction
	ResistanceBox,     // decade box: set ResistanceOhm directly
	VoltageSource,     // EMF with optional internal resistance
	IdealAmmeter,      // zero resistance, measures current
	IdealVoltmeter     // infinite resistance, measures voltage
};

/** A two-terminal circuit element for topology solving. */

struct FCircuitElement
{ std::string Id; std::string NodeA; std::string NodeB; double ResistanceOhm = 1.0;
	/** Ideal voltage source EMF in volts; 0 means a passive resistor. */ double EmfVolt = 0.0;
	/** Internal resistance of a source, in ohms. */ double InternalResistanceOhm = 0.0;
	/** Element kind; defaults to Resistor for backward compatibility. */ ECircuitElementKind Kind = ECircuitElementKind::Resistor;
	/** Sliding rheostat position 0..1: effective R = ResistanceOhm * this. */ double SliderFraction = 1.0;
};

/** 12.6.2: a physical binding post on an instrument; colors follow international code. */

enum class ETerminalColor : uint8_t
{
	Red,            // positive
	Black,          // negative / common
	YellowGreen     // earth
};

/** 12.6.2: one real terminal that a wire can attach to. */

struct FInstrumentPort
{ std::string PortId; ETerminalColor Color = ETerminalColor::Black; bool bIsEarth = false;
};

/** 12.6.2: a wire connecting two real terminals; reversed polarity has real consequences. */

struct FPortConnection
{ std::string PortId; std::string WireId; int32_t Polarity = 1;   // +1 normal, -1 reversed bool bConnected = false;
};

/** 7.A.5: instrument nameplate data (shown on the 3D model / UI). */

struct FApparatusNameplate
{ std::string Model; std::vector<std::string> RangeSteps; std::string AccuracyClass; std::vector<FInstrumentPort> Ports;
};

/** Solved branch currents keyed by element Id (same order as input elements). */

struct FCircuitSolution
{ std::vector<std::string> ElementIds; std::vector<double> CurrentsAmp; std::vector<double> VoltageDropsVolt; double TotalPowerWatt = 0.0; std::string Error;
};
