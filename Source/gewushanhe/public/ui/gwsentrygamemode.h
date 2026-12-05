// Copyright HerryABU. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "ui/gwsentrypage.h"
#include "gwsentrygamemode.generated.h"

class SGwsEntryWidget;
class UGwsWorldRegistry;
class UGwsWorldRouterSubsystem;

/**
 * Game mode shared by all entry pages (outer site, lower landing, middle cities
 * and labs, upper city). It resolves the current level through the world map,
 * renders the matching data-driven page, and routes card actions through the
 * world router. It is also the platform adapter that performs the level load.
 */
UCLASS()
class GEWUSHANHE_API AGwsEntryGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AGwsEntryGameMode();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION(BlueprintCallable, Category = "Gws|Entry")
	bool EnterInnerWorld();

	/** Resolves world_id + entry_point_id to a level asset without hardcoding paths. */
	static bool ResolveLevelAsset(const FString& MapJsonText, FName WorldId, FName EntryPointId, FString& OutLevel);

	/** Reverse lookup: level asset path -> world_id + entry_point_id. */
	static bool ResolveWorldKeys(const FString& MapJsonText, const FString& LevelAsset, FName& OutWorldId, FName& OutEntryPointId);

private:
	UFUNCTION()
	void HandleEntryAction(FName ActionId);

	UFUNCTION()
	void HandleWorldLoadRequested(FName WorldId, FName EntryPointId);

	void ShowSite(const FGwsEntryCard& Card);
	void LoadPages();

	UPROPERTY()
	TObjectPtr<UGwsWorldRegistry> Registry = nullptr;

	UPROPERTY()
	TObjectPtr<UGwsWorldRouterSubsystem> Router = nullptr;

	TArray<FGwsEntryPage> Pages;
	TSharedPtr<SGwsEntryWidget> EntryWidget;
};
