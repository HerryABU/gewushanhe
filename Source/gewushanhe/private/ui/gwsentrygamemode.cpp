// Copyright HerryABU. All Rights Reserved.

#include "ui/gwsentrygamemode.h"

#include "Dom/JsonObject.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ui/gwsentrypage.h"
#include "ui/gwsentrywidget.h"
#include "world/gwsworldregistry.h"
#include "world/gwsworldroutersubsystem.h"

namespace
{
	FString RegistryJsonPath()
	{
		return FPaths::Combine(FPaths::ProjectContentDir(), TEXT("world/world-registry/world-index.json"));
	}

	FString WorldMapJsonPath()
	{
		return FPaths::Combine(FPaths::ProjectContentDir(), TEXT("world/world-registry/world-map-entry.json"));
	}

	FString PagesJsonPath()
	{
		return FPaths::Combine(FPaths::ProjectContentDir(), TEXT("world/world-registry/entry-pages.json"));
	}

	/** Current package path, e.g. /Game/world/middle-world/workshop-city/old-town/old-town. */
	FString CurrentLevelAsset(const UWorld* World)
	{
		if (!World)
		{
			return FString();
		}
		FString Package = World->GetOutermost()->GetName();
		int32 Dot = INDEX_NONE;
		if (Package.FindChar(TEXT('.'), Dot))
		{
			Package = Package.Left(Dot);
		}
		return Package;
	}
}

AGwsEntryGameMode::AGwsEntryGameMode()
{
	bStartPlayersAsSpectators = true;
}

void AGwsEntryGameMode::BeginPlay()
{
	Super::BeginPlay();

	TArray<FGwsWorldDescriptor> Worlds;
	FString Error;
	FString RegistryJson;
	if (FFileHelper::LoadFileToString(RegistryJson, *RegistryJsonPath())
		&& UGwsWorldRegistry::ParseWorldIndexJson(RegistryJson, Worlds, Error))
	{
		Registry = NewObject<UGwsWorldRegistry>(this);
		Registry->Worlds = Worlds;
	}

	Router = UGameInstance::GetSubsystem<UGwsWorldRouterSubsystem>(GetGameInstance());
	if (Router)
	{
		Router->SetRegistry(Registry);
		Router->OnWorldLoadRequested.AddUObject(this, &AGwsEntryGameMode::HandleWorldLoadRequested);
	}

	LoadPages();

	EntryWidget = SNew(SGwsEntryWidget)
		.OnAction(FOnGwsEntryAction::CreateUObject(this, &AGwsEntryGameMode::HandleEntryAction));

	const FGwsEntryPage* Page = nullptr;
	FString MapJson;
	if (FFileHelper::LoadFileToString(MapJson, *WorldMapJsonPath()))
	{
		FName WorldId;
		FName EntryPointId;
		if (ResolveWorldKeys(MapJson, CurrentLevelAsset(GetWorld()), WorldId, EntryPointId))
		{
			Page = GwsEntryPage::FindPage(Pages, WorldId, EntryPointId);
		}
	}
	if (!Page && !Pages.IsEmpty())
	{
		Page = &Pages[0];
	}
	if (Page)
	{
		EntryWidget->SetPage(*Page);
	}

	if (GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->AddViewportWidgetContent(EntryWidget.ToSharedRef());
	}

	if (APlayerController* PlayerController = UGameplayStatics::GetPlayerController(this, 0))
	{
		PlayerController->bShowMouseCursor = true;
		FInputModeUIOnly InputMode;
		PlayerController->SetInputMode(InputMode);
	}
}

void AGwsEntryGameMode::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (Router)
	{
		Router->OnWorldLoadRequested.RemoveAll(this);
		Router = nullptr;
	}

	if (EntryWidget.IsValid() && GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(EntryWidget.ToSharedRef());
	}
	EntryWidget.Reset();

	Super::EndPlay(EndPlayReason);
}

void AGwsEntryGameMode::LoadPages()
{
	FString Json;
	FString Error;
	if (FFileHelper::LoadFileToString(Json, *PagesJsonPath()) && GwsEntryPage::Parse(Json, Pages, Error))
	{
		return;
	}
	Pages.Reset();
	UE_LOG(LogTemp, Error, TEXT("entry pages unavailable: %s"), *Error);
}

bool AGwsEntryGameMode::EnterInnerWorld()
{
	if (!Router || !Registry)
	{
		return false;
	}

	const FGwsWorldDescriptor* MiddleWorld = Registry->FindWorld(FName(TEXT("middle-world")));
	FGwsTransitionData Transition;
	Transition.Reason = FName(TEXT("scroll-gate"));
	Transition.JulianDayAtSwitch = MiddleWorld ? MiddleWorld->TimeAnchor.InitialJulianDay : 2460000.5;

	// Scroll gate is the inner/outer world portal: default arrival is the middle-world hub.
	// shanhe-scroll remains the separate lower-world landing point and is not used here.
	return Router->OpenWorld(FName(TEXT("middle-world")), FName(TEXT("gate-from-lower")), Transition);
}

