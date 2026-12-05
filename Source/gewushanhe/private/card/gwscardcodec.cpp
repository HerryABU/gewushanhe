// Copyright HerryABU. All Rights Reserved.

#include "card/gwscardcodec.h"

namespace GwsCardCodec
{
	bool ParseCode(const FString& Text, EGwsCardCode& OutCode)
	{
		return GwsTypes::ParseCardCode(Text.TrimStartAndEnd(), OutCode);
	}

	FString ToString(EGwsCardCode Code)
	{
		return GwsTypes::ToSlug(Code);
	}

	EGwsTransformVisibility GetVisibility(EGwsCardCode Code)
	{
		return Code == EGwsCardCode::NI
			? EGwsTransformVisibility::InvisibleToOthers
			: EGwsTransformVisibility::VisibleToOthers;
	}

	bool IsFeatureOnly(EGwsCardCode Code)
	{
		return Code == EGwsCardCode::NI || Code == EGwsCardCode::NO;
	}

	bool IsPartialFullTransform(EGwsCardCode Code)
	{
		return Code == EGwsCardCode::MB;
	}

	bool ValidateSpec(const FGwsCardSpec& Spec, FString& OutError)
	{
		if (Spec.CardId.IsNone())
		{
			OutError = TEXT("card_id is required");
			return false;
		}
		if (Spec.AnimalSlug.IsEmpty())
		{
			OutError = TEXT("animal_slug is required");
			return false;
		}
		if (Spec.SupportedCodes.Num() == 0)
		{
			OutError = TEXT("at least one supported code is required");
			return false;
		}
		for (EGwsCardCode Code : Spec.SupportedCodes)
		{
			const int32 Value = static_cast<int32>(Code);
			if (Value < static_cast<int32>(EGwsCardCode::NI) || Value > static_cast<int32>(EGwsCardCode::MB))
			{
				OutError = FString::Printf(TEXT("unsupported card code value %d"), Value);
				return false;
			}
		}
		OutError.Empty();
		return true;
	}
}
