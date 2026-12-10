// Copyright HerryABU. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "gwstypes.h"
#include "core/gwstimesystem.h"
#include "gwstimesystemsubsystem.generated.h"

/** Global UTC + Julian Day time base. World switches never reset it. */
UCLASS()
class GEWUSHANHE_API UGwsTimeSystemSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Gws|Time")
	void SetTimeAnchor(const FGwsTimeAnchor& Anchor);

	UFUNCTION(BlueprintCallable, Category = "Gws|Time")
	void Advance(double DeltaSeconds);

	UFUNCTION(BlueprintCallable, Category = "Gws|Time")
	void SetPaused(bool bInPaused);

	UFUNCTION(BlueprintPure, Category = "Gws|Time")
	double GetJulianDay() const { return TimeCore.JulianDay; }

	UFUNCTION(BlueprintPure, Category = "Gws|Time")
	double GetTimeScale() const { return TimeCore.TimeScale; }

	UFUNCTION(BlueprintPure, Category = "Gws|Time")
	bool IsPaused() const { return TimeCore.bPaused; }

private:
	/** 纯 C++ 时间核心；本类只做生命周期与蓝图薄壳。 */
	GwsTimeCore::FCore TimeCore;
};
