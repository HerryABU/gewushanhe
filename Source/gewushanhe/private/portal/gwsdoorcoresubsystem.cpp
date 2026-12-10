// Copyright HerryABU. All Rights Reserved.

#include "portal/gwsdoorcoresubsystem.h"

#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

// 薄壳：判定逻辑全部转发到 GwsDoorCore（纯 C++ 核心），本文件只保留
// 生命周期、蓝图可见、委托广播与 JSON/文件 IO（这些需要 UE 序列化设施）。

bool UGwsDoorCoreSubsystem::RegisterDoor(const FGwsDoorSpec& Spec)
{
	if (!GwsDoorCore::Register(Core, Spec))
	{
		return false;
	}
	OnDoorRegistered.Broadcast(Spec);   // 委托广播是 UObject 壳职责
	return true;
}

bool UGwsDoorCoreSubsystem::TryGetDoor(FName DoorId, FGwsDoorSpec& OutSpec) const
{
	return GwsDoorCore::TryGet(Core, DoorId, OutSpec);
}

bool UGwsDoorCoreSubsystem::CanTraverse(FName DoorId, FName CurrentWorldId) const
{
	return GwsDoorCore::CanTraverse(Core, DoorId, CurrentWorldId);
}

int32 UGwsDoorCoreSubsystem::GetPortalCount() const
{
	return GwsDoorCore::GetPortalCount(Core);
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
