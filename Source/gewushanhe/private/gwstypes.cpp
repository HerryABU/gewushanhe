// Copyright HerryABU. All Rights Reserved.

#include "gwstypes.h"

namespace GwsTypes
{
	static bool Matches(const FString& Slug, const TCHAR* Expected)
	{
		return Slug.Equals(Expected, ESearchCase::IgnoreCase);
	}

	FString ToSlug(EGwsWorldType Type)
	{
		switch (Type)
		{
		case EGwsWorldType::Outer: return TEXT("outer");
		case EGwsWorldType::Lower: return TEXT("lower");
		case EGwsWorldType::Middle: return TEXT("middle");
		case EGwsWorldType::Upper: return TEXT("upper");
		case EGwsWorldType::Meta: return TEXT("meta");
		default: return TEXT("unknown");
		}
	}

	FString ToSlug(EGwsDoorKind Kind)
	{
		switch (Kind)
		{
		case EGwsDoorKind::Entry: return TEXT("entry");
		case EGwsDoorKind::ShanheScroll: return TEXT("shanhe-scroll");
		case EGwsDoorKind::Gate: return TEXT("gate");
		case EGwsDoorKind::CityGate: return TEXT("city-gate");
		case EGwsDoorKind::Portal: return TEXT("portal");
		case EGwsDoorKind::Anchor: return TEXT("anchor");
		case EGwsDoorKind::ScrollGate: return TEXT("scroll-gate");
		case EGwsDoorKind::LowerWorldGate: return TEXT("lower-world-gate");
		case EGwsDoorKind::InnerWorldGate: return TEXT("inner-world-gate");
		default: return TEXT("unknown");
		}
	}

	FString ToSlug(EGwsCardCode Code)
	{
		switch (Code)
		{
		case EGwsCardCode::NI: return TEXT("NI");
		case EGwsCardCode::NO: return TEXT("NO");
		case EGwsCardCode::AS: return TEXT("AS");
		case EGwsCardCode::MB: return TEXT("MB");
		default: return TEXT("unknown");
		}
	}

	FString ToSlug(EGwsGeoProfile Profile)
	{
		switch (Profile)
		{
		case EGwsGeoProfile::None: return TEXT("none");
		case EGwsGeoProfile::Earth: return TEXT("earth");
		case EGwsGeoProfile::Fictional: return TEXT("fictional");
		default: return TEXT("unknown");
		}
	}

	bool ParseWorldType(const FString& Slug, EGwsWorldType& OutType)
	{
		if (Matches(Slug, TEXT("outer"))) { OutType = EGwsWorldType::Outer; return true; }
		if (Matches(Slug, TEXT("lower"))) { OutType = EGwsWorldType::Lower; return true; }
		if (Matches(Slug, TEXT("middle"))) { OutType = EGwsWorldType::Middle; return true; }
		if (Matches(Slug, TEXT("upper"))) { OutType = EGwsWorldType::Upper; return true; }
		if (Matches(Slug, TEXT("meta"))) { OutType = EGwsWorldType::Meta; return true; }
		return false;
	}

	bool ParseDoorKind(const FString& Slug, EGwsDoorKind& OutKind)
	{
		if (Matches(Slug, TEXT("entry"))) { OutKind = EGwsDoorKind::Entry; return true; }
		if (Matches(Slug, TEXT("shanhe-scroll"))) { OutKind = EGwsDoorKind::ShanheScroll; return true; }
		if (Matches(Slug, TEXT("gate"))) { OutKind = EGwsDoorKind::Gate; return true; }
		if (Matches(Slug, TEXT("city-gate"))) { OutKind = EGwsDoorKind::CityGate; return true; }
		if (Matches(Slug, TEXT("portal"))) { OutKind = EGwsDoorKind::Portal; return true; }
		if (Matches(Slug, TEXT("anchor"))) { OutKind = EGwsDoorKind::Anchor; return true; }
		if (Matches(Slug, TEXT("scroll-gate"))) { OutKind = EGwsDoorKind::ScrollGate; return true; }
		if (Matches(Slug, TEXT("lower-world-gate"))) { OutKind = EGwsDoorKind::LowerWorldGate; return true; }
		if (Matches(Slug, TEXT("inner-world-gate"))) { OutKind = EGwsDoorKind::InnerWorldGate; return true; }
		return false;
	}

	bool ParseCardCode(const FString& Slug, EGwsCardCode& OutCode)
	{
		if (Matches(Slug, TEXT("NI"))) { OutCode = EGwsCardCode::NI; return true; }
		if (Matches(Slug, TEXT("NO"))) { OutCode = EGwsCardCode::NO; return true; }
		if (Matches(Slug, TEXT("AS"))) { OutCode = EGwsCardCode::AS; return true; }
		if (Matches(Slug, TEXT("MB"))) { OutCode = EGwsCardCode::MB; return true; }
		return false;
	}

	bool ParseGeoProfile(const FString& Slug, EGwsGeoProfile& OutProfile)
	{
		if (Matches(Slug, TEXT("none"))) { OutProfile = EGwsGeoProfile::None; return true; }
		if (Matches(Slug, TEXT("earth"))) { OutProfile = EGwsGeoProfile::Earth; return true; }
		if (Matches(Slug, TEXT("fictional"))) { OutProfile = EGwsGeoProfile::Fictional; return true; }
		return false;
	}
}
