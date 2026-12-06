// Copyright HerryABU. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "ui/gwsastronomywidget.h"
#include "ui/gwssubsolarwidget.h"
#include "gwsastronomygamemode.generated.h"

DECLARE_DELEGATE_OneParam(FOnGwsSubsolarLatitudeChanged, float /*LatitudeDeg*/);

class ACameraActor;
class APointLight;
class AStaticMeshActor;
class ATextRenderActor;
class UMaterialParameterCollection;

/**
 * Game mode for the astronomy maps. Two modes share the official camera actor:
 *  - diurnal: latitude / date / hour sliders, live sun and sunrise ray (all maps)
 *  - revolution (sun-earth only): month scrubber, subsolar marker on a moving
 *    earth, annual cycle chart and top / side / follow camera views
 * All trigonometry goes through FMath plus the project's GwsAstronomy library.
 */
UCLASS()
class GEWUSHANHE_API AGwsAstronomyGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AGwsAstronomyGameMode();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaSeconds) override;

	// Public so the debug console command can drive camera modes in tests.
	void SelectSubsolarView(int32 ViewId);

	// Headless visual check: -gwsshot=<path> grabs one frame after the scene
	// settles, so a screenshot can be inspected without watching the window.
	void QueueScreenshot(const FString& InPath, float DelaySeconds);

