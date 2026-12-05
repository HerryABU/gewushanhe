// Copyright HerryABU. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "ui/gwsastronomywidget.h"
#include "gwsastronomygamemode.generated.h"

class ACameraActor;
class AStaticMeshActor;

/**
 * Game mode for the astronomy maps: renders Slate sliders, offers an orbitable
 * camera, and keeps a live sun marker tied to the same latitude / declination /
 * hour readouts. All trigonometry goes through FMath plus the project's
 * GwsAstronomy library; no ad-hoc math is duplicated here.
 */
UCLASS()
class GEWUSHANHE_API AGwsAstronomyGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AGwsAstronomyGameMode();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void HandleParamsChanged(float LatitudeDeg, int32 DayOfYear, float HourUtc);
	void HandleViewDrag(float DeltaYaw, float DeltaPitch);
	void HandleViewPan(float DeltaX, float DeltaY);
	void HandleViewZoom(float DeltaDistance);
	void HandleReturn();

	void UpdateCamera() const;
	void UpdateLiveSun();
	void ApplyBeam(AStaticMeshActor* Beam, const FVector& Start, const FVector& End, float Thickness) const;

	/** Pure readout helper, exposed for automation tests. */
	static FString SeasonName(int32 DayOfYear);

	TSharedPtr<SGwsAstronomyWidget> AstroWidget;

	UPROPERTY()
	TObjectPtr<ACameraActor> OrbitCamera = nullptr;

	UPROPERTY()
	TObjectPtr<AStaticMeshActor> LiveSun = nullptr;

	UPROPERTY()
	TObjectPtr<AStaticMeshActor> LiveNoonRay = nullptr;

	UPROPERTY()
	TObjectPtr<AStaticMeshActor> LiveRiseRay = nullptr;

	UPROPERTY()
	TObjectPtr<AStaticMeshActor> LiveSetRay = nullptr;

	FVector CameraFocus = FVector(0.0, 0.0, 420.0);
	float CameraDistance = 2600.0f;
	float CameraYaw = -35.0f;
	float CameraPitch = -18.0f;

	float CurrentLatitude = 39.9f;
	int32 CurrentDay = 172;
	float CurrentHour = 12.0f;
};
