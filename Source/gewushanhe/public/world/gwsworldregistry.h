// Copyright HerryABU. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "gwstypes.h"
#include "gwsworldregistry.generated.h"

/** Data-driven world registry. JSON is the source of truth for CI and tooling. */
UCLASS(BlueprintType)
class GEWUSHANHE_API UGwsWorldRegistry : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gws|World")
	TArray<FGwsWorldDescriptor> Worlds;

	const FGwsWorldDescriptor* FindWorld(FName WorldId) const;

	UFUNCTION(BlueprintCallable, Category = "Gws|World")
	bool TryGetWorld(FName WorldId, FGwsWorldDescriptor& OutWorld) const;

	UFUNCTION(BlueprintCallable, Category = "Gws|World")
	bool Validate(FString& OutError) const;

	/** Parses the world-index.json schema without touching disk. */
	static bool ParseWorldIndexJson(const FString& JsonText, TArray<FGwsWorldDescriptor>& OutWorlds, FString& OutError);

private:
	static bool ValidateWorlds(const TArray<FGwsWorldDescriptor>& Worlds, FString& OutError);

	UFUNCTION(BlueprintCallable, Category = "Gws|World")
	static UGwsWorldRegistry* LoadFromJsonFile(const FString& FilePath, FString& OutError);
};
