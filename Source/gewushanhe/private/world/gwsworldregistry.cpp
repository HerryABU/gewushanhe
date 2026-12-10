// Copyright HerryABU. All Rights Reserved.

#include "world/gwsworldregistry.h"

#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

const FGwsWorldDescriptor* UGwsWorldRegistry::FindWorld(FName WorldId) const
{
	return GwsWorldRegistryCore::FindWorld(Worlds, WorldId);
}

bool UGwsWorldRegistry::TryGetWorld(FName WorldId, FGwsWorldDescriptor& OutWorld) const
{
	return GwsWorldRegistryCore::TryGetWorld(Worlds, WorldId, OutWorld);
}

bool UGwsWorldRegistry::Validate(FString& OutError) const
{
	return GwsWorldRegistryCore::Validate(Worlds, OutError);
}

bool UGwsWorldRegistry::ParseWorldIndexJson(const FString& JsonText, TArray<FGwsWorldDescriptor>& OutWorlds, FString& OutError)
{
	OutWorlds.Reset();

	TSharedPtr<FJsonObject> Root;
	const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonText);
	if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
	{
		OutError = TEXT("invalid world-index JSON");
		return false;
	}

	if (!Root->HasField(TEXT("worlds")))
	{
		OutError = TEXT("worlds array is required");
		return false;
	}
	const TArray<TSharedPtr<FJsonValue>>& WorldValues = Root->GetArrayField(TEXT("worlds"));

	for (const TSharedPtr<FJsonValue>& Value : WorldValues)
	{
		if (!Value.IsValid() || Value->Type != EJson::Object)
		{
			OutError = TEXT("each world entry must be an object");
			return false;
		}
		const TSharedPtr<FJsonObject> WorldObj = Value->AsObject();

		FGwsWorldDescriptor Descriptor;
		Descriptor.WorldId = FName(*WorldObj->GetStringField(TEXT("world_id")));
		Descriptor.DisplayNameKey = WorldObj->GetStringField(TEXT("display_name_key"));
		Descriptor.PackagePath = WorldObj->GetStringField(TEXT("package_path"));

		EGwsWorldType WorldType = EGwsWorldType::Lower;
		if (!GwsTypes::ParseWorldType(WorldObj->GetStringField(TEXT("world_type")), WorldType))
		{
			OutError = FString::Printf(TEXT("unknown world_type: %s"), *WorldObj->GetStringField(TEXT("world_type")));
			return false;
		}
		Descriptor.WorldType = WorldType;

		EGwsGeoProfile GeoProfile = EGwsGeoProfile::None;
		if (!GwsTypes::ParseGeoProfile(WorldObj->GetStringField(TEXT("geo_profile")), GeoProfile))
		{
			OutError = FString::Printf(TEXT("unknown geo_profile: %s"), *WorldObj->GetStringField(TEXT("geo_profile")));
			return false;
		}
		Descriptor.GeoProfile = GeoProfile;

		if (WorldObj->HasField(TEXT("time_anchor")))
		{
			const TSharedPtr<FJsonObject>& AnchorObj = WorldObj->GetObjectField(TEXT("time_anchor"));
			if (AnchorObj.IsValid())
			{
				FGwsTimeAnchor Anchor;
				Anchor.InitialJulianDay = AnchorObj->GetNumberField(TEXT("initial_julian_day"));
				Anchor.UtcOffsetHours = AnchorObj->GetNumberField(TEXT("utc_offset_hours"));
				Anchor.bFollowRealTime = AnchorObj->GetBoolField(TEXT("follow_real_time"));
				Anchor.TimeScale = static_cast<float>(AnchorObj->GetNumberField(TEXT("time_scale")));
				Descriptor.TimeAnchor = Anchor;
			}
		}

		if (WorldObj->HasField(TEXT("enabled")))
		{
			Descriptor.bEnabled = WorldObj->GetBoolField(TEXT("enabled"));
		}

		OutWorlds.Add(Descriptor);
	}

	return GwsWorldRegistryCore::Validate(OutWorlds, OutError);
}

UGwsWorldRegistry* UGwsWorldRegistry::LoadFromJsonFile(const FString& FilePath, FString& OutError)
{
	FString JsonText;
	if (!FFileHelper::LoadFileToString(JsonText, *FilePath))
	{
		OutError = FString::Printf(TEXT("cannot read world registry: %s"), *FilePath);
		return nullptr;
	}

	TArray<FGwsWorldDescriptor> Parsed;
	if (!ParseWorldIndexJson(JsonText, Parsed, OutError))
	{
		return nullptr;
	}

	UGwsWorldRegistry* Registry = NewObject<UGwsWorldRegistry>();
	Registry->Worlds = MoveTemp(Parsed);
	return Registry;
}
