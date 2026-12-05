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
