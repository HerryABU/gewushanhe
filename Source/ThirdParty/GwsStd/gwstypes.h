// Copyright HerryABU. All Rights Reserved.

#pragma once

#include "gwsstdtypes.h"

#include <string>
#include <vector>
#include <map>
#include <cstdint>
#include <cmath>

enum class EGwsWorldType : uint8_t
{
	Outer,
	Lower,
	Middle,
	Upper,
	Meta
};

enum class EGwsGeoProfile : uint8_t
{
	None,
	Earth,
	Fictional
};

enum class EGwsDoorKind : uint8_t
{
	Entry,
	ShanheScroll,
	Gate,
	CityGate,
	Portal,
	Anchor,

	/** Three distinct portal families: scroll = outer<->inner, lower-world gate = shanhe-scroll landing, inner gate = between inner worlds. */
	ScrollGate,
	LowerWorldGate,
	InnerWorldGate
};

enum class EGwsCardCode : uint8_t
{
	NI,
	NO,
	AS,
	MB
};

enum class EGwsTransformVisibility : uint8_t
{
	InvisibleToOthers,
	VisibleToOthers
};

enum class EGwsContinent : uint8_t
{
	Asia,
	Europe,
	Africa,
	NorthAmerica,
	SouthAmerica,
	Oceania,
	Antarctica
};

struct FGwsTimeAnchor
{

	double InitialJulianDay = 2460000.5;

	double UtcOffsetHours = 0.0;

	bool bFollowRealTime = false;

	float TimeScale = 1.0f;
};

struct FGwsWorldDescriptor
{

	std::string WorldId = std::string();

	std::string DisplayNameKey;

	EGwsWorldType WorldType = EGwsWorldType::Lower;

	std::string PackagePath;

	EGwsGeoProfile GeoProfile = EGwsGeoProfile::Earth;

	FGwsTimeAnchor TimeAnchor;

	bool bEnabled = true;
};

struct FGwsDoorSpec
{

	std::string DoorId = std::string();

	EGwsDoorKind Kind = EGwsDoorKind::Portal;

	std::string SourceWorldId = std::string();

	std::string TargetWorldId = std::string();

	std::string TargetDoorId = std::string();

	std::string Continent;

	std::string RegionSlug;

	std::string ZoneSlug;

	std::string DisplayNameKey;

	bool bBidirectional = true;

	std::string UnlockConditionKey;
};

struct FGwsCardSpec
{

	std::string CardId = std::string();

	std::string AnimalSlug;

	std::vector<EGwsCardCode> SupportedCodes;
};

struct FGwsTransitionData
{

	std::string Reason = "door";

	double JulianDayAtSwitch = 0.0;

	std::string ActiveCardId = std::string();
};

namespace GwsTypes
{
	std::string ToSlug(EGwsWorldType Type);
	std::string ToSlug(EGwsDoorKind Kind);
	std::string ToSlug(EGwsCardCode Code);
	std::string ToSlug(EGwsGeoProfile Profile);

	bool ParseWorldType(const std::string& Slug, EGwsWorldType& OutType);
	bool ParseDoorKind(const std::string& Slug, EGwsDoorKind& OutKind);
	bool ParseCardCode(const std::string& Slug, EGwsCardCode& OutCode);
	bool ParseGeoProfile(const std::string& Slug, EGwsGeoProfile& OutProfile);
}
