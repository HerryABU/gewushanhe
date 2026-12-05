// Copyright HerryABU. All Rights Reserved.

#include "ui/gwsentrypage.h"

#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
	bool ParseCard(const TSharedPtr<FJsonObject>& Object, FGwsEntryCard& OutCard, FString& OutError, const FString& Context)
	{
		OutCard.ActionId = FName(*Object->GetStringField(TEXT("action_id")));
		OutCard.Label = Object->GetStringField(TEXT("label"));
		Object->TryGetStringField(TEXT("detail"), OutCard.Detail);
		OutCard.Kind = FName(*Object->GetStringField(TEXT("kind")));

		if (OutCard.ActionId.IsNone() || OutCard.Label.IsEmpty() || OutCard.Kind.IsNone())
		{
			OutError = Context + TEXT(": action_id, label and kind are required");
			return false;
		}

		if (OutCard.Kind == TEXT("world"))
		{
			OutCard.TargetWorldId = FName(*Object->GetStringField(TEXT("target_world_id")));
			OutCard.TargetEntryPointId = FName(*Object->GetStringField(TEXT("target_entry_point_id")));
			if (OutCard.TargetWorldId.IsNone() || OutCard.TargetEntryPointId.IsNone())
			{
				OutError = Context + TEXT(": world card needs target_world_id and target_entry_point_id");
				return false;
			}
		}
		return true;
	}

	bool ParseCardArray(const TSharedPtr<FJsonObject>& PageObject, const TCHAR* Field,
		TArray<FGwsEntryCard>& OutCards, FString& OutError, const FString& PageId)
	{
		const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
		if (!PageObject->TryGetArrayField(Field, Values) || !Values)
		{
			return true;
		}

		int32 Index = 0;
		for (const TSharedPtr<FJsonValue>& Value : *Values)
		{
			const TSharedPtr<FJsonObject> Object = Value->AsObject();
			const FString Context = FString::Printf(TEXT("%s.%s[%d]"), *PageId, Field, Index++);
			if (!Object.IsValid())
			{
				OutError = Context + TEXT(": expected object");
				return false;
			}
			FGwsEntryCard Card;
			if (!ParseCard(Object, Card, OutError, Context))
			{
				return false;
			}
			OutCards.Add(MoveTemp(Card));
		}
		return true;
	}
}

bool GwsEntryPage::Parse(const FString& JsonText, TArray<FGwsEntryPage>& OutPages, FString& OutError)
{
	OutPages.Reset();
	OutError.Empty();

	TSharedPtr<FJsonObject> Root;
	const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonText);
	if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
	{
		OutError = TEXT("malformed entry-pages JSON");
		return false;
	}

	const TArray<TSharedPtr<FJsonValue>>* PageValues = nullptr;
	if (!Root->TryGetArrayField(TEXT("pages"), PageValues) || !PageValues || PageValues->IsEmpty())
	{
		OutError = TEXT("pages array is required");
		return false;
	}

	TSet<FName> SeenIds;
	for (const TSharedPtr<FJsonValue>& Value : *PageValues)
	{
		const TSharedPtr<FJsonObject> Object = Value->AsObject();
		if (!Object.IsValid())
		{
			OutError = TEXT("page entry must be an object");
			return false;
		}

		FGwsEntryPage Page;
		Page.PageId = FName(*Object->GetStringField(TEXT("page_id")));
		Page.WorldId = FName(*Object->GetStringField(TEXT("world_id")));
		Page.EntryPointId = FName(*Object->GetStringField(TEXT("entry_point_id")));
		Page.Title = Object->GetStringField(TEXT("title"));
		Object->TryGetStringField(TEXT("subtitle"), Page.Subtitle);
		Object->TryGetStringField(TEXT("footer"), Page.Footer);

		if (Page.PageId.IsNone() || Page.WorldId.IsNone() || Page.EntryPointId.IsNone() || Page.Title.IsEmpty())
		{
			OutError = TEXT("page_id, world_id, entry_point_id and title are required");
			return false;
		}
		if (SeenIds.Contains(Page.PageId))
		{
			OutError = FString::Printf(TEXT("duplicate page_id: %s"), *Page.PageId.ToString());
			return false;
		}
		SeenIds.Add(Page.PageId);
		if (!ParseCardArray(Object, TEXT("nav"), Page.NavCards, OutError, Page.PageId.ToString())
			|| !ParseCardArray(Object, TEXT("cards"), Page.Cards, OutError, Page.PageId.ToString()))
		{
			return false;
		}

		OutPages.Add(MoveTemp(Page));
	}
	return true;
}

const FGwsEntryPage* GwsEntryPage::FindPage(const TArray<FGwsEntryPage>& Pages, FName WorldId, FName EntryPointId)
{
	for (const FGwsEntryPage& Page : Pages)
	{
		if (Page.WorldId == WorldId && Page.EntryPointId == EntryPointId)
		{
			return &Page;
		}
	}
	return nullptr;
}

const FGwsEntryCard* GwsEntryPage::FindCard(const FGwsEntryPage& Page, FName ActionId)
{
	for (const FGwsEntryCard& Card : Page.NavCards)
	{
		if (Card.ActionId == ActionId)
		{
			return &Card;
		}
	}
	for (const FGwsEntryCard& Card : Page.Cards)
	{
		if (Card.ActionId == ActionId)
		{
			return &Card;
		}
	}
	return nullptr;
}
