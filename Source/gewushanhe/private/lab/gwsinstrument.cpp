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

bool GwsInstrument::ValidateConnection(const FGwsPortConnection& Connection,
	const TArray<FGwsInstrumentPort>& AvailablePorts)
{
	if (!Connection.bConnected || Connection.PortId.IsEmpty() || Connection.Polarity <= 0)
	{
		return false;   // 反接/未连接按真实后果处理，不静默通过
	}
	for (const FGwsInstrumentPort& Port : AvailablePorts)
	{
		if (Port.PortId == Connection.PortId)
		{
			return true;
		}
	}
	return false;
}

double GwsInstrument::ParseRangeStep(const FString& RangeStep)
{
	// 从 "20V" / "0.5A" / "200mV" 中提取前导数值；单位后缀仅用于校验格式。
	FString Numeric;
	for (int32 i = 0; i < RangeStep.Len(); ++i)
	{
		const TCHAR C = RangeStep[i];
		if (FChar::IsDigit(C) || C == TCHAR('.') || C == TCHAR('-') || C == TCHAR('+'))
		{
			Numeric.AppendChar(C);
		}
		else
		{
			break;
		}
	}
	if (Numeric.IsEmpty())
	{
		return 0.0;
	}
	return FCString::Atod(*Numeric);
}
