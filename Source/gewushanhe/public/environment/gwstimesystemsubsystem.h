// Copyright HerryABU. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "gwstypes.h"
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
	double GetJulianDay() const { return JulianDay; }

	UFUNCTION(BlueprintPure, Category = "Gws|Time")
	double GetTimeScale() const { return TimeScale; }

	UFUNCTION(BlueprintPure, Category = "Gws|Time")
	bool IsPaused() const { return bPaused; }

private:
	double JulianDay = 2460000.5;
	double TimeScale = 1.0;
	bool bPaused = false;
	bool bFollowRealTime = false;
};
