// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "core/gwsworldregistry.h"

const FGwsWorldDescriptor* GwsWorldRegistryCore::FindWorld(
	const TArray<FGwsWorldDescriptor>& Worlds, FName WorldId)
{
	if (WorldId.IsNone())
	{
		return nullptr;
	}
	for (const FGwsWorldDescriptor& World : Worlds)
	{
		if (World.WorldId == WorldId)
		{
			return &World;
		}
	}
	return nullptr;
}

bool GwsWorldRegistryCore::TryGetWorld(const TArray<FGwsWorldDescriptor>& Worlds,
	FName WorldId, FGwsWorldDescriptor& OutWorld)
{
	if (const FGwsWorldDescriptor* Found = FindWorld(Worlds, WorldId))
	{
		OutWorld = *Found;
		return true;
	}
	return false;
}

bool GwsWorldRegistryCore::Validate(const TArray<FGwsWorldDescriptor>& Worlds, FString& OutError)
{
	TSet<FName> Seen;
	for (const FGwsWorldDescriptor& World : Worlds)
	{
		if (World.WorldId.IsNone())
		{
			OutError = TEXT("world_id is required");
			return false;
		}
		if (Seen.Contains(World.WorldId))
		{
			OutError = FString::Printf(TEXT("duplicate world_id: %s"), *World.WorldId.ToString());
			return false;
		}
		Seen.Add(World.WorldId);

		if (World.WorldType == EGwsWorldType::Lower && World.GeoProfile != EGwsGeoProfile::Earth)
		{
			OutError = FString::Printf(TEXT("lower-world must use earth geo profile: %s"), *World.WorldId.ToString());
			return false;
		}
		if (World.WorldType == EGwsWorldType::Meta && World.bEnabled)
		{
			OutError = TEXT("meta-world must remain disabled in this release");
			return false;
		}
	}
	OutError.Empty();
	return true;
}
