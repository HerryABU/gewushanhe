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

	EntryWidget = SNew(SGwsEntryWidget)
		.OnAction(FOnGwsEntryAction::CreateUObject(this, &AGwsEntryGameMode::HandleEntryAction));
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

bool AGwsEntryGameMode::EnterInnerWorld()
{
	if (!Router || !Registry)
	{
		return false;
	}

	const FGwsWorldDescriptor* LowerWorld = Registry->FindWorld(FName(TEXT("lower-world")));
	FGwsTransitionData Transition;
	Transition.Reason = FName(TEXT("entry"));
	Transition.JulianDayAtSwitch = LowerWorld ? LowerWorld->TimeAnchor.InitialJulianDay : 2460000.5;

	// entry -> inner world; shanhe-scroll is the lower-world landing point (requirements 2.1 / 3.1 / 9.2).
	return Router->OpenWorld(FName(TEXT("lower-world")), FName(TEXT("shanhe-scroll")), Transition);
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

void AGwsEntryGameMode::HandleEntryAction(FName ActionId)
{
	const FString Id = ActionId.ToString();
	if (ActionId == FName(TEXT("enter")))
	{
		if (!EnterInnerWorld())
		{
			ShowSite(FName(TEXT("error.entry")));
		}
		return;
	}

	if (Id.StartsWith(TEXT("site.")))
	{
		ShowSite(FName(*Id.RightChop(5)));
		return;
	}

	if (ActionId == FName(TEXT("codex")))
	{
		ShowSite(FName(TEXT("codex")));
	}
}

void AGwsEntryGameMode::ShowSite(FName SiteId)
{
	const FString Id = SiteId.ToString();
	if (EntryWidget.IsValid())
	{
		if (Id == TEXT("home-study"))
		{
			EntryWidget->SetStatus(TEXT("书房：山河卷悬挂与取用处。山河卷属于下世界，只负责下世界落点定位与回访。"));
		}
		else if (Id == TEXT("library"))
		{
			EntryWidget->SetStatus(TEXT("藏书阁：动物卡图鉴与科普词条入口。显示名后续由本地化 String Table 提供。"));
		}
		else if (Id == TEXT("museum"))
		{
			EntryWidget->SetStatus(TEXT("博物馆：收藏、叙事外壳与包装剧入口。当前为骨架占位。"));
		}
		else if (Id == TEXT("codex"))
		{
			EntryWidget->SetStatus(TEXT("图鉴：待接入数据驱动的动物科普条目。"));
		}
		else
		{
			EntryWidget->SetStatus(TEXT("入口链路失败：检查世界注册表、路由器与 world-map-entry.json。"));
		}
	}
}

void AGwsEntryGameMode::HandleWorldLoadRequested(FName WorldId, FName EntryPointId)
{
	FString MapJson;
	FString LevelAsset;
	if (!FFileHelper::LoadFileToString(MapJson, *WorldMapJsonPath())
		|| !ResolveLevelAsset(MapJson, WorldId, EntryPointId, LevelAsset))
	{
		ShowSite(FName(TEXT("error.entry")));
		return;
	}

	// Platform adapter: the router stays free of OpenLevel calls and UE6-specific paths.
	UGameplayStatics::OpenLevel(this, FName(*LevelAsset));
}
