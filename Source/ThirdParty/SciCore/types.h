// Copyright HerryABU. All Rights Reserved.

#pragma once

#include "core_types.h"

#include <string>
#include <vector>
#include <map>
#include <cstdint>
#include <cmath>

enum class EWorldType : uint8_t
{
	Outer,
	Lower,
	Middle,
	Upper,
	Meta
};

enum class EGeoProfile : uint8_t
{
	None,
	Earth,
	Fictional
};

enum class EDoorKind : uint8_t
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

enum class ECardCode : uint8_t
{
	NI,
	NO,
	AS,
	MB
};

enum class ETransformVisibility : uint8_t
{
	InvisibleToOthers,
	VisibleToOthers
};

enum class EContinent : uint8_t
{
	Asia,
	Europe,
	Africa,
	NorthAmerica,
	SouthAmerica,
	Oceania,
	Antarctica
};

struct FTimeAnchor
{

	double InitialJulianDay = 2460000.5;

	double UtcOffsetHours = 0.0;

	bool bFollowRealTime = false;

	float TimeScale = 1.0f;
};

struct FWorldDescriptor
{

	std::string WorldId = std::string();

	std::string DisplayNameKey;

	EWorldType WorldType = EWorldType::Lower;

	std::string PackagePath;

	EGeoProfile GeoProfile = EGeoProfile::Earth;

	FTimeAnchor TimeAnchor;

	bool bEnabled = true;
};

struct FDoorSpec
{

	std::string DoorId = std::string();

	EDoorKind Kind = EDoorKind::Portal;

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

struct FCardSpec
{

	std::string CardId = std::string();

	std::string AnimalSlug;

	std::vector<ECardCode> SupportedCodes;
};

struct FTransitionData
{

	std::string Reason = "door";

	double JulianDayAtSwitch = 0.0;

	std::string ActiveCardId = std::string();
};

namespace Types
{
	std::string ToSlug(EWorldType Type);
	std::string ToSlug(EDoorKind Kind);
	std::string ToSlug(ECardCode Code);
	std::string ToSlug(EGeoProfile Profile);

	bool ParseWorldType(const std::string& Slug, EWorldType& OutType);
	bool ParseDoorKind(const std::string& Slug, EDoorKind& OutKind);
	bool ParseCardCode(const std::string& Slug, ECardCode& OutCode);
	bool ParseGeoProfile(const std::string& Slug, EGeoProfile& OutProfile);
}
