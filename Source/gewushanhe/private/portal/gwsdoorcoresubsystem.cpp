// Copyright HerryABU. All Rights Reserved.

#include "portal/gwsdoorcoresubsystem.h"

#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

bool UGwsDoorCoreSubsystem::RegisterDoor(const FGwsDoorSpec& Spec)
{
	if (Spec.DoorId.IsNone() || Spec.SourceWorldId.IsNone() || Spec.TargetWorldId.IsNone())
	{
		return false;
	}
	if (Spec.Kind == EGwsDoorKind::ShanheScroll && Spec.TargetWorldId != TEXT("lower-world"))
	{
		return false;
	}
	if (Spec.Kind == EGwsDoorKind::Portal && Spec.Continent.IsEmpty())
	{
		return false;
	}
	if (Doors.Contains(Spec.DoorId))
	{
		return false;
	}

	Doors.Add(Spec.DoorId, Spec);
	OnDoorRegistered.Broadcast(Spec);
	return true;
}

bool UGwsDoorCoreSubsystem::TryGetDoor(FName DoorId, FGwsDoorSpec& OutSpec) const
{
	if (const FGwsDoorSpec* Found = Doors.Find(DoorId))
	{
		OutSpec = *Found;
		return true;
	}
	return false;
}

bool UGwsDoorCoreSubsystem::CanTraverse(FName DoorId, FName CurrentWorldId) const
{
	const FGwsDoorSpec* Found = Doors.Find(DoorId);
	if (!Found || CurrentWorldId.IsNone())
	{
		return false;
	}
	if (Found->SourceWorldId == CurrentWorldId)
	{
		return true;
	}
	return Found->bBidirectional && Found->TargetWorldId == CurrentWorldId;
}

int32 UGwsDoorCoreSubsystem::GetPortalCount() const
{
	int32 Count = 0;
	for (const TPair<FName, FGwsDoorSpec>& Pair : Doors)
	{
		if (Pair.Value.Kind == EGwsDoorKind::Portal)
		{
			++Count;
		}
	}
	return Count;
}

bool UGwsDoorCoreSubsystem::ParseDoorIndexJson(const FString& JsonText, TArray<FGwsDoorSpec>& OutDoors, FString& OutError)
{
	OutDoors.Reset();

	TSharedPtr<FJsonObject> Root;
	const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonText);
	if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
	{
		OutError = TEXT("invalid door-index JSON");
		return false;
	}

	if (!Root->HasField(TEXT("doors")))
	{
		OutError = TEXT("doors array is required");
		return false;
	}
	const TArray<TSharedPtr<FJsonValue>>& DoorValues = Root->GetArrayField(TEXT("doors"));

	for (const TSharedPtr<FJsonValue>& Value : DoorValues)
	{
		if (!Value.IsValid() || Value->Type != EJson::Object)
		{
			OutError = TEXT("each door entry must be an object");
			return false;
		}
		const TSharedPtr<FJsonObject> DoorObj = Value->AsObject();

		FGwsDoorSpec Spec;
		Spec.DoorId = FName(*DoorObj->GetStringField(TEXT("door_id")));
		Spec.SourceWorldId = FName(*DoorObj->GetStringField(TEXT("source_world_id")));
		Spec.TargetWorldId = FName(*DoorObj->GetStringField(TEXT("target_world_id")));
		Spec.TargetDoorId = FName(*DoorObj->GetStringField(TEXT("target_door_id")));
		Spec.Continent = DoorObj->GetStringField(TEXT("continent"));
		Spec.RegionSlug = DoorObj->GetStringField(TEXT("region_slug"));
		Spec.ZoneSlug = DoorObj->GetStringField(TEXT("zone_slug"));
		Spec.DisplayNameKey = DoorObj->GetStringField(TEXT("display_name_key"));
		Spec.UnlockConditionKey = DoorObj->GetStringField(TEXT("unlock_condition_key"));

		EGwsDoorKind Kind = EGwsDoorKind::Portal;
		if (!GwsTypes::ParseDoorKind(DoorObj->GetStringField(TEXT("kind")), Kind))
		{
			OutError = FString::Printf(TEXT("unknown door kind: %s"), *DoorObj->GetStringField(TEXT("kind")));
			return false;
		}
		Spec.Kind = Kind;

		if (DoorObj->HasField(TEXT("bidirectional")))
		{
			Spec.bBidirectional = DoorObj->GetBoolField(TEXT("bidirectional"));
		}

		OutDoors.Add(Spec);
	}
	OutError.Empty();
	return true;
}

bool UGwsDoorCoreSubsystem::LoadDoorsFromJsonFile(const FString& FilePath, FString& OutError)
{
	FString JsonText;
	if (!FFileHelper::LoadFileToString(JsonText, *FilePath))
	{
		OutError = FString::Printf(TEXT("cannot read door index: %s"), *FilePath);
		return false;
	}

	TArray<FGwsDoorSpec> Parsed;
	if (!ParseDoorIndexJson(JsonText, Parsed, OutError))
	{
		return false;
	}

	for (const FGwsDoorSpec& Spec : Parsed)
	{
		if (!RegisterDoor(Spec))
		{
			OutError = FString::Printf(TEXT("failed to register door: %s"), *Spec.DoorId.ToString());
			return false;
		}
	}
	OutError.Empty();
	return true;
}
