// Copyright HerryABU. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "gwstypes.h"
#include "core/gwsdoorcore.h"
#include "gwsdoorcoresubsystem.generated.h"

DECLARE_MULTICAST_DELEGATE_OneParam(FOnGwsDoorRegistered, const FGwsDoorSpec&);

/** Shared door core for entry / shanhe-scroll / gate / city-gate / portal / anchor. */
UCLASS()
class GEWUSHANHE_API UGwsDoorCoreSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Gws|Door")
	bool RegisterDoor(const FGwsDoorSpec& Spec);

	UFUNCTION(BlueprintCallable, Category = "Gws|Door")
	bool TryGetDoor(FName DoorId, FGwsDoorSpec& OutSpec) const;

	UFUNCTION(BlueprintCallable, Category = "Gws|Door")
	bool CanTraverse(FName DoorId, FName CurrentWorldId) const;

	UFUNCTION(BlueprintPure, Category = "Gws|Door")
	int32 GetDoorCount() const { return GwsDoorCore::GetDoorCount(Core); }

	UFUNCTION(BlueprintPure, Category = "Gws|Door")
	int32 GetPortalCount() const;

	UFUNCTION(BlueprintCallable, Category = "Gws|Door")
	bool LoadDoorsFromJsonFile(const FString& FilePath, FString& OutError);

	static bool ParseDoorIndexJson(const FString& JsonText, TArray<FGwsDoorSpec>& OutDoors, FString& OutError);

	FOnGwsDoorRegistered OnDoorRegistered;

private:
	/** 纯 C++ 核心状态：全部判定逻辑在 GwsDoorCore，本类只做生命周期/蓝图/委托薄壳。 */
	GwsDoorCore::FCore Core;
};
