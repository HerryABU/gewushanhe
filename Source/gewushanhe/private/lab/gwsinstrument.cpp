// Copyright HerryABU. All Rights Reserved.

#include "lab/gwsinstrument.h"

FGwsMeasurement GwsInstrument::Quantize(double TrueValue, const FGwsInstrumentSpec& Spec)
{
	FGwsMeasurement Result;
	Result.TrueValue = TrueValue;
	Result.Unit = Spec.Unit;
	Result.bOutOfRange = TrueValue < Spec.MinRange || TrueValue > Spec.MaxRange;

	const int32 Digits = FMath::Clamp(Spec.DisplayDigits, 1, 8);
	const double Range = FMath::Max(Spec.MaxRange - Spec.MinRange, KINDA_SMALL_NUMBER);
	const double Step = Range / FMath::Pow(10.0, static_cast<double>(Digits));
	const double Clamped = FMath::Clamp(TrueValue, Spec.MinRange, Spec.MaxRange);
	Result.DisplayValue = FMath::RoundToDouble(Clamped / Step) * Step;
	Result.QuantizationError = Result.DisplayValue - TrueValue;
	return Result;
}

double GwsInstrument::SourceTerminalVoltage(double EmfVolt, double CurrentAmp, double InternalResistanceOhm)
{
	return EmfVolt - CurrentAmp * InternalResistanceOhm;
}

double GwsInstrument::AnalogNeedleAngleDeg(double Value, const FGwsInstrumentSpec& Spec, double NeedleSweepDeg)
{
	const double Range = FMath::Max(Spec.MaxRange - Spec.MinRange, KINDA_SMALL_NUMBER);
	const double Clamped = FMath::Clamp(Value, Spec.MinRange, Spec.MaxRange);
	const double Fraction = (Clamped - Spec.MinRange) / Range;
	return -NeedleSweepDeg * 0.5 + Fraction * NeedleSweepDeg;
}

FString GwsInstrument::DigitalDisplayText(double Value, const FGwsInstrumentSpec& Spec)
{
	const FGwsMeasurement M = Quantize(Value, Spec);
	const int32 Digits = FMath::Clamp(Spec.DisplayDigits, 1, 8);
	return FString::Printf(TEXT("%.*f %s%s"), Digits, M.DisplayValue, *Spec.Unit,
		M.bOutOfRange ? TEXT(" (OVER)") : TEXT(""));
}

FGwsMeasurement GwsInstrument::AmmeterReading(double CurrentAmp, const FGwsInstrumentSpec& Spec)
{
	FGwsMeasurement Result = Quantize(CurrentAmp, Spec);
	if (Result.Unit.IsEmpty())
	{
		Result.Unit = TEXT("A");
	}
	return Result;
}

FGwsMeasurement GwsInstrument::VoltmeterReading(double VoltageVolt, const FGwsInstrumentSpec& Spec)
{
	FGwsMeasurement Result = Quantize(VoltageVolt, Spec);
	if (Result.Unit.IsEmpty())
	{
		Result.Unit = TEXT("V");
	}
	return Result;
}
