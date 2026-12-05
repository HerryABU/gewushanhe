// Copyright HerryABU. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "gwstypes.h"

namespace GwsCardCodec
{
	GEWUSHANHE_API bool ParseCode(const FString& Text, EGwsCardCode& OutCode);
	GEWUSHANHE_API FString ToString(EGwsCardCode Code);

	// NI is invisible to other observers; NO / AS / MB are visible by default.
	GEWUSHANHE_API EGwsTransformVisibility GetVisibility(EGwsCardCode Code);

	// Feature-only transforms keep the base body and change characteristic parts.
	GEWUSHANHE_API bool IsFeatureOnly(EGwsCardCode Code);

	// MB is a partial full transform between NO and AS.
	GEWUSHANHE_API bool IsPartialFullTransform(EGwsCardCode Code);

	GEWUSHANHE_API bool ValidateSpec(const FGwsCardSpec& Spec, FString& OutError);
}
