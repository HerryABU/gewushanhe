// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "gwslabtypes.h"
#include "core/gwslabconfig.h"
#include "gwslabconfigsubsystem.generated.h"

/** World-scoped, data-driven lab parameters. Non-Earth values must be declared explicitly. */
UCLASS()
class GEWUSHANHE_API UGwsLabConfigSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	UFUNCTION(BlueprintCallable, Category = "Gws|Lab")
	bool GetParameters(FName WorldId, FGwsLabParameters& OutParameters) const;

	UFUNCTION(BlueprintCallable, Category = "Gws|Lab")
	void SetParameters(FName WorldId, const FGwsLabParameters& InParameters);

	UFUNCTION(BlueprintCallable, Category = "Gws|Lab")
	double GetGravity(FName WorldId) const;

	UFUNCTION(BlueprintCallable, Category = "Gws|Lab")
	void SetGravity(FName WorldId, double GravityMps2);

private:
	/** 纯 C++ 参数状态核心；本类只做 Config 读取、生命周期与蓝图薄壳。 */
	GwsLabConfigCore::FCore ConfigCore;
};
