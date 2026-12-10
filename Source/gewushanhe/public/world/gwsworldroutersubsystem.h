// Copyright HerryABU. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "gwstypes.h"
#include "core/gwsworldrouter.h"
#include "gwsworldroutersubsystem.generated.h"

class UGwsWorldRegistry;

DECLARE_MULTICAST_DELEGATE_TwoParams(FOnGwsWorldLoadRequested, FName /*WorldId*/, FName /*EntryPointId*/);
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnGwsWorldChanged, FName /*OldWorldId*/, FName /*NewWorldId*/);

/**
 * The only supported world switching entry point. It never calls OpenLevel directly:
 * a platform adapter listens to OnWorldLoadRequested and performs the actual load,
 * which keeps the core portable to UE6 Scene Graph.
 */
UCLASS()
class GEWUSHANHE_API UGwsWorldRouterSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Gws|World")
	bool OpenWorld(FName WorldId, FName EntryPointId, const FGwsTransitionData& TransitionData);

	UFUNCTION(BlueprintPure, Category = "Gws|World")
	FName GetCurrentWorldId() const { return RouterCore.CurrentWorldId; }

	UFUNCTION(BlueprintCallable, Category = "Gws|World")
	void SetRegistry(const UGwsWorldRegistry* InRegistry);

	UFUNCTION(BlueprintPure, Category = "Gws|World")
	bool HasRegistry() const { return Registry != nullptr; }

	FOnGwsWorldLoadRequested OnWorldLoadRequested;
	FOnGwsWorldChanged OnWorldChanged;

private:
	UPROPERTY()
	TObjectPtr<UGwsWorldRegistry> Registry = nullptr;

	/** 纯 C++ 路由核心：判定逻辑在 GwsWorldRouterCore，本类只做 Registry 引用/委托/蓝图薄壳。 */
	GwsWorldRouterCore::FCore RouterCore;
};
