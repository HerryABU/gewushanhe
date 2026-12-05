// Copyright HerryABU. All Rights Reserved.

#include "lab/gwslabconfigsubsystem.h"

#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
	const TCHAR* GwsLabParamsFile = TEXT("lab/lab-params.json");

	double ReadNumber(const TSharedPtr<FJsonObject>& Object, const TCHAR* Field, double Fallback)
	{
		double Value = Fallback;
		return Object.IsValid() && Object->TryGetNumberField(Field, Value) ? Value : Fallback;
	}
}

void UGwsLabConfigSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	FGwsLabParameters EarthDefaults;
	EarthDefaults.GravityMps2 = 9.80665;
	ParametersByWorld.Add(TEXT("outer-world"), EarthDefaults);
	ParametersByWorld.Add(TEXT("middle-world"), EarthDefaults);
	ParametersByWorld.Add(TEXT("lower-world"), EarthDefaults);

	const FString Path = FPaths::Combine(FPaths::ProjectContentDir(), GwsLabParamsFile);
	FString JsonText;
	if (!FFileHelper::LoadFileToString(JsonText, *Path))
	{
		return;
	}

	TSharedPtr<FJsonObject> Root;
	const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonText);
	if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
	{
		return;
	}

	const TSharedPtr<FJsonObject>* Worlds = nullptr;
	if (!Root->TryGetObjectField(TEXT("worlds"), Worlds) || !Worlds || !Worlds->IsValid())
	{
		return;
	}

	for (const TPair<FString, TSharedPtr<FJsonValue>>& Pair : (*Worlds)->Values)
	{
		if (!Pair.Value.IsValid() || Pair.Value->Type != EJson::Object)
		{
			continue;
		}
		const TSharedPtr<FJsonObject> Config = Pair.Value->AsObject();
		if (!Config.IsValid())
		{
			continue;
		}
		FGwsLabParameters Params = ParametersByWorld.FindRef(FName(*Pair.Key));
		Params.GravityMps2 = ReadNumber(Config, TEXT("gravity_mps2"), Params.GravityMps2);
		Params.PendulumLengthM = ReadNumber(Config, TEXT("pendulum_length_m"), Params.PendulumLengthM);
		Params.FixedStepSeconds = ReadNumber(Config, TEXT("fixed_step_seconds"), Params.FixedStepSeconds);
		Params.DurationSeconds = ReadNumber(Config, TEXT("duration_seconds"), Params.DurationSeconds);
		ParametersByWorld.Add(FName(*Pair.Key), Params);
	}
}

bool UGwsLabConfigSubsystem::GetParameters(FName WorldId, FGwsLabParameters& OutParameters) const
{
	const FGwsLabParameters* Found = ParametersByWorld.Find(WorldId);
	if (!Found)
	{
		return false;
	}
	OutParameters = *Found;
	return true;
}

void UGwsLabConfigSubsystem::SetParameters(FName WorldId, const FGwsLabParameters& InParameters)
{
	ParametersByWorld.Add(WorldId, InParameters);
}

double UGwsLabConfigSubsystem::GetGravity(FName WorldId) const
{
	const FGwsLabParameters* Found = ParametersByWorld.Find(WorldId);
	return Found ? Found->GravityMps2 : 9.80665;
}

void UGwsLabConfigSubsystem::SetGravity(FName WorldId, double GravityMps2)
{
	FGwsLabParameters Params = ParametersByWorld.FindRef(WorldId);
	Params.GravityMps2 = GravityMps2;
	ParametersByWorld.Add(WorldId, Params);
}