private:
	// Diurnal mode.
	void HandleParamsChanged(float LatitudeDeg, int32 DayOfYear, float HourUtc);
	void SwitchToSubsolar();
	void SwitchToDiurnal();

	// Revolution mode.
	void CollectRevolutionActors();
	void UpdateRevolution();
	void HandleSubsolarMonth(float Month);
	void HandleSubsolarSpeed(float SpeedMultiplier);
	void HandleSubsolarLayer(int32 LayerId, bool bVisible);
	void HandleSubsolarPlayToggle();
	void HandleGroundLatitude(float LatitudeDeg);
	void HandleGroundPathToggle(bool bVisible);

	// Globe picker page: a lat/long sphere you click to choose the observer
	// latitude (polar day / polar night included, hence the ±89.5 range).
	void HandleGlobePicked(float LatitudeDeg);
	void HandleGlobeEnter();
	void UpdateGlobePicker();

	// Ground observation: a gnomon whose shadow tracks the sun through the day.
	void UpdateGroundObservation(float DeltaSeconds);

	// Shared camera / helpers.
	void HandleViewDrag(float DeltaYaw, float DeltaPitch);
	void HandleViewPan(float DeltaX, float DeltaY);
	void HandleViewZoom(float DeltaDistance);
	void HandleReturn();
	void UpdateCamera() const;
	void ApplyBeam(AStaticMeshActor* Beam, const FVector& Start, const FVector& End, float Thickness) const;

	static FString SeasonName(int32 DayOfYear);
	static FString SeasonNameForMonth(float Month);
	static FString SolarTermForMonth(float Month);

	TSharedPtr<SGwsAstronomyWidget> AstroWidget;
	TSharedPtr<SGwsSubsolarWidget> SubsolarWidget;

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

	UPROPERTY()
	TObjectPtr<AStaticMeshActor> RevEarth = nullptr;

	UPROPERTY()
	TObjectPtr<AStaticMeshActor> RevSunMesh = nullptr;

	UPROPERTY()
	TObjectPtr<AStaticMeshActor> RevSubsolar = nullptr;

	UPROPERTY()
	TObjectPtr<AStaticMeshActor> RevDirectRay = nullptr;

	UPROPERTY()
	TObjectPtr<AStaticMeshActor> RevOrbitTracer = nullptr;

	UPROPERTY()
	TObjectPtr<APointLight> SunLight = nullptr;

	// Legacy SunDirection collection (kept for the editor preview / other
	// consumers); the runtime earth is now lit by a real PointLight instead.
	UPROPERTY()
	TObjectPtr<UMaterialParameterCollection> AstroMPC = nullptr;

	UPROPERTY()
	TObjectPtr<ATextRenderActor> RevSubsolarSign = nullptr;

	// Static diurnal-stage actors hidden while the moving revolution stage is
	// shown, so the sun-earth map only displays bodies that actually move.
	UPROPERTY()
	TArray<TObjectPtr<AActor>> StaticDiurnalActors;

	// Tagged revolution-stage actors grouped by the five layer toggles.
	UPROPERTY()
	TArray<TObjectPtr<AActor>> RevOrbitActors;

	UPROPERTY()
	TArray<TObjectPtr<AActor>> RevAxisActors;

	UPROPERTY()
	TArray<TObjectPtr<AActor>> RevSubsolarActors;

	UPROPERTY()
	TArray<TObjectPtr<AActor>> RevTermActors;

	UPROPERTY()
	TArray<TObjectPtr<AActor>> RevGraticuleActors;

	// Every rev-* actor, used to hide the space stage in first-person ground view.
	UPROPERTY()
	TArray<TObjectPtr<AActor>> AllRevolutionActors;

	// Obliquity plane frames belong to the earth (as in the reference HTML):
	// gold ecliptic + cyan equator. They move with the globe each frame.
	// Parallel array stores each frame's offset from the earth's start point.
	UPROPERTY()
	TArray<TObjectPtr<AActor>> ObliquityFrameActors;

	TArray<FVector> ObliquityFrameOffsets;
	FVector EarthStartPos = FVector::ZeroVector;

	// Ground observation stage (gnomon + moving sun + shadow + horizon).
	UPROPERTY()
	TObjectPtr<AStaticMeshActor> GroundSun = nullptr;

	UPROPERTY()
	TObjectPtr<AStaticMeshActor> GroundShadow = nullptr;

	UPROPERTY()
	TObjectPtr<ATextRenderActor> GroundReadout = nullptr;

	UPROPERTY()
	TObjectPtr<AStaticMeshActor> GroundRiseRay = nullptr;

	UPROPERTY()
	TObjectPtr<AStaticMeshActor> GroundNoonRay = nullptr;

	UPROPERTY()
	TObjectPtr<AStaticMeshActor> GroundSetRay = nullptr;

	UPROPERTY()
	TObjectPtr<ATextRenderActor> GroundRiseLabel = nullptr;

	UPROPERTY()
	TObjectPtr<ATextRenderActor> GroundNoonLabel = nullptr;

	UPROPERTY()
	TObjectPtr<ATextRenderActor> GroundSetLabel = nullptr;

	// Hourly sun-path markers (0..24), so the daily arc is visible and tilts
	// with latitude and season instead of looking like a due-east/west line.
	UPROPERTY()
	TArray<TObjectPtr<AActor>> GroundPathDots;

	// Big N/NE/E/... letters on the deck. Turned toward the camera every
	// frame: a fixed yaw leaves them edge-on in a first-person view.
	UPROPERTY()
	TArray<TObjectPtr<ATextRenderActor>> GroundDirLabels;

	// All ground-stage actors; hidden unless the GROUND view is active.
	UPROPERTY()
	TArray<TObjectPtr<AActor>> GroundActors;

	FVector CameraFocus = FVector(0.0, 0.0, 420.0);
	FVector TargetCameraFocus = FVector(0.0, 0.0, 420.0);
	float CameraDistance = 2600.0f;
	float TargetCameraDistance = 2600.0f;
	float CameraYaw = -35.0f;
	float TargetCameraYaw = -35.0f;
	float CameraPitch = -18.0f;
	float TargetCameraPitch = -18.0f;
	bool bCameraTransition = false;

	float CurrentLatitude = 39.9f;
	int32 CurrentDay = 172;
	float CurrentHour = 12.0f;

	bool bSunEarthLevel = false;
	bool bSubsolarMode = false;
	bool bGroundMode = false;
	bool bGlobeMode = false;
	bool bShowGroundPath = true; // SUN PATH toggle for the hourly arc markers
	float GlobePickLat = 39.9f;  // latitude chosen on the globe page
	bool bScreenshotPending = false;
	float ScreenshotCountdown = 0.0f;
	FString ScreenshotPath;
	bool bScreenshotWithUI = false;
	bool bPlaying = true;
	float CurrentSpeed = 1.0f;
	float CurrentMonth = 3.0f;
	float EarthSpinDeg = 0.0f; // local-Z spin, logged to prove the globe really turns
	FQuat EarthTiltQuat = FQuat::Identity; // fixed -23.44deg axial tilt captured at BeginPlay
	float GroundHour = 6.0f;   // 0..24, animated in ground-observation mode
	float GroundLatitude = 39.9f; // observer latitude, changed by the ground slider

	// Season/latitude-only geometry, cached and recomputed when either moves.
	// Rise/set azimuth comes from the real horizon crossing of the sun, so it is
	// never hard-coded to due east or due west.
	double GroundGeomDecl = 999.0;
	double GroundGeomLat = 999.0;
	bool bGroundGeomBuilt = false;
	bool bGroundHasCrossing = true;
	double GroundRiseAz = 90.0;
	double GroundSetAz = 270.0;
	double GroundNoonAlt = 0.0;
	double GroundNoonAz = 180.0;
	FString LastGroundInfo;
	int32 CurrentView = 0;
};
