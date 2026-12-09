// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include "CoreMinimal.h"
#include "gwslabtypes.h"

namespace GwsInstrument
{
	/** Applies range limits and display quantization to a true value. */
	GEWUSHANHE_API FGwsMeasurement Quantize(double TrueValue, const FGwsInstrumentSpec& Spec);

	/** U = E - I*r for a real voltage source; set InternalResistanceOhm to zero for an ideal source. */
	GEWUSHANHE_API double SourceTerminalVoltage(double EmfVolt, double CurrentAmp, double InternalResistanceOhm);

	/**
	 * 指针式仪表：把测量值转换为表盘指针角度（度）。
	 * 零位在 -NeedleSweepDeg/2，满量程在 +NeedleSweepDeg/2，中值为 0。
	 */
	GEWUSHANHE_API double AnalogNeedleAngleDeg(double Value, const FGwsInstrumentSpec& Spec, double NeedleSweepDeg = 90.0);

	/** 数字式仪表：按 DisplayDigits 量化并显示，返回格式化文本（含单位）。 */
	GEWUSHANHE_API FString DigitalDisplayText(double Value, const FGwsInstrumentSpec& Spec);

	/** 电流表：把拓扑求解的支路电流转成显示值（含量程与精度）。 */
	GEWUSHANHE_API FGwsMeasurement AmmeterReading(double CurrentAmp, const FGwsInstrumentSpec& Spec);

	/** 电压表：把节点电压差转成显示值（含量程与精度）。 */
	GEWUSHANHE_API FGwsMeasurement VoltmeterReading(double VoltageVolt, const FGwsInstrumentSpec& Spec);

	/** 仪表类型：用于 UI 选择指针式或数字式。 */
	enum class EGwsInstrumentKind : uint8 { AnalogNeedle, Digital };

	/** 12.6.2: 校验接线是否只连到真实端子；反接（Polarity<0）返回 false 供 UI 提示。 */
	GEWUSHANHE_API bool ValidateConnection(const FGwsPortConnection& Connection,
		const TArray<FGwsInstrumentPort>& AvailablePorts);

	/** 由铭牌档位字符串（如 "20V" / "0.5A"）解析量程上限，失败返回 0。 */
	GEWUSHANHE_API double ParseRangeStep(const FString& RangeStep);
}
