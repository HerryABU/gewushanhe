// Copyright HerryABU. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "gwsentrygamemode.generated.h"

class SGwsEntryWidget;
class UGwsWorldRegistry;
class UGwsWorldRouterSubsystem;

/**
 * Game mode for the outer-world entry page. It loads the JSON registries,
 * presents the entry widget, and is the platform adapter that performs the
 * actual level load requested by the world router.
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

private:
	UFUNCTION()
	void HandleEntryAction(FName ActionId);

	UFUNCTION()
	void HandleWorldLoadRequested(FName WorldId, FName EntryPointId);

	void ShowSite(FName SiteId);

	UPROPERTY()
	TObjectPtr<UGwsWorldRegistry> Registry = nullptr;

	UPROPERTY()
	TObjectPtr<UGwsWorldRouterSubsystem> Router = nullptr;

	TSharedPtr<SGwsEntryWidget> EntryWidget;
};
