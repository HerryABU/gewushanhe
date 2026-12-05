// Copyright HerryABU. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "gwslabtypes.h"

namespace GwsInstrument
{
	/** Applies range limits and display quantization to a true value. */
	GEWUSHANHE_API FGwsMeasurement Quantize(double TrueValue, const FGwsInstrumentSpec& Spec);

	/** U = E - I*r for a real voltage source; set InternalResistanceOhm to zero for an ideal source. */
	GEWUSHANHE_API double SourceTerminalVoltage(double EmfVolt, double CurrentAmp, double InternalResistanceOhm);
}
