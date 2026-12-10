// Copyright HerryABU. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "core/gwszoneloading.h"
#include "gwszoneloadingsubsystem.generated.h"

DECLARE_MULTICAST_DELEGATE_OneParam(FOnGwsZonePreloadRequested, FName /*ZoneId*/);

USTRUCT(BlueprintType)
struct FGwsZoneLoadEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName ZoneId = NAME_None;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FName> Neighbors;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 DefaultPriority = 0;
};

/** Topology-driven preloading. It never creates Minecraft-style procedural chunks. */
UCLASS()
class GEWUSHANHE_API UGwsZoneLoadingSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Gws|Loading")
	bool RegisterZone(const FGwsZoneLoadEntry& Entry);

	UFUNCTION(BlueprintCallable, Category = "Gws|Loading")
	bool RequestPreload(FName FromZoneId, FName ToZoneId, int32 Priority);

	UFUNCTION(BlueprintCallable, Category = "Gws|Loading")
	void CancelPreload(FName ZoneId);

	UFUNCTION(BlueprintPure, Category = "Gws|Loading")
	TArray<FName> GetNeighbors(FName ZoneId) const;

	FOnGwsZonePreloadRequested OnPreloadRequested;

private:
	/** 纯 C++ 预加载核心；本类只做 USTRUCT 转换、委托广播与蓝图薄壳。 */
	GwsZoneLoadingCore::FCore LoadingCore;
};
