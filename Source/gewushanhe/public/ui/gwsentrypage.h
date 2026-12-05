// Copyright HerryABU. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

/** Plain data structs for the data-driven game entry pages (no UObject needed). */
struct FGwsEntryCard
{
	FName ActionId = NAME_None;
	FString Label;
	FString Detail;
	FName Kind = NAME_None;
	FName TargetWorldId = NAME_None;
	FName TargetEntryPointId = NAME_None;
};

struct FGwsEntryPage
{
	FName PageId = NAME_None;
	FName WorldId = NAME_None;
	FName EntryPointId = NAME_None;
	FString Title;
	FString Subtitle;
	FString Footer;
	TArray<FGwsEntryCard> NavCards;
	TArray<FGwsEntryCard> Cards;
};

namespace GwsEntryPage
{
	/** Parses entry-pages.json. Returns false on malformed data and fills OutError. */
	GEWUSHANHE_API bool Parse(const FString& JsonText, TArray<FGwsEntryPage>& OutPages, FString& OutError);

	/** Finds a page by the current world + entry point. */
	GEWUSHANHE_API const FGwsEntryPage* FindPage(const TArray<FGwsEntryPage>& Pages, FName WorldId, FName EntryPointId);

	/** Finds a card action on a page and returns its descriptor. */
	GEWUSHANHE_API const FGwsEntryCard* FindCard(const FGwsEntryPage& Page, FName ActionId);
}