bool AGwsEntryGameMode::ResolveLevelAsset(const FString& MapJsonText, FName WorldId, FName EntryPointId, FString& OutLevel)
{
	TSharedPtr<FJsonObject> Root;
	const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(MapJsonText);
	if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
	{
		return false;
	}

	const TArray<TSharedPtr<FJsonValue>>* Entries = nullptr;
	if (!Root->TryGetArrayField(TEXT("entries"), Entries) || !Entries)
	{
		return false;
	}

	for (const TSharedPtr<FJsonValue>& Value : *Entries)
	{
		const TSharedPtr<FJsonObject> Entry = Value->AsObject();
		if (!Entry.IsValid())
		{
			continue;
		}
		if (Entry->GetStringField(TEXT("world_id")) == WorldId.ToString()
			&& Entry->GetStringField(TEXT("entry_point_id")) == EntryPointId.ToString())
		{
			OutLevel = Entry->GetStringField(TEXT("level_asset"));
			return !OutLevel.IsEmpty();
		}
	}
	return false;
}

bool AGwsEntryGameMode::ResolveWorldKeys(const FString& MapJsonText, const FString& LevelAsset, FName& OutWorldId, FName& OutEntryPointId)
{
	TSharedPtr<FJsonObject> Root;
	const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(MapJsonText);
	if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
	{
		return false;
	}

	const TArray<TSharedPtr<FJsonValue>>* Entries = nullptr;
	if (!Root->TryGetArrayField(TEXT("entries"), Entries) || !Entries)
	{
		return false;
	}

	for (const TSharedPtr<FJsonValue>& Value : *Entries)
	{
		const TSharedPtr<FJsonObject> Entry = Value->AsObject();
		if (!Entry.IsValid())
		{
			continue;
		}
		const FString Candidate = Entry->GetStringField(TEXT("level_asset"));
		if (!Candidate.IsEmpty() && LevelAsset.EndsWith(Candidate))
		{
			OutWorldId = FName(*Entry->GetStringField(TEXT("world_id")));
			OutEntryPointId = FName(*Entry->GetStringField(TEXT("entry_point_id")));
			return !OutWorldId.IsNone() && !OutEntryPointId.IsNone();
		}
	}
	return false;
}

void AGwsEntryGameMode::HandleEntryAction(FName ActionId)
{
	const FGwsEntryPage* Page = !Pages.IsEmpty() ? &Pages[0] : nullptr;
	FString MapJson;
	if (FFileHelper::LoadFileToString(MapJson, *WorldMapJsonPath()))
	{
		FName WorldId;
		FName EntryPointId;
		if (ResolveWorldKeys(MapJson, CurrentLevelAsset(GetWorld()), WorldId, EntryPointId))
		{
			Page = GwsEntryPage::FindPage(Pages, WorldId, EntryPointId);
		}
	}

	const FGwsEntryCard* Card = Page ? GwsEntryPage::FindCard(*Page, ActionId) : nullptr;
	if (!Card)
	{
		if (EntryWidget.IsValid())
		{
			EntryWidget->SetStatus(FString::Printf(TEXT("未知动作：%s（检查 entry-pages.json）"), *ActionId.ToString()));
		}
		return;
	}

	if (Card->Kind == TEXT("world"))
	{
		const FGwsWorldDescriptor* Descriptor = Registry ? Registry->FindWorld(Card->TargetWorldId) : nullptr;
		FGwsTransitionData Transition;
		Transition.Reason = Card->TargetEntryPointId;
		Transition.JulianDayAtSwitch = Descriptor ? Descriptor->TimeAnchor.InitialJulianDay : 2460000.5;
		if (Router && Router->OpenWorld(Card->TargetWorldId, Card->TargetEntryPointId, Transition))
		{
			if (EntryWidget.IsValid())
			{
				EntryWidget->SetStatus(FString::Printf(TEXT("世界门开启：%s / %s"),
					*Card->TargetWorldId.ToString(), *Card->TargetEntryPointId.ToString()));
			}
		}
		else if (EntryWidget.IsValid())
		{
			EntryWidget->SetStatus(FString::Printf(TEXT("门被拒绝：%s / %s（检查世界注册表与门规则）"),
				*Card->TargetWorldId.ToString(), *Card->TargetEntryPointId.ToString()));
		}
		return;
	}

	ShowSite(*Card);
}

void AGwsEntryGameMode::ShowSite(const FGwsEntryCard& Card)
{
	if (!EntryWidget.IsValid())
	{
		return;
	}
	EntryWidget->SetStatus(FString::Printf(TEXT("%s：%s"), *Card.Label, *Card.Detail));
}

void AGwsEntryGameMode::HandleWorldLoadRequested(FName WorldId, FName EntryPointId)
{
	FString MapJson;
	FString LevelAsset;
	if (!FFileHelper::LoadFileToString(MapJson, *WorldMapJsonPath())
		|| !ResolveLevelAsset(MapJson, WorldId, EntryPointId, LevelAsset))
	{
		if (EntryWidget.IsValid())
		{
			EntryWidget->SetStatus(TEXT("入口链路失败：检查 world-map-entry.json 的关卡映射。"));
		}
		return;
	}

	// Platform adapter: the router stays free of OpenLevel calls and UE6-specific paths.
	UGameplayStatics::OpenLevel(this, FName(*LevelAsset));
}
