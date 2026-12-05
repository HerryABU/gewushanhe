// Copyright HerryABU. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "gwstypes.generated.h"

UENUM(BlueprintType)
enum class EGwsWorldType : uint8
{
	Outer,
	Lower,
	Middle,
	Upper,
	Meta
};

UENUM(BlueprintType)
enum class EGwsGeoProfile : uint8
{
	None,
	Earth,
	Fictional
};

UENUM(BlueprintType)
enum class EGwsDoorKind : uint8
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

UENUM(BlueprintType)
enum class EGwsCardCode : uint8
{
	NI,
	NO,
	AS,
	MB
};

UENUM(BlueprintType)
enum class EGwsTransformVisibility : uint8
{
	InvisibleToOthers,
	VisibleToOthers
};

UENUM(BlueprintType)
enum class EGwsContinent : uint8
{
	Asia,
	Europe,
	Africa,
	NorthAmerica,
	SouthAmerica,
	Oceania,
	Antarctica
};

USTRUCT(BlueprintType)
struct FGwsTimeAnchor
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gws|Time")
	double InitialJulianDay = 2460000.5;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gws|Time")
	double UtcOffsetHours = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gws|Time")
	bool bFollowRealTime = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gws|Time")
	float TimeScale = 1.0f;
};

USTRUCT(BlueprintType)
struct FGwsWorldDescriptor
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gws|World")
	FName WorldId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gws|World")
	FString DisplayNameKey;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gws|World")
	EGwsWorldType WorldType = EGwsWorldType::Lower;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gws|World")
	FString PackagePath;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gws|World")
	EGwsGeoProfile GeoProfile = EGwsGeoProfile::Earth;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gws|World")
	FGwsTimeAnchor TimeAnchor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gws|World")
	bool bEnabled = true;
};

USTRUCT(BlueprintType)
struct FGwsDoorSpec
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gws|Door")
	FName DoorId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gws|Door")
	EGwsDoorKind Kind = EGwsDoorKind::Portal;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gws|Door")
	FName SourceWorldId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gws|Door")
	FName TargetWorldId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gws|Door")
	FName TargetDoorId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gws|Door")
	FString Continent;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gws|Door")
	FString RegionSlug;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gws|Door")
	FString ZoneSlug;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gws|Door")
	FString DisplayNameKey;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gws|Door")
	bool bBidirectional = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gws|Door")
	FString UnlockConditionKey;
};

USTRUCT(BlueprintType)
struct FGwsCardSpec
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gws|Card")
	FName CardId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gws|Card")
	FString AnimalSlug;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gws|Card")
	TArray<EGwsCardCode> SupportedCodes;
};

USTRUCT(BlueprintType)
struct FGwsTransitionData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gws|World")
	FName Reason = TEXT("door");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gws|World")
	double JulianDayAtSwitch = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gws|World")
	FName ActiveCardId = NAME_None;
};

namespace GwsTypes
{
	GEWUSHANHE_API FString ToSlug(EGwsWorldType Type);
	GEWUSHANHE_API FString ToSlug(EGwsDoorKind Kind);
	GEWUSHANHE_API FString ToSlug(EGwsCardCode Code);
	GEWUSHANHE_API FString ToSlug(EGwsGeoProfile Profile);

	GEWUSHANHE_API bool ParseWorldType(const FString& Slug, EGwsWorldType& OutType);
	GEWUSHANHE_API bool ParseDoorKind(const FString& Slug, EGwsDoorKind& OutKind);
	GEWUSHANHE_API bool ParseCardCode(const FString& Slug, EGwsCardCode& OutCode);
	GEWUSHANHE_API bool ParseGeoProfile(const FString& Slug, EGwsGeoProfile& OutProfile);
}
