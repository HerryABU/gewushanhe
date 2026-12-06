// Copyright HerryABU. All Rights Reserved.

#include "ui/gwsastronomygamemode.h"

#include "Camera/CameraActor.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/PointLight.h"
#include "Engine/TextRenderActor.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialParameterCollection.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "environment/gwsastronomy.h"
#include "ui/gwsentrygamemode.h"

namespace
{
	constexpr double EarthRadius = 190.0;
	constexpr double EarthCenterZ = 420.0;

	// Revolution stage; keep in sync with fill-special-levels.py.
	constexpr double AxialTiltDeg = 23.44;
	constexpr double RevSunX = -4200.0;
	constexpr double RevSunY = 0.0;
	constexpr double RevSunZ = 520.0;
	constexpr double RevOrbitA = 1500.0;
	constexpr double RevOrbitB = 1380.0;
	constexpr double RevEarthRadius = 190.0;
	const FVector RevSunPos(RevSunX, RevSunY, RevSunZ);

	// Ground-observation stage; keep in sync with fill-special-levels.py.
	const FVector GroundOrigin(2600.0, 2600.0, 520.0);
	constexpr double GroundRadius = 620.0;
	constexpr double GnomonHeight = 260.0;

	// The observer latitude reaches past both polar circles (66.56 deg) on
	// purpose: polar day and polar night only exist above them.
	constexpr double MaxObserverLatitude = 89.5;

	// 8-point compass label for an azimuth counted clockwise from north.
	const TCHAR* Compass8(double AzimuthDeg)
	{
		static const TCHAR* Names[] = {
			TEXT("N"), TEXT("NE"), TEXT("E"), TEXT("SE"),
			TEXT("S"), TEXT("SW"), TEXT("W"), TEXT("NW"), TEXT("N") };
		return Names[FMath::Clamp(FMath::RoundToInt(AzimuthDeg / 45.0), 0, 8)];
	}

	// A latitude/declination pair has a real sunrise and sunset unless the sun
	// stays above (polar day) or below (polar night) the horizon all day.
	bool HasHorizonCrossing(double LatitudeDeg, double DeclinationDeg)
	{
		const double LatRad = FMath::DegreesToRadians(LatitudeDeg);
		const double DecRad = FMath::DegreesToRadians(DeclinationDeg);
		const double HorizonRad = FMath::DegreesToRadians(90.833);
		const double CosHourAngle = (FMath::Cos(HorizonRad) - FMath::Sin(LatRad) * FMath::Sin(DecRad))
			/ (FMath::Cos(LatRad) * FMath::Cos(DecRad));
		return FMath::Abs(CosHourAngle) <= 1.0;
	}

	UStaticMesh* LoadMeshSafe(const TCHAR* Path)
	{
		return LoadObject<UStaticMesh>(nullptr, Path);
	}

	UMaterialInterface* LoadMaterialSafe(const TCHAR* Path)
	{
		return LoadObject<UMaterialInterface>(nullptr, Path);
	}
}

AGwsAstronomyGameMode::AGwsAstronomyGameMode()
{
	bStartPlayersAsSpectators = true;
	PrimaryActorTick.bCanEverTick = true;
}

FString AGwsAstronomyGameMode::SeasonName(int32 DayOfYear)
{
	if (DayOfYear >= 80 && DayOfYear <= 84)
	{
		return TEXT("SPRING EQUINOX / 春分");
	}
	if (DayOfYear >= 170 && DayOfYear <= 175)
	{
		return TEXT("SUMMER SOLSTICE / 夏至");
	}
	if (DayOfYear >= 265 && DayOfYear <= 270)
	{
		return TEXT("AUTUMN EQUINOX / 秋分");
	}
	if (DayOfYear >= 354 || DayOfYear <= 4)
	{
		return TEXT("WINTER SOLSTICE / 冬至");
	}
	if (DayOfYear > 84 && DayOfYear < 170)
	{
		return TEXT("SPRING / 春季");
	}
	if (DayOfYear > 175 && DayOfYear < 265)
	{
		return TEXT("SUMMER / 夏季");
	}
	if (DayOfYear > 270 && DayOfYear < 354)
	{
		return TEXT("AUTUMN / 秋季");
	}
	return TEXT("WINTER / 冬季");
}

void AGwsAstronomyGameMode::BeginPlay()
{
	Super::BeginPlay();
	if (!GetWorld())
	{
		return;
	}

	const FString LevelName = UGameplayStatics::GetCurrentLevelName(this);
	bSunEarthLevel = LevelName.Contains(TEXT("sun-earth"));

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	// Official UE camera actor; the orbit target is updated in pure FMath.
	OrbitCamera = GetWorld()->SpawnActor<ACameraActor>(
		ACameraActor::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);
	if (OrbitCamera)
	{
		OrbitCamera->Tags.Add(FName(TEXT("GwsAstroInteractive")));
		UpdateCamera();
		if (APlayerController* PlayerController = UGameplayStatics::GetPlayerController(this, 0))
		{
			PlayerController->SetViewTarget(OrbitCamera);
			PlayerController->bShowMouseCursor = true;
			PlayerController->SetInputMode(FInputModeUIOnly());
		}
	}

	// The sun-earth map opens on the revolution / subsolar-point stage. Other
	// astronomy maps keep the original diurnal observation deck.
	if (bSunEarthLevel)
	{
		CollectRevolutionActors();
		// The ground-observation deck is a separate teaching stage; keep it
		// hidden until the GROUND view is selected so the orbit view is clean.
		for (AActor* Actor : GroundActors)
		{
			if (Actor)
			{
				Actor->SetActorHiddenInGame(true);
			}
		}
		AstroMPC = LoadObject<UMaterialParameterCollection>(
			nullptr, TEXT("/Game/models/materials/MPC-astro.MPC-astro"));
		for (AActor* Actor : StaticDiurnalActors)
		{
			if (Actor)
			{
				Actor->SetActorHiddenInGame(true);
			}
		}
		SubsolarWidget = SNew(SGwsSubsolarWidget)
			.OnMonthChanged(FOnGwsSubsolarMonthChanged::CreateUObject(this, &AGwsAstronomyGameMode::HandleSubsolarMonth))
			.OnSpeedChanged(FOnGwsSubsolarSpeedChanged::CreateUObject(this, &AGwsAstronomyGameMode::HandleSubsolarSpeed))
			.OnGroundLatitudeChanged(FOnGwsSubsolarLatitudeChanged::CreateUObject(this, &AGwsAstronomyGameMode::HandleGroundLatitude))
			.OnLayerChanged(FOnGwsSubsolarLayerChanged::CreateUObject(this, &AGwsAstronomyGameMode::HandleSubsolarLayer))
			.OnViewSelected(FOnGwsSubsolarViewSelected::CreateUObject(this, &AGwsAstronomyGameMode::SelectSubsolarView))
			.OnPlayToggled(FOnGwsSubsolarPlayToggled::CreateUObject(this, &AGwsAstronomyGameMode::HandleSubsolarPlayToggle))
			.OnReturn(FOnGwsSubsolarReturn::CreateUObject(this, &AGwsAstronomyGameMode::HandleReturn))
			.OnToDiurnal(FOnGwsSubsolarToDiurnal::CreateUObject(this, &AGwsAstronomyGameMode::SwitchToDiurnal))
			.OnGroundPathToggled(FOnGwsGlobePathToggled::CreateUObject(this, &AGwsAstronomyGameMode::HandleGroundPathToggle))
			.OnGlobeLatitudePicked(FOnGwsGlobeLatPicked::CreateUObject(this, &AGwsAstronomyGameMode::HandleGlobePicked))
			.OnGlobeEnter(FOnGwsGlobeEnter::CreateUObject(this, &AGwsAstronomyGameMode::HandleGlobeEnter))
			.OnViewDrag(FOnGwsAstroViewDrag::CreateUObject(this, &AGwsAstronomyGameMode::HandleViewDrag))
			.OnViewPan(FOnGwsAstroViewPan::CreateUObject(this, &AGwsAstronomyGameMode::HandleViewPan))
			.OnViewZoom(FOnGwsAstroViewZoom::CreateUObject(this, &AGwsAstronomyGameMode::HandleViewZoom));
		if (GEngine && GEngine->GameViewport)
		{
			GEngine->GameViewport->AddViewportWidgetContent(SubsolarWidget.ToSharedRef());
		}
		bSubsolarMode = true;
		CameraFocus = TargetCameraFocus = RevSunPos;
		CameraYaw = TargetCameraYaw = 0.0f;
		CameraPitch = TargetCameraPitch = -88.0f;
		CameraDistance = TargetCameraDistance = 2900.0f;
		UpdateCamera();
		UpdateRevolution();
		// Verification hooks: "-gwsground" boots into the gnomon stage and
		// "-gwslat=39.9" overrides the observer latitude for headless checks.
		float LatOverride = GroundLatitude;
		if (FParse::Value(FCommandLine::Get(), TEXT("gwslat="), LatOverride))
		{
			GroundLatitude = FMath::Clamp(LatOverride,
				static_cast<float>(-MaxObserverLatitude), static_cast<float>(MaxObserverLatitude));
			SubsolarWidget->SetLatitude(GroundLatitude);
		}
		float MonthOverride = CurrentMonth;
		if (FParse::Value(FCommandLine::Get(), TEXT("gwsmonth="), MonthOverride))
		{
			HandleSubsolarMonth(FMath::Clamp(MonthOverride, 3.0f, 15.0f));
		}
		if (FParse::Param(FCommandLine::Get(), TEXT("gwsglobe")))
		{
			SelectSubsolarView(4);
		}
		float PickOverride = 0.0f;
		if (FParse::Value(FCommandLine::Get(), TEXT("gwspick="), PickOverride))
		{
			// Headless stand-in for a click on the globe page.
			HandleGlobePicked(PickOverride);
		}
		if (FParse::Param(FCommandLine::Get(), TEXT("gwsground")))
		{
			SelectSubsolarView(3);
		}
		int32 SunPathOverride = 1;
		if (FParse::Value(FCommandLine::Get(), TEXT("gwssunpath="), SunPathOverride))
		{
			// Headless stand-in for the SUN PATH button / LAYERS checkbox.
			HandleGroundPathToggle(SunPathOverride != 0);
		}
		FString ShotPath;
		if (FParse::Value(FCommandLine::Get(), TEXT("gwsshot="), ShotPath))
		{
			bScreenshotWithUI = FParse::Param(FCommandLine::Get(), TEXT("gwsshotui"));
			QueueScreenshot(ShotPath, 1.5f);
		}
		const bool bEarthMovable = RevEarth && RevEarth->GetRootComponent()
			&& RevEarth->GetRootComponent()->GetMobility() == EComponentMobility::Movable;
		const bool bLightMovable = SunLight && SunLight->GetRootComponent()
			&& SunLight->GetRootComponent()->GetMobility() == EComponentMobility::Movable;
		UE_LOG(LogTemp, Display, TEXT("GwsAstro READY mode=revolution earth=%d(%s) marker=%d ray=%d stage=%d hidden_static=%d mpc=%d ground=%d/%d/%d earth_movable=%d light_movable=%d light_actor=%s"),
			RevEarth ? 1 : 0, RevEarth ? *RevEarth->GetName() : TEXT("none"),
			RevSubsolar ? 1 : 0, RevDirectRay ? 1 : 0,
			RevOrbitActors.Num(), StaticDiurnalActors.Num(), AstroMPC ? 1 : 0,
			GroundActors.Num(), GroundSun ? 1 : 0, GroundReadout ? 1 : 0,
			bEarthMovable ? 1 : 0, bLightMovable ? 1 : 0,
			SunLight ? *SunLight->GetName() : TEXT("none"));
		return;
	}

	// Live overlay geometry on the same observation deck as the static demo.
	UStaticMesh* Sphere = LoadMeshSafe(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	UStaticMesh* Cube = LoadMeshSafe(TEXT("/Engine/BasicShapes/Cube.Cube"));
	UMaterialInterface* SunMaterial = LoadMaterialSafe(TEXT("/Game/models/materials/M-astro-sun.M-astro-sun"));
	UMaterialInterface* NoonMaterial = LoadMaterialSafe(TEXT("/Game/models/materials/M-astro-ecliptic.M-astro-ecliptic"));
	UMaterialInterface* RiseMaterial = LoadMaterialSafe(TEXT("/Game/models/materials/M-astro-meridian.M-astro-meridian"));
	UMaterialInterface* SetMaterial = LoadMaterialSafe(TEXT("/Game/models/materials/M-astro-graticule-tropic.M-astro-graticule-tropic"));

	const auto SpawnMesh = [this, &SpawnParams](UStaticMesh* Mesh, UMaterialInterface* Material, const TCHAR* Tag) -> AStaticMeshActor*
	{
		if (!Mesh)
		{
			return nullptr;
		}
		AStaticMeshActor* Actor = GetWorld()->SpawnActor<AStaticMeshActor>(
			AStaticMeshActor::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);
		if (!Actor)
		{
			return nullptr;
		}
		Actor->GetStaticMeshComponent()->SetStaticMesh(Mesh);
		if (Material)
		{
			Actor->GetStaticMeshComponent()->SetMaterial(0, Material);
		}
		Actor->Tags.Add(FName(TEXT("GwsAstroInteractive")));
		Actor->Tags.Add(FName(Tag));
		return Actor;
	};

	LiveSun = SpawnMesh(Sphere, SunMaterial, TEXT("live-sun"));
	if (LiveSun)
	{
		LiveSun->SetActorScale3D(FVector(1.6f));
	}
	LiveNoonRay = SpawnMesh(Cube, NoonMaterial, TEXT("live-noon-ray"));
	LiveRiseRay = SpawnMesh(Cube, RiseMaterial, TEXT("live-rise-ray"));
	LiveSetRay = SpawnMesh(Cube, SetMaterial, TEXT("live-set-ray"));

	AstroWidget = SNew(SGwsAstronomyWidget)
		.OnParamsChanged(FOnGwsAstroParamsChanged::CreateUObject(this, &AGwsAstronomyGameMode::HandleParamsChanged))
		.OnViewDrag(FOnGwsAstroViewDrag::CreateUObject(this, &AGwsAstronomyGameMode::HandleViewDrag))
		.OnViewPan(FOnGwsAstroViewPan::CreateUObject(this, &AGwsAstronomyGameMode::HandleViewPan))
		.OnViewZoom(FOnGwsAstroViewZoom::CreateUObject(this, &AGwsAstronomyGameMode::HandleViewZoom))
		.OnReturn(FOnGwsAstroReturn::CreateUObject(this, &AGwsAstronomyGameMode::HandleReturn))
		.OnToSubsolar(FOnGwsAstroToSubsolar::CreateUObject(this, &AGwsAstronomyGameMode::SwitchToSubsolar));

	if (GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->AddViewportWidgetContent(AstroWidget.ToSharedRef());
	}

	HandleParamsChanged(CurrentLatitude, CurrentDay, CurrentHour);
	UE_LOG(LogTemp, Display, TEXT("GwsAstro READY widget=%d sun=%d rays=%d/%d/%d"),
		AstroWidget.IsValid() ? 1 : 0, LiveSun ? 1 : 0,
		LiveNoonRay ? 1 : 0, LiveRiseRay ? 1 : 0, LiveSetRay ? 1 : 0);
}

void AGwsAstronomyGameMode::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (AstroWidget.IsValid() && GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(AstroWidget.ToSharedRef());
	}
	if (SubsolarWidget.IsValid() && GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(SubsolarWidget.ToSharedRef());
	}
	AstroWidget.Reset();
	SubsolarWidget.Reset();
	Super::EndPlay(EndPlayReason);
}

void AGwsAstronomyGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (bScreenshotPending)
	{
		ScreenshotCountdown -= DeltaSeconds;
		if (ScreenshotCountdown <= 0.0f)
		{
			bScreenshotPending = false;
			// bShowUI=false captures the 3D scene only, which is what the
			// pixel probe wants for a horizon check; the globe page is pure
			// Slate, so it needs -gwsshotui to be visible at all.
			FScreenshotRequest::RequestScreenshot(ScreenshotPath, bScreenshotWithUI, false);
			UE_LOG(LogTemp, Display, TEXT("GwsAstro SHOT %s ui=%d"),
				*ScreenshotPath, bScreenshotWithUI ? 1 : 0);
		}
	}

	if (bGroundMode)
	{
		UpdateGroundObservation(DeltaSeconds);
		return;
	}

	if (bSubsolarMode)
	{
		// Both bodies are alive: the sun spins on its axis and the earth turns
		// on its tilted pole while travelling along the orbit.
		if (RevSunMesh)
		{
			RevSunMesh->AddActorLocalRotation(FRotator(0.0f, DeltaSeconds * 6.0f, 0.0f));
		}
		// Self-rotation is independent of revolution speed: even paused, the
		// globe keeps turning so the earth is visibly alive. 24 deg/s = 15 s/turn.
		if (RevEarth)
		{
			// Compose the spin as a quaternion ABOUT THE TILTED LOCAL Z axis.
			// Repeated AddActorLocalRotation(FRotator) decomposes back to Euler
			// angles every frame and can roll the pole over time ("earth lying
			// down" in the follow view). Holding the initial -23.44deg tilt
			// quaternion fixed keeps the pole direction constant in space.
			EarthSpinDeg = FMath::Fmod(EarthSpinDeg + DeltaSeconds * 24.0f, 360.0f);
			const FQuat SpinQuat(FVector::UpVector, FMath::DegreesToRadians(EarthSpinDeg));
			RevEarth->SetActorRotation(EarthTiltQuat * SpinQuat);
		}
		if (bPlaying && FMath::Abs(CurrentSpeed) > 0.001f)
		{
			// One full year in ~19 s at 1x (0.63 months/s) so revolution is
			// obvious on screen, not just in the log.
			CurrentMonth += DeltaSeconds * 0.63f * CurrentSpeed;
			// Wrap in both directions: forward past 15 -> 3, reverse below 3 -> 15.
			if (CurrentMonth > 15.0f)
			{
				CurrentMonth -= 12.0f;
			}
			else if (CurrentMonth < 3.0f)
			{
				CurrentMonth += 12.0f;
			}
			if (SubsolarWidget.IsValid())
			{
				SubsolarWidget->SetMonth(CurrentMonth);
			}
			UpdateRevolution();
		}
		// Follow view: hard-lock the camera onto the earth every frame. A
		// VInterpTo chase can never catch a continuously moving target, which
		// left the globe drifting off-centre or showing its dark back side.
		if (CurrentView == 2 && RevEarth)
		{
			const FVector EarthNow = RevEarth->GetActorLocation();
			const FVector ToSun = (RevSunPos - EarthNow).GetSafeNormal();
			// Sit on the sunward side, slightly above, looking back at the
			// earth: the lit hemisphere and the subsolar marker face the camera.
			const FVector CamPos = EarthNow + ToSun * 760.0f + FVector(0.0, 0.0, 230.0f);
			OrbitCamera->SetActorLocation(CamPos);
			OrbitCamera->SetActorRotation((EarthNow - CamPos).Rotation());
			bCameraTransition = false;
		}
	}

	// Globe page keeps tracking the season so the polar-day / polar-night bands
	// follow the month slider live.
	if (bGlobeMode)
	{
		UpdateGlobePicker();
	}

	if (bCameraTransition)
	{
		CameraFocus = FMath::VInterpTo(CameraFocus, TargetCameraFocus, DeltaSeconds, 3.0f);
		CameraYaw = FMath::FInterpTo(CameraYaw, TargetCameraYaw, DeltaSeconds, 3.0f);
		CameraPitch = FMath::FInterpTo(CameraPitch, TargetCameraPitch, DeltaSeconds, 3.0f);
		CameraDistance = FMath::FInterpTo(CameraDistance, TargetCameraDistance, DeltaSeconds, 3.0f);
		UpdateCamera();
		if (CurrentView != 2
			&& FVector::Dist(CameraFocus, TargetCameraFocus) < 5.0f
			&& FMath::Abs(CameraYaw - TargetCameraYaw) < 0.2f
			&& FMath::Abs(CameraPitch - TargetCameraPitch) < 0.2f
			&& FMath::Abs(CameraDistance - TargetCameraDistance) < 5.0f)
		{
			bCameraTransition = false;
		}
	}
}

void AGwsAstronomyGameMode::UpdateGroundObservation(float DeltaSeconds)
{
	// Local solar time advances ~2 h per second: a full sunrise-to-sunset cycle
	// in ~12 s, so the sun visibly rises, peaks and sets with a sweeping shadow.
	GroundHour += DeltaSeconds * 2.0f;
	if (GroundHour >= 24.0f)
	{
		GroundHour -= 24.0f;
	}

	const double LatitudeDeg = GroundLatitude;
	// Declination follows the live revolution month so the ground view and the
	// orbital view agree on the season.
	const int32 DayOfYear = 80 + FMath::RoundToInt((CurrentMonth - 3.0) * 365.0 / 12.0);
	const FDateTime DayStart = FDateTime(2025, 1, 1) + FTimespan::FromDays(DayOfYear - 1);
	const double DayStartJd = GwsAstronomy::JulianDateFromUtc(DayStart);
	const double JulianDay = DayStartJd + GroundHour / 24.0;
	const double DeclDeg = GwsAstronomy::ComputeSolarDeclinationDeg(JulianDay);
	const FGwsSunState Sun = GwsAstronomy::ComputeSun(JulianDay, LatitudeDeg, 0.0, 0.0);

	const double AltRad = FMath::DegreesToRadians(Sun.ElevationDeg);
	const double AzRad = FMath::DegreesToRadians(Sun.AzimuthDeg);
	// Horizontal from north: +Y = north, +X = east; vertical +Z.
	const FVector SunDir(
		FMath::Cos(AltRad) * FMath::Sin(AzRad),
		FMath::Cos(AltRad) * FMath::Cos(AzRad),
		FMath::Sin(AltRad));

	if (GroundSun)
	{
		GroundSun->SetActorLocation(GroundOrigin + SunDir * GroundRadius);
		// Polar night: the sun stays below the horizon all day, so it must not
		// be drawn hanging underneath the deck.
		GroundSun->SetActorHiddenInGame(Sun.ElevationDeg <= -0.6);
	}

	// Season/latitude geometry only. The rise/set azimuth is read off the sun
	// itself at the moment it crosses the horizon, so it tracks latitude and
	// declination instead of being pinned to due east / due west. Recomputed
	// whenever either input moves, which also refreshes the daily arc markers.
	if (!bGroundGeomBuilt
		|| FMath::Abs(DeclDeg - GroundGeomDecl) > 0.02
		|| FMath::Abs(LatitudeDeg - GroundGeomLat) > 0.01)
	{
		GroundGeomDecl = DeclDeg;
		GroundGeomLat = LatitudeDeg;
		bGroundGeomBuilt = true;
		bGroundHasCrossing = HasHorizonCrossing(LatitudeDeg, DeclDeg);

		if (bGroundHasCrossing)
		{
			const FGwsSunState AtRise = GwsAstronomy::ComputeSun(
				DayStartJd + Sun.SunriseUtcHours / 24.0, LatitudeDeg, 0.0, 0.0);
			const FGwsSunState AtSet = GwsAstronomy::ComputeSun(
				DayStartJd + Sun.SunsetUtcHours / 24.0, LatitudeDeg, 0.0, 0.0);
			GroundRiseAz = AtRise.AzimuthDeg;
			GroundSetAz = AtSet.AzimuthDeg;
		}

		// Noon = the day's highest sun, sampled so it matches what the sphere
		// actually does rather than an idealised 90 - |lat - decl| shortcut.
		double BestAlt = -90.0;
		double BestAz = 180.0;
		constexpr int32 NoonSamples = 48;
		for (int32 Step = 0; Step <= NoonSamples; ++Step)
		{
			const FGwsSunState Sample = GwsAstronomy::ComputeSun(
				DayStartJd + static_cast<double>(Step) / NoonSamples, LatitudeDeg, 0.0, 0.0);
			if (Sample.ElevationDeg > BestAlt)
			{
				BestAlt = Sample.ElevationDeg;
				BestAz = Sample.AzimuthDeg;
			}
		}
		GroundNoonAlt = BestAlt;
		GroundNoonAz = BestAz;

		// Daily arc: one marker per hour, so the tilted path across the sky is
		// visible and clearly not a vertical circle over the east-west line.
		for (int32 Index = 0; Index < GroundPathDots.Num(); ++Index)
		{
			AActor* Dot = GroundPathDots[Index];
			if (!Dot)
			{
				continue;
			}
			const FGwsSunState Sample = GwsAstronomy::ComputeSun(
				DayStartJd + static_cast<double>(Index) / 24.0, LatitudeDeg, 0.0, 0.0);
			const double SampleAltRad = FMath::DegreesToRadians(Sample.ElevationDeg);
			const double SampleAzRad = FMath::DegreesToRadians(Sample.AzimuthDeg);
			const FVector SampleDir(
				FMath::Cos(SampleAltRad) * FMath::Sin(SampleAzRad),
				FMath::Cos(SampleAltRad) * FMath::Cos(SampleAzRad),
				FMath::Sin(SampleAltRad));
			const bool bVisible = Sample.ElevationDeg > -2.0;
			Dot->SetActorHiddenInGame(!bVisible || !bShowGroundPath);
			if (bVisible)
			{
				Dot->SetActorLocation(GroundOrigin + SampleDir * (GroundRadius * 0.94));
			}
		}
	}

	const double RiseAz = GroundRiseAz;
	const double SetAz = GroundSetAz;
	const double NoonAlt = GroundNoonAlt;
	const double NoonAz = GroundNoonAz;
	const TCHAR* RiseCompass = bGroundHasCrossing ? Compass8(RiseAz) : TEXT("--");
	const TCHAR* SetCompass = bGroundHasCrossing ? Compass8(SetAz) : TEXT("--");
	// Signed offset from the cardinal due-east / due-west point, measured
	// towards north: azimuth grows clockwise from north, so a rise azimuth
	// below 90 means the sun comes up NORTH of due east (and vice versa).
	const double RiseNorth = 90.0 - RiseAz;
	const double SetNorth = SetAz - 270.0;
	const auto FlatDir = [](double AzimuthDeg) -> FVector
	{
		const double Rad = FMath::DegreesToRadians(AzimuthDeg);
		return FVector(FMath::Sin(Rad), FMath::Cos(Rad), 0.0);
	};
	const FVector NoonDir(
		FMath::Cos(FMath::DegreesToRadians(NoonAlt)) * FMath::Sin(FMath::DegreesToRadians(NoonAz)),
		FMath::Cos(FMath::DegreesToRadians(NoonAlt)) * FMath::Cos(FMath::DegreesToRadians(NoonAz)),
		FMath::Sin(FMath::DegreesToRadians(NoonAlt)));

	ApplyBeam(GroundRiseRay, GroundOrigin, GroundOrigin + FlatDir(RiseAz) * GroundRadius, 0.030f);
	ApplyBeam(GroundSetRay, GroundOrigin, GroundOrigin + FlatDir(SetAz) * GroundRadius, 0.030f);
	ApplyBeam(GroundNoonRay, GroundOrigin, GroundOrigin + NoonDir * GroundRadius, 0.030f);
	// Polar day / polar night have no rise or set azimuth at all: hide the two
	// guides instead of leaving stale arrows aimed at yesterday's bearing.
	if (GroundRiseRay)
	{
		GroundRiseRay->SetActorHiddenInGame(!bGroundHasCrossing);
	}
	if (GroundSetRay)
	{
		GroundSetRay->SetActorHiddenInGame(!bGroundHasCrossing);
	}
	const auto PlaceLabel = [](ATextRenderActor* Label, const FVector& Point, const FString& Text)
	{
		if (!Label)
		{
			return;
		}
		Label->SetActorLocation(Point + FVector(0.0, 0.0, 45.0));
		Label->GetTextRender()->SetText(FText::FromString(Text));
	};
	PlaceLabel(GroundRiseLabel, GroundOrigin + FlatDir(RiseAz) * (GroundRadius + 70.0),
		bGroundHasCrossing
			? FString::Printf(TEXT("RISE %s %.0f  %.0f%s of E"), RiseCompass, RiseAz,
				FMath::Abs(RiseNorth), RiseNorth >= 0.0 ? TEXT("N") : TEXT("S"))
			: FString(TEXT("RISE -- polar")));
	PlaceLabel(GroundSetLabel, GroundOrigin + FlatDir(SetAz) * (GroundRadius + 70.0),
		bGroundHasCrossing
			? FString::Printf(TEXT("SET %s %.0f  %.0f%s of W"), SetCompass, SetAz,
				FMath::Abs(SetNorth), SetNorth >= 0.0 ? TEXT("N") : TEXT("S"))
			: FString(TEXT("SET -- polar")));
	PlaceLabel(GroundNoonLabel, GroundOrigin + NoonDir * (GroundRadius * 0.72),
		FString::Printf(TEXT("NOON %.1f"), NoonAlt));
	if (GroundRiseLabel)
	{
		GroundRiseLabel->SetActorHiddenInGame(!bGroundHasCrossing);
	}
	if (GroundSetLabel)
	{
		GroundSetLabel->SetActorHiddenInGame(!bGroundHasCrossing);
	}

	// Compass letters face the camera. A TextRender's glyph plane points along
	// the actor's local +X, so aiming +X at the eye keeps "N" readable no
	// matter where the first-person eye stands or how the view is dragged.
	const FVector EyePos = OrbitCamera ? OrbitCamera->GetActorLocation() : GroundOrigin;
	for (ATextRenderActor* DirLabel : GroundDirLabels)
	{
		if (!DirLabel)
		{
			continue;
		}
		const FVector ToEye = EyePos - DirLabel->GetActorLocation();
		if (!ToEye.IsNearlyZero())
		{
			DirLabel->SetActorRotation(ToEye.Rotation());
		}
	}

	// Shadow lies on the pale deck opposite the sun's horizontal projection.
	// It is a wide dark slab so the sweeping shadow is actually visible.
	if (GroundShadow)
	{
		const FVector Flat(-SunDir.X, -SunDir.Y, 0.0);
		const bool bAboveHorizon = Sun.ElevationDeg > 0.5;
		const double ShadowLen = bAboveHorizon
			? FMath::Min(GroundRadius * 0.92, GnomonHeight / FMath::Tan(FMath::Max(AltRad, 0.05)))
			: GroundRadius * 0.92;
		const FVector ShadowFlat = Flat.GetSafeNormal();
		GroundShadow->SetActorHiddenInGame(!bAboveHorizon);
		// Cube is 100 long along X; centre sits half a length out, thickness
		// 22 so its bottom rests exactly on the deck top (z = GroundOrigin.Z).
		GroundShadow->SetActorLocation(GroundOrigin + ShadowFlat * (ShadowLen * 0.5) + FVector(0, 0, 11.0));
		GroundShadow->SetActorRotation(ShadowFlat.Rotation());
		GroundShadow->SetActorScale3D(FVector(static_cast<float>(ShadowLen / 100.0), 0.70f, 0.22f));
	}

	if (GroundReadout)
	{
		const int32 Hour = FMath::FloorToInt(static_cast<float>(GroundHour));
		const int32 Minute = FMath::FloorToInt(static_cast<float>((GroundHour - Hour) * 60.0f));
		const TCHAR* Phase = Sun.ElevationDeg <= 0.0f
			? TEXT("NIGHT")
			: (Sun.AzimuthDeg < 180.0 ? TEXT("AM") : TEXT("PM"));
		const TCHAR* Hemisphere = LatitudeDeg >= 0.0 ? TEXT("N") : TEXT("S");
		const FString RiseText = bGroundHasCrossing
			? FString::Printf(TEXT("%s %.0f (%.0f%s)"), RiseCompass, RiseAz,
				FMath::Abs(RiseNorth), RiseNorth >= 0.0 ? TEXT("N") : TEXT("S"))
			: FString(TEXT("polar"));
		const FString SetText = bGroundHasCrossing
			? FString::Printf(TEXT("%s %.0f (%.0f%s)"), SetCompass, SetAz,
				FMath::Abs(SetNorth), SetNorth >= 0.0 ? TEXT("N") : TEXT("S"))
			: FString(TEXT("polar"));
		const FString Text = FString::Printf(
			TEXT("%02d:%02d %s  ALT %.1f deg  AZ %.1f deg\nLAT %.1f%s  DECL %.1f  NOON %.1f\nRISE %s  SET %s"),
			Hour, Minute, Phase, Sun.ElevationDeg, Sun.AzimuthDeg,
			FMath::Abs(LatitudeDeg), Hemisphere, DeclDeg, NoonAlt, *RiseText, *SetText);
		GroundReadout->GetTextRender()->SetText(FText::FromString(Text));
	}

	// Mirror the same numbers into the Slate panel: a deck-level TextRender can
	// sit outside a first-person view, and the latitude/season difference is the
	// whole point of this mode.
	// View azimuth for the compass rose: actor yaw 0 looks along +X, which is
	// due east (azimuth 90), so the bearing is yaw + 90.
	const double ViewAzimuth = FMath::Fmod(
		static_cast<double>(CameraYaw) + 450.0, 360.0);
	if (SubsolarWidget.IsValid())
	{
		const int32 Hour = FMath::FloorToInt(static_cast<float>(GroundHour));
		const int32 Minute = FMath::FloorToInt(static_cast<float>((GroundHour - Hour) * 60.0f));
		const TCHAR* Hemisphere = LatitudeDeg >= 0.0 ? TEXT("N") : TEXT("S");
		const FString Info = FString::Printf(
			TEXT("%02d:%02d   高度角 %.1f°   方位角 %.1f°   正午 %.1f°\n")
			TEXT("纬度 %.1f°%s   赤纬 %.1f°\n")
			TEXT("日出 %s %.0f°（正东偏%s %.0f°）   日落 %s %.0f°（正西偏%s %.0f°）"),
			Hour, Minute, Sun.ElevationDeg, Sun.AzimuthDeg, NoonAlt,
			FMath::Abs(LatitudeDeg), Hemisphere, DeclDeg,
			RiseCompass, RiseAz, RiseNorth >= 0.0 ? TEXT("北") : TEXT("南"), FMath::Abs(RiseNorth),
			SetCompass, SetAz, SetNorth >= 0.0 ? TEXT("北") : TEXT("南"), FMath::Abs(SetNorth));
		if (Info != LastGroundInfo)
		{
			LastGroundInfo = Info;
			SubsolarWidget->SetGroundInfo(Info);
		}
		SubsolarWidget->SetCompassState(static_cast<float>(Sun.AzimuthDeg),
			static_cast<float>(RiseAz), static_cast<float>(SetAz),
			static_cast<float>(ViewAzimuth), bGroundHasCrossing);
	}

	UE_LOG(LogTemp, Display,
		TEXT("GwsAstro GROUND lat=%.1f hour=%.2f alt=%.1f az=%.1f decl=%.1f noon=%.1f noon_az=%.1f rise=%s %.0f north_of_east=%.0f set=%s %.0f north_of_west=%.0f path=%d cross=%d view=%.0f"),
		LatitudeDeg, GroundHour, Sun.ElevationDeg, Sun.AzimuthDeg, DeclDeg, NoonAlt, NoonAz,
		RiseCompass, RiseAz, RiseNorth, SetCompass, SetAz, SetNorth,
		GroundPathDots.Num(), bGroundHasCrossing ? 1 : 0, ViewAzimuth);
}

void AGwsAstronomyGameMode::QueueScreenshot(const FString& InPath, float DelaySeconds)
{
	ScreenshotPath = InPath;
	ScreenshotCountdown = DelaySeconds;
	bScreenshotPending = true;
}

void AGwsAstronomyGameMode::HandleGroundLatitude(float LatitudeDeg)
{
	GroundLatitude = FMath::Clamp(LatitudeDeg,
		static_cast<float>(-MaxObserverLatitude), static_cast<float>(MaxObserverLatitude));
	GlobePickLat = GroundLatitude;
	if (bGroundMode)
	{
		UpdateGroundObservation(0.0f);
	}
	if (bGlobeMode)
	{
		UpdateGlobePicker();
	}
	UE_LOG(LogTemp, Display, TEXT("GwsAstro LAT %.1f (ground observer)"), GroundLatitude);
}

/* -------------------------------------------------------------- globe page -- */

void AGwsAstronomyGameMode::HandleGlobePicked(float LatitudeDeg)
{
	// A click on the globe sets the observer latitude; ±89.5 keeps the point
	// strictly inside the polar circles so the click target stays clickable.
	GlobePickLat = FMath::Clamp(LatitudeDeg,
		static_cast<float>(-MaxObserverLatitude), static_cast<float>(MaxObserverLatitude));
	if (SubsolarWidget.IsValid())
	{
		SubsolarWidget->SetLatitude(GlobePickLat);
	}
	UpdateGlobePicker();
	UE_LOG(LogTemp, Display, TEXT("GwsAstro GLOBE pick lat=%.1f"), GlobePickLat);
}

void AGwsAstronomyGameMode::HandleGlobeEnter()
{
	// Entering the ground stage from the globe page: commit the picked
	// latitude first so the deck boots at the clicked parallel.
	GroundLatitude = GlobePickLat;
	if (SubsolarWidget.IsValid())
	{
		SubsolarWidget->SetLatitude(GroundLatitude);
	}
	SelectSubsolarView(3);
}

void AGwsAstronomyGameMode::UpdateGlobePicker()
{
	if (!SubsolarWidget.IsValid())
	{
		return;
	}
	const int32 DayOfYear = 80 + FMath::RoundToInt((CurrentMonth - 3.0) * 365.0 / 12.0);
	const FDateTime Date = FDateTime(2025, 1, 1) + FTimespan::FromDays(DayOfYear - 1);
	const double Declination = GwsAstronomy::ComputeSolarDeclinationDeg(
		GwsAstronomy::JulianDateFromUtc(Date));
	SubsolarWidget->SetGlobeState(static_cast<float>(Declination), GlobePickLat);
}


/* ------------------------------------------------------- revolution mode -- */

void AGwsAstronomyGameMode::CollectRevolutionActors()
{
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		AActor* Actor = *It;
		if (!Actor)
		{
			continue;
		}

		// Authoring-time assets were Static/Stationary, which keeps transforms
		// in logs but prevents the renderer from moving them or applying
		// dynamic light. Force runtime mobility on every stage actor, light
		// included, before collecting / attaching anything.
		if (Actor->ActorHasTag(FName(TEXT("GwsSpecialFiller"))))
		{
			TArray<USceneComponent*> SceneComponents;
			Actor->GetComponents(SceneComponents);
			for (USceneComponent* Component : SceneComponents)
			{
				if (Component && Component->GetMobility() != EComponentMobility::Movable)
				{
					Component->SetMobility(EComponentMobility::Movable);
				}
			}
		}

		// Hide the original static observation deck while the moving stage is
		// active: the sun-earth map then shows only bodies that actually move.
		if (Actor->ActorHasTag(FName(TEXT("GwsSpecialFiller"))))
		{
			bool bRevolution = false;
			bool bKeepVisible = false;
			for (const FName& TagName : Actor->Tags)
			{
				const FString Tag = TagName.ToString();
				if (Tag.StartsWith(TEXT("rev-")))
				{
					bRevolution = true;
				}
				if (Tag == TEXT("sun-light") || Tag == TEXT("skylight") || Tag == TEXT("player-start")
					|| Tag.StartsWith(TEXT("ground-")))
				{
					bKeepVisible = true;
				}
			}
			if (!bRevolution && !bKeepVisible)
			{
				StaticDiurnalActors.Add(Actor);
			}
		}

		if (Actor->ActorHasTag(FName(TEXT("sun-light"))))
		{
			SunLight = Cast<APointLight>(Actor);
		}

		for (const FName& TagName : Actor->Tags)
		{
			const FString Tag = TagName.ToString();
			if (Tag.StartsWith(TEXT("rev-"))
				&& !AllRevolutionActors.ContainsByPredicate(
					[Actor](const TObjectPtr<AActor>& Item) { return Item == Actor; }))
			{
				AllRevolutionActors.Add(Actor);
			}
			// Ground-stage actors are tagged "ground-*", not "rev-*": check
			// them before the revolution-prefix filter, otherwise the ground
			// view never finds its sun / shadow / readout.
			if (Tag.StartsWith(TEXT("ground-")))
			{
				if (!GroundActors.ContainsByPredicate(
					[Actor](const TObjectPtr<AActor>& Item) { return Item == Actor; }))
				{
					GroundActors.Add(Actor);
				}
				if (Tag == TEXT("ground-sun"))
				{
					GroundSun = Cast<AStaticMeshActor>(Actor);
				}
				else if (Tag == TEXT("ground-shadow"))
				{
					GroundShadow = Cast<AStaticMeshActor>(Actor);
				}
				else if (Tag == TEXT("ground-readout"))
				{
					GroundReadout = Cast<ATextRenderActor>(Actor);
				}
				else if (Tag == TEXT("ground-rise-ray"))
				{
					GroundRiseRay = Cast<AStaticMeshActor>(Actor);
				}
				else if (Tag == TEXT("ground-noon-ray"))
				{
					GroundNoonRay = Cast<AStaticMeshActor>(Actor);
				}
				else if (Tag == TEXT("ground-set-ray"))
				{
					GroundSetRay = Cast<AStaticMeshActor>(Actor);
				}
				else if (Tag == TEXT("ground-rise-label"))
				{
					GroundRiseLabel = Cast<ATextRenderActor>(Actor);
				}
				else if (Tag == TEXT("ground-noon-label"))
				{
					GroundNoonLabel = Cast<ATextRenderActor>(Actor);
				}
				else if (Tag == TEXT("ground-set-label"))
				{
					GroundSetLabel = Cast<ATextRenderActor>(Actor);
				}
				else if (Tag.StartsWith(TEXT("ground-dir-label-")))
				{
					// N / NE / E / ... letters around the deck. Rotated toward
					// the camera in UpdateGroundObservation.
					if (ATextRenderActor* DirLabel = Cast<ATextRenderActor>(Actor))
					{
						GroundDirLabels.Add(DirLabel);
					}
				}
				else if (Tag.StartsWith(TEXT("ground-path-")))
				{
					// "ground-path-00" .. "ground-path-24": one marker per hour.
					const int32 DotIndex = FCString::Atoi(*Tag.RightChop(12));
					if (DotIndex >= 0 && DotIndex < 32)
					{
						if (GroundPathDots.Num() <= DotIndex)
						{
							GroundPathDots.SetNum(DotIndex + 1);
						}
						GroundPathDots[DotIndex] = Actor;
					}
				}
				continue;
			}
			if (!Tag.StartsWith(TEXT("rev-")))
			{
				continue;
			}
			if (Tag == TEXT("rev-earth"))
			{
				RevEarth = Cast<AStaticMeshActor>(Actor);
			}
			else if (Tag == TEXT("rev-sun"))
			{
				RevSunMesh = Cast<AStaticMeshActor>(Actor);
			}
			else if (Tag == TEXT("rev-orbit-tracer"))
			{
				RevOrbitTracer = Cast<AStaticMeshActor>(Actor);
			}
			else if (Tag == TEXT("rev-subsolar-sign"))
			{
				RevSubsolarSign = Cast<ATextRenderActor>(Actor);
				RevSubsolarActors.Add(Actor);
			}
			else if (Tag == TEXT("rev-subsolar"))
			{
				RevSubsolar = Cast<AStaticMeshActor>(Actor);
				RevSubsolarActors.Add(Actor);
			}
			else if (Tag == TEXT("rev-direct-ray"))
			{
				RevDirectRay = Cast<AStaticMeshActor>(Actor);
				RevSubsolarActors.Add(Actor);
			}
			else if (Tag == TEXT("rev-earth-axis"))
			{
				RevAxisActors.Add(Actor);
			}
			else if (Tag.StartsWith(TEXT("rev-ecliptic-r-")) || Tag.StartsWith(TEXT("rev-equator-r-"))
				|| Tag == TEXT("rev-obliquity"))
			{
				// Obliquity frames are earth-bound but must NOT inherit the
				// globe's spin (the ecliptic plane is fixed in space), so we
				// translate them by the earth's orbit delta each frame instead
				// of attaching them as children.
				ObliquityFrameActors.Add(Actor);
			}
			else if (Tag.StartsWith(TEXT("rev-orbit-")) || Tag.StartsWith(TEXT("rev-ecliptic-"))
				|| Tag.StartsWith(TEXT("rev-equator-")))
			{
				RevOrbitActors.Add(Actor);
			}
			else if (Tag.StartsWith(TEXT("rev-term-")))
			{
				RevTermActors.Add(Actor);
			}
			else if (Tag.StartsWith(TEXT("rev-graticule-")) || Tag.StartsWith(TEXT("rev-meridian-"))
				|| Tag.StartsWith(TEXT("rev-label-")))
			{
				RevGraticuleActors.Add(Actor);
			}
		}
	}

	// Graticule, surface labels and the axis are children of the earth so the
	// whole globe rig travels with it. KeepWorldTransform preserves the exact
	// positions authored by the scene script.
	if (RevEarth)
	{
		for (AActor* Actor : RevGraticuleActors)
		{
			if (Actor)
			{
				Actor->AttachToActor(RevEarth, FAttachmentTransformRules::KeepWorldTransform);
			}
		}
		for (AActor* Actor : RevAxisActors)
		{
			if (Actor && Actor->ActorHasTag(FName(TEXT("rev-earth-axis"))))
			{
				Actor->AttachToActor(RevEarth, FAttachmentTransformRules::KeepWorldTransform);
			}
		}
		// Record the earth's start point and fixed axial-tilt quaternion. Spin
		// is later applied as a local-Z quaternion product so the pole never
		// rolls over; obliquity frames slide with orbit but not with spin.
		EarthStartPos = RevEarth->GetActorLocation();
		EarthTiltQuat = RevEarth->GetActorQuat();
		for (AActor* Frame : ObliquityFrameActors)
		{
			ObliquityFrameOffsets.Add(Frame ? Frame->GetActorLocation() - EarthStartPos : FVector::ZeroVector);
		}
	}
}

FString AGwsAstronomyGameMode::SeasonNameForMonth(float Month)
{
	if (Month >= 3.0f && Month < 6.0f)
	{
		return TEXT("SPRING / 春");
	}
	if (Month >= 6.0f && Month < 9.0f)
	{
		return TEXT("SUMMER / 夏");
	}
	if (Month >= 9.0f && Month < 12.0f)
	{
		return TEXT("AUTUMN / 秋");
	}
	return TEXT("WINTER / 冬");
}

FString AGwsAstronomyGameMode::SolarTermForMonth(float Month)
{
	// The big readout is an INTERVAL, not a fuzzy single-term guess. A ±0.08
	// month tolerance used to announce "春分" before the slider actually
	// reached it; showing "春分 到 夏至" is honest for the whole interval.
	const float Wrapped = Month > 12.0f ? Month - 12.0f : Month;
	if (Wrapped >= 3.0f && Wrapped < 6.0f)
	{
		return TEXT("春分 到 夏至 / SPRING EQUINOX to SUMMER SOLSTICE");
	}
	if (Wrapped >= 6.0f && Wrapped < 9.0f)
	{
		return TEXT("夏至 到 秋分 / SUMMER SOLSTICE to AUTUMN EQUINOX");
	}
	if (Wrapped >= 9.0f && Wrapped < 12.0f)
	{
		return TEXT("秋分 到 冬至 / AUTUMN EQUINOX to WINTER SOLSTICE");
	}
	return TEXT("冬至 到 春分 / WINTER SOLSTICE to SPRING EQUINOX");
}

void AGwsAstronomyGameMode::UpdateRevolution()
{
	if (!SubsolarWidget.IsValid())
	{
		return;
	}

	// Elliptic orbit: 3=spring equinox, 6=summer solstice, 9=autumn, 12=winter.
	const double Phase = (CurrentMonth - 3.0) / 12.0 * 2.0 * PI;
	const FVector EarthPos(
		RevSunX + RevOrbitA * FMath::Cos(Phase),
		RevSunY - RevOrbitB * FMath::Sin(Phase),
		RevSunZ);
	if (RevEarth)
	{
		RevEarth->SetActorLocation(EarthPos);
	}

	// Obliquity plane frames travel with the earth (translation only, no spin).
	for (int32 i = 0; i < ObliquityFrameActors.Num(); ++i)
	{
		if (ObliquityFrameActors[i] && i < ObliquityFrameOffsets.Num())
		{
			ObliquityFrameActors[i]->SetActorLocation(EarthPos + ObliquityFrameOffsets[i]);
		}
	}

	const FVector SunDirection = (RevSunPos - EarthPos).GetSafeNormal();

	// The self-lit earth material reads this world-space direction from the
	// material parameter collection. Updating it here means the terminator
	// follows the real earth<->sun line at every orbit position, with no
	// dependence on scene lights (which used to blow out the day side).
	if (AstroMPC)
	{
		UKismetMaterialLibrary::SetVectorParameterValue(this, AstroMPC,
			FName(TEXT("SunDirection")),
			FLinearColor(SunDirection.X, SunDirection.Y, SunDirection.Z, 1.0f));
	}

	// The earth's roll is -23.44 deg, so its pole (local +Z) points +Y.
	const double TiltRad = FMath::DegreesToRadians(AxialTiltDeg);
	const FVector PoleAxis(0.0, FMath::Sin(TiltRad), FMath::Cos(TiltRad));

	// Official date conversion + the project astronomy library give the
	// published declination. Building the marker direction from that same
	// value keeps the red marker and the on-screen readout in exact agreement.
	const int32 DayOfYear = 80 + FMath::RoundToInt((CurrentMonth - 3.0) * 365.0 / 12.0);
	const FDateTime Date = FDateTime(2025, 1, 1) + FTimespan::FromDays(DayOfYear - 1);
	const double Declination = GwsAstronomy::ComputeSolarDeclinationDeg(
		GwsAstronomy::JulianDateFromUtc(Date));
	const double DeclinationRad = FMath::DegreesToRadians(Declination);
	const FVector EquatorProjection = (SunDirection
		- PoleAxis * FVector::DotProduct(SunDirection, PoleAxis)).GetSafeNormal();
	const FVector SubsolarDirection = (EquatorProjection * FMath::Cos(DeclinationRad)
		+ PoleAxis * FMath::Sin(DeclinationRad)).GetSafeNormal();
	const FVector SubsolarPos = EarthPos + SubsolarDirection * (RevEarthRadius + 2.0);
	if (RevSubsolar)
	{
		RevSubsolar->SetActorLocation(SubsolarPos);
	}
	ApplyBeam(RevDirectRay, RevSunPos, SubsolarPos, 0.07f);

	// Point light at the sun is at the exact focus, so the sunward hemisphere
	// is physically lit from any orbit position. Verify its location matches.
	if (SunLight)
	{
		const float Dist = FVector::Dist(SunLight->GetActorLocation(), RevSunPos);
		UE_LOG(LogTemp, Display, TEXT("GwsAstro LIGHT point_at_sun dist=%.1f (want 0)"), Dist);
	}
	if (RevOrbitTracer)
	{
		RevOrbitTracer->SetActorLocation(EarthPos);
	}
	if (RevSubsolarSign)
	{
		RevSubsolarSign->SetActorLocation(SubsolarPos + FVector(-120.0, -220.0, 150.0));
	}

	const double MarkerLatitude = FMath::RadiansToDegrees(FMath::Asin(
		FMath::Clamp(FVector::DotProduct(SubsolarDirection, PoleAxis), -1.0, 1.0)));
	// +1 means the subsolar surface normal points straight at the sun, so the
	// point light at the sun centre lights this face, not the far hemisphere.
	const float FaceLit = FVector::DotProduct(
		SubsolarDirection, (RevSunPos - SubsolarPos).GetSafeNormal());
	if (FMath::IsNearlyEqual(static_cast<double>(CurrentMonth), 3.0, 0.02))
	{
		UE_LOG(LogTemp, Display, TEXT("GwsAstro FACE sunward normal·tolight=%.3f (want +1)"), FaceLit);
	}

	const FString SubsolarText = Declination > 0.05
		? FString::Printf(TEXT("N %.2f deg (sunward)"), Declination)
		: (Declination < -0.05 ? FString::Printf(TEXT("S %.2f deg (sunward)"), -Declination)
			: TEXT("EQUATOR 0.00 deg"));

	FGwsSubsolarReadout Readout;
	Readout.MonthText = FString::Printf(TEXT("%02d / 12  D%03d"),
		CurrentMonth > 12.0f ? FMath::RoundToInt(CurrentMonth) - 12 : FMath::RoundToInt(CurrentMonth),
		DayOfYear);
	Readout.TermText = SolarTermForMonth(CurrentMonth);
	Readout.SeasonText = SeasonNameForMonth(CurrentMonth);
	Readout.SubsolarText = SubsolarText;
	Readout.DistanceText = FString::Printf(TEXT("%.3f AU (demo ellipse)"),
		RevEarth ? FVector::Dist(RevSunPos, EarthPos) / ((RevOrbitA + RevOrbitB) * 0.5) : 1.0);
	Readout.SpeedText = FString::Printf(TEXT("%.2f x mean (Kepler II)"),
		((RevOrbitA + RevOrbitB) * 0.5) / FMath::Max(1.0, FVector::Dist(RevSunPos, EarthPos)));
	SubsolarWidget->SetReadout(Readout);

	if (CurrentView == 2)
	{
		TargetCameraFocus = EarthPos;
	}

	const FVector PoleWorld = RevEarth
		? RevEarth->GetActorQuat().RotateVector(FVector::UpVector).GetSafeNormal()
		: FVector::UpVector;
	UE_LOG(LogTemp, Display, TEXT("GwsAstro REV month=%.2f term=%s decl=%.2f marker_lat=%.2f earth=(%.0f,%.0f,%.0f) spin=%.1f pole=(%.2f,%.2f,%.2f) marker=%d sun=(%.2f,%.2f,%.2f) mpc=%d"),
		CurrentMonth, *Readout.TermText, Declination, MarkerLatitude,
		EarthPos.X, EarthPos.Y, EarthPos.Z, EarthSpinDeg,
		PoleWorld.X, PoleWorld.Y, PoleWorld.Z,
		RevSubsolar ? 1 : 0, SunDirection.X, SunDirection.Y, SunDirection.Z, AstroMPC ? 1 : 0);
}

void AGwsAstronomyGameMode::HandleSubsolarMonth(float Month)
{
	CurrentMonth = Month;
	UpdateRevolution();
}

void AGwsAstronomyGameMode::HandleSubsolarSpeed(float SpeedMultiplier)
{
	// Negative runs the seasons backwards; zero pauses the orbit.
	CurrentSpeed = FMath::Clamp(SpeedMultiplier, -3.0f, 3.0f);
	UE_LOG(LogTemp, Display, TEXT("GwsAstro SPEED %.2fx (%s)"),
		CurrentSpeed, CurrentSpeed < 0.0f ? TEXT("reverse") : (CurrentSpeed > 0.0f ? TEXT("forward") : TEXT("pause")));
}

void AGwsAstronomyGameMode::HandleSubsolarLayer(int32 LayerId, bool bVisible)
{
	// Layer 5 is the ground-stage hourly sun path, not a revolution layer.
	if (LayerId == 5)
	{
		HandleGroundPathToggle(bVisible);
		return;
	}
	const TArray<TObjectPtr<AActor>>* Groups[] = {
		&RevOrbitActors, &RevAxisActors, &RevSubsolarActors, &RevTermActors, &RevGraticuleActors
	};
	if (LayerId < 0 || LayerId >= 5)
	{
		return;
	}
	for (AActor* Actor : *Groups[LayerId])
	{
		if (Actor)
		{
			Actor->SetActorHiddenInGame(!bVisible);
		}
	}
}

void AGwsAstronomyGameMode::HandleGroundPathToggle(bool bVisible)
{
	// The hourly markers are placed by UpdateGroundObservation, but toggling
	// only flips visibility: the geometry cache stays valid, so the switch is
	// instant and does not recompute the whole day arc.
	bShowGroundPath = bVisible;
	for (AActor* Dot : GroundPathDots)
	{
		if (Dot)
		{
			Dot->SetActorHiddenInGame(!bVisible);
		}
	}
	// Keep the panel button label in sync with the LAYERS checkbox: both drive
	// the same state, so neither can show a stale "shown/hidden" caption.
	if (SubsolarWidget.IsValid())
	{
		SubsolarWidget->SetGroundPathVisible(bVisible);
	}
	UE_LOG(LogTemp, Display, TEXT("GwsAstro SUNPATH visible=%d dots=%d"),
		bVisible ? 1 : 0, GroundPathDots.Num());
}

void AGwsAstronomyGameMode::HandleSubsolarPlayToggle()
{
	bPlaying = !bPlaying;
	if (SubsolarWidget.IsValid())
	{
		SubsolarWidget->SetPlaying(bPlaying);
	}
}

void AGwsAstronomyGameMode::SelectSubsolarView(int32 ViewId)
{
	CurrentView = ViewId;
	if (ViewId == 4)
	{
		// Globe picker: a full-screen Slate page (lat/long sphere you click to
		// choose an observer latitude). Every 3D stage is hidden so the page
		// reads as one clean globe, not as an orbit view with an overlay.
		bGroundMode = false;
		bGlobeMode = true;
		GlobePickLat = GroundLatitude;
		for (AActor* Actor : GroundActors)
		{
			if (Actor)
			{
				Actor->SetActorHiddenInGame(true);
			}
		}
		for (AActor* Actor : AllRevolutionActors)
		{
			if (Actor)
			{
				Actor->SetActorHiddenInGame(true);
			}
		}
		for (AActor* Actor : StaticDiurnalActors)
		{
			if (Actor)
			{
				Actor->SetActorHiddenInGame(true);
			}
		}
		CameraFocus = TargetCameraFocus = GroundOrigin + FVector(0.0, 0.0, 5200.0);
		CameraYaw = TargetCameraYaw = 0.0f;
		CameraPitch = TargetCameraPitch = -6.0f;
		CameraDistance = TargetCameraDistance = 2400.0f;
		bCameraTransition = false;
		UpdateCamera();
		if (SubsolarWidget.IsValid())
		{
			SubsolarWidget->SetGroundMode(false);
			SubsolarWidget->SetGlobeMode(true);
			SubsolarWidget->SetLatitude(GlobePickLat);
		}
		UpdateGlobePicker();
		UE_LOG(LogTemp, Display, TEXT("GwsAstro GLOBE page pick=%.1f month=%.2f"),
			GlobePickLat, CurrentMonth);
		return;
	}
	bGlobeMode = false;
	if (SubsolarWidget.IsValid())
	{
		SubsolarWidget->SetGlobeMode(false);
	}
	if (ViewId == 3)
	{
		// Ground observation: fly to the gnomon deck and animate local solar time.
		bGroundMode = true;
		// Season/latitude geometry is recomputed on entry, and the clock starts a
		// little before the real sunrise so the first thing visible is the sun
		// coming up at its true azimuth for this latitude and season - not at a
		// hard-coded due-east point.
		bGroundGeomBuilt = false;
		GroundHour = 6.0f;
		{
			const int32 EntryDay = 80 + FMath::RoundToInt((CurrentMonth - 3.0) * 365.0 / 12.0);
			const double EntryJd = GwsAstronomy::JulianDateFromUtc(
				FDateTime(2025, 1, 1) + FTimespan::FromDays(EntryDay - 1));
			const FGwsSunState EntrySun = GwsAstronomy::ComputeSun(EntryJd, GroundLatitude, 0.0, 0.0);
			if (HasHorizonCrossing(GroundLatitude, EntrySun.DeclinationDeg))
			{
				GroundHour = static_cast<float>(FMath::Fmod(EntrySun.SunriseUtcHours + 23.6, 24.0));
			}
		}
		if (SubsolarWidget.IsValid())
		{
			SubsolarWidget->SetGroundMode(true);
			SubsolarWidget->SetLatitude(GroundLatitude);
		}
		// Hide the whole space stage: ground view must be an eye-level scene,
		// not an overview of the orbit floating in space.
		for (AActor* Actor : AllRevolutionActors)
		{
			if (Actor)
			{
				Actor->SetActorHiddenInGame(true);
			}
		}
		for (AActor* Actor : GroundActors)
		{
			if (Actor)
			{
				Actor->SetActorHiddenInGame(false);
			}
		}
		// Stand west-southwest of the gnomon and look east toward the sunrise
		// horizon. CameraDistance=1 keeps this first-person, not orbital.
		const FVector Eye = GroundOrigin + FVector(-420.0, -140.0, 210.0);
		CameraFocus = TargetCameraFocus = Eye;
		CameraYaw = TargetCameraYaw = 0.0f;
		CameraPitch = TargetCameraPitch = -4.0f;
		CameraDistance = TargetCameraDistance = 1.0f;
		bCameraTransition = false;
		UpdateCamera();
		UpdateGroundObservation(0.0f);
		UE_LOG(LogTemp, Display, TEXT("GwsAstro GROUND actors=%d sun=%d shadow=%d readout=%d rays=%d/%d/%d labels=%d/%d/%d path=%d dir=%d sunpath=%d start_hour=%.2f"),
			GroundActors.Num(), GroundSun ? 1 : 0, GroundShadow ? 1 : 0, GroundReadout ? 1 : 0,
			GroundRiseRay ? 1 : 0, GroundNoonRay ? 1 : 0, GroundSetRay ? 1 : 0,
			GroundRiseLabel ? 1 : 0, GroundNoonLabel ? 1 : 0, GroundSetLabel ? 1 : 0,
			GroundPathDots.Num(), GroundDirLabels.Num(), bShowGroundPath ? 1 : 0, GroundHour);
		return;
	}
	bGroundMode = false;
	if (SubsolarWidget.IsValid())
	{
		SubsolarWidget->SetGroundMode(false);
	}
	for (AActor* Actor : GroundActors)
	{
		if (Actor)
		{
			Actor->SetActorHiddenInGame(true);
		}
	}
	for (AActor* Actor : AllRevolutionActors)
	{
		if (Actor)
		{
			Actor->SetActorHiddenInGame(false);
		}
	}
	switch (ViewId)
	{
	case 0: // Top-down on the orbital plane.
		TargetCameraFocus = RevSunPos;
		TargetCameraYaw = 0.0f;
		TargetCameraPitch = -88.0f;
		TargetCameraDistance = 2900.0f;
		break;
	case 1: // Side view of the obliquity rings.
		TargetCameraFocus = RevSunPos;
		TargetCameraYaw = -90.0f;
		TargetCameraPitch = -6.0f;
		TargetCameraDistance = 4200.0f;
		break;
	case 2: // Follow the earth along its orbit.
	default:
		TargetCameraFocus = RevEarth ? RevEarth->GetActorLocation() : RevSunPos;
		TargetCameraYaw = -35.0f;
		TargetCameraPitch = -16.0f;
		TargetCameraDistance = 820.0f;
		break;
	}
	bCameraTransition = true;
}

void AGwsAstronomyGameMode::SwitchToSubsolar()
{
	if (!bSunEarthLevel || bSubsolarMode)
	{
		return;
	}
	if (AstroWidget.IsValid() && GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(AstroWidget.ToSharedRef());
	}
	if (!SubsolarWidget.IsValid())
	{
		SubsolarWidget = SNew(SGwsSubsolarWidget)
			.OnMonthChanged(FOnGwsSubsolarMonthChanged::CreateUObject(this, &AGwsAstronomyGameMode::HandleSubsolarMonth))
			.OnSpeedChanged(FOnGwsSubsolarSpeedChanged::CreateUObject(this, &AGwsAstronomyGameMode::HandleSubsolarSpeed))
			.OnGroundLatitudeChanged(FOnGwsSubsolarLatitudeChanged::CreateUObject(this, &AGwsAstronomyGameMode::HandleGroundLatitude))
			.OnLayerChanged(FOnGwsSubsolarLayerChanged::CreateUObject(this, &AGwsAstronomyGameMode::HandleSubsolarLayer))
			.OnViewSelected(FOnGwsSubsolarViewSelected::CreateUObject(this, &AGwsAstronomyGameMode::SelectSubsolarView))
			.OnPlayToggled(FOnGwsSubsolarPlayToggled::CreateUObject(this, &AGwsAstronomyGameMode::HandleSubsolarPlayToggle))
			.OnReturn(FOnGwsSubsolarReturn::CreateUObject(this, &AGwsAstronomyGameMode::HandleReturn))
			.OnToDiurnal(FOnGwsSubsolarToDiurnal::CreateUObject(this, &AGwsAstronomyGameMode::SwitchToDiurnal))
			.OnGroundPathToggled(FOnGwsGlobePathToggled::CreateUObject(this, &AGwsAstronomyGameMode::HandleGroundPathToggle))
			.OnGlobeLatitudePicked(FOnGwsGlobeLatPicked::CreateUObject(this, &AGwsAstronomyGameMode::HandleGlobePicked))
			.OnGlobeEnter(FOnGwsGlobeEnter::CreateUObject(this, &AGwsAstronomyGameMode::HandleGlobeEnter))
			.OnViewDrag(FOnGwsAstroViewDrag::CreateUObject(this, &AGwsAstronomyGameMode::HandleViewDrag))
			.OnViewPan(FOnGwsAstroViewPan::CreateUObject(this, &AGwsAstronomyGameMode::HandleViewPan))
			.OnViewZoom(FOnGwsAstroViewZoom::CreateUObject(this, &AGwsAstronomyGameMode::HandleViewZoom));
	}
	if (GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->AddViewportWidgetContent(SubsolarWidget.ToSharedRef());
	}
	bSubsolarMode = true;
	bGroundMode = false;
	bGlobeMode = false;
	if (SubsolarWidget.IsValid())
	{
		SubsolarWidget->SetGlobeMode(false);
	}
	for (AActor* Actor : GroundActors)
	{
		if (Actor)
		{
			Actor->SetActorHiddenInGame(true);
		}
	}
	for (AActor* Actor : StaticDiurnalActors)
	{
		if (Actor)
		{
			Actor->SetActorHiddenInGame(true);
		}
	}
	for (AActor* Actor : RevOrbitActors)
	{
		if (Actor)
		{
			Actor->SetActorHiddenInGame(false);
		}
	}
	for (AActor* Actor : RevGraticuleActors)
	{
		if (Actor)
		{
			Actor->SetActorHiddenInGame(false);
		}
	}
	for (AActor* Actor : RevAxisActors)
	{
		if (Actor)
		{
			Actor->SetActorHiddenInGame(false);
		}
	}
	for (AActor* Actor : RevTermActors)
	{
		if (Actor)
		{
			Actor->SetActorHiddenInGame(false);
		}
	}
	if (RevEarth)
	{
		RevEarth->SetActorHiddenInGame(false);
	}
	if (RevSunMesh)
	{
		RevSunMesh->SetActorHiddenInGame(false);
	}
	UpdateRevolution();
	SelectSubsolarView(0);
}

void AGwsAstronomyGameMode::SwitchToDiurnal()
{
	if (!bSubsolarMode)
	{
		return;
	}
	if (SubsolarWidget.IsValid() && GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(SubsolarWidget.ToSharedRef());
	}
	if (!AstroWidget.IsValid())
	{
		AstroWidget = SNew(SGwsAstronomyWidget)
			.OnParamsChanged(FOnGwsAstroParamsChanged::CreateUObject(this, &AGwsAstronomyGameMode::HandleParamsChanged))
			.OnViewDrag(FOnGwsAstroViewDrag::CreateUObject(this, &AGwsAstronomyGameMode::HandleViewDrag))
			.OnViewPan(FOnGwsAstroViewPan::CreateUObject(this, &AGwsAstronomyGameMode::HandleViewPan))
			.OnViewZoom(FOnGwsAstroViewZoom::CreateUObject(this, &AGwsAstronomyGameMode::HandleViewZoom))
			.OnReturn(FOnGwsAstroReturn::CreateUObject(this, &AGwsAstronomyGameMode::HandleReturn))
			.OnToSubsolar(FOnGwsAstroToSubsolar::CreateUObject(this, &AGwsAstronomyGameMode::SwitchToSubsolar));
	}
	if (GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->AddViewportWidgetContent(AstroWidget.ToSharedRef());
	}
	bSubsolarMode = false;
	bGroundMode = false;
	bGlobeMode = false;
	if (SubsolarWidget.IsValid())
	{
		SubsolarWidget->SetGlobeMode(false);
	}
	CurrentView = -1;
	for (AActor* Actor : GroundActors)
	{
		if (Actor)
		{
			Actor->SetActorHiddenInGame(true);
		}
	}
	for (AActor* Actor : StaticDiurnalActors)
	{
		if (Actor)
		{
			Actor->SetActorHiddenInGame(false);
		}
	}
	for (AActor* Actor : RevOrbitActors)
	{
		if (Actor)
		{
			Actor->SetActorHiddenInGame(true);
		}
	}
	for (AActor* Actor : RevSubsolarActors)
	{
		if (Actor)
		{
			Actor->SetActorHiddenInGame(true);
		}
	}
	for (AActor* Actor : RevGraticuleActors)
	{
		if (Actor)
		{
			Actor->SetActorHiddenInGame(true);
		}
	}
	for (AActor* Actor : RevAxisActors)
	{
		if (Actor)
		{
			Actor->SetActorHiddenInGame(true);
		}
	}
	for (AActor* Actor : RevTermActors)
	{
		if (Actor)
		{
			Actor->SetActorHiddenInGame(true);
		}
	}
	if (RevEarth)
	{
		RevEarth->SetActorHiddenInGame(true);
	}
	if (RevSunMesh)
	{
		RevSunMesh->SetActorHiddenInGame(true);
	}
	TargetCameraFocus = FVector(0.0, 0.0, EarthCenterZ);
	TargetCameraYaw = -35.0f;
	TargetCameraPitch = -18.0f;
	TargetCameraDistance = 2600.0f;
	bCameraTransition = true;
	HandleParamsChanged(CurrentLatitude, CurrentDay, CurrentHour);
}

void AGwsAstronomyGameMode::UpdateCamera() const
{
	if (!OrbitCamera)
	{
		return;
	}
	const FRotator ViewRotation(CameraPitch, CameraYaw, 0.0f);
	OrbitCamera->SetActorLocation(CameraFocus - ViewRotation.Vector() * CameraDistance);
	OrbitCamera->SetActorRotation(ViewRotation);
}

void AGwsAstronomyGameMode::HandleViewDrag(float DeltaYaw, float DeltaPitch)
{
	// Manual drag overrides the scripted top / side / follow transition.
	bCameraTransition = false;
	CurrentView = -1;
	CameraYaw = FRotator::NormalizeAxis(CameraYaw + DeltaYaw);
	CameraPitch = FMath::Clamp(CameraPitch + DeltaPitch, -89.0f, 89.0f);
	UpdateCamera();
}

void AGwsAstronomyGameMode::HandleViewPan(float DeltaX, float DeltaY)
{
	bCameraTransition = false;
	CurrentView = -1;
	const FRotator ViewRotation(CameraPitch, CameraYaw, 0.0f);
	const FRotationMatrix Axes(ViewRotation);
	const FVector Right = Axes.GetUnitAxis(EAxis::Y);
	const FVector Up = Axes.GetUnitAxis(EAxis::Z);
	const float Scale = CameraDistance * 0.0014f;
	CameraFocus += Right * (-DeltaX * Scale) + Up * (DeltaY * Scale);
	UpdateCamera();
}

void AGwsAstronomyGameMode::HandleViewZoom(float DeltaDistance)
{
	bCameraTransition = false;
	CameraDistance = FMath::Clamp(CameraDistance + DeltaDistance, 400.0f, 12000.0f);
	UpdateCamera();
}

void AGwsAstronomyGameMode::ApplyBeam(AStaticMeshActor* Beam, const FVector& Start, const FVector& End, float Thickness) const
{
	if (!Beam)
	{
		return;
	}
	const FVector Delta = End - Start;
	const float Length = Delta.Size();
	if (Length < KINDA_SMALL_NUMBER)
	{
		return;
	}
	Beam->SetActorLocation((Start + End) * 0.5f);
	Beam->SetActorRotation(Delta.Rotation());
	Beam->SetActorScale3D(FVector(Length / 100.0f, Thickness, Thickness));
}

void AGwsAstronomyGameMode::HandleParamsChanged(float LatitudeDeg, int32 DayOfYear, float HourUtc)
{
	CurrentLatitude = LatitudeDeg;
	CurrentDay = DayOfYear;
	CurrentHour = HourUtc;

	// Derive JD from an official FDateTime so the displayed date and the
	// astronomy library always agree (2025 day 172 is the summer solstice).
	const FDateTime ObservationDate = FDateTime(2025, 1, 1)
		+ FTimespan::FromDays(static_cast<double>(DayOfYear - 1) + HourUtc / 24.0);
	const double JulianDay = GwsAstronomy::JulianDateFromUtc(ObservationDate);
	const double Declination = GwsAstronomy::ComputeSolarDeclinationDeg(JulianDay);
	const double NoonAltitude = 90.0 - FMath::Abs(LatitudeDeg - Declination);
	const FGwsSunState Sun = GwsAstronomy::ComputeSun(JulianDay, LatitudeDeg, 0.0, 0.0);

	// sin(amplitude) = sin(declination) / cos(latitude); azimuth from north.
	const double LatitudeRad = FMath::DegreesToRadians(LatitudeDeg);
	const double DeclinationRad = FMath::DegreesToRadians(Declination);
	const double Amplitude = FMath::RadiansToDegrees(
		FMath::Asin(FMath::Clamp(FMath::Sin(DeclinationRad) / FMath::Cos(LatitudeRad), -1.0, 1.0)));
	const double RiseAzimuth = 90.0 - Amplitude;
	const double SetAzimuth = 270.0 + Amplitude;

	FGwsAstroReadout Readout;
	Readout.DateText = FString::Printf(TEXT("%04d-%02d-%02d  (D%03d, %.1fh)"),
		ObservationDate.GetYear(), ObservationDate.GetMonth(), ObservationDate.GetDay(), DayOfYear, HourUtc);
	Readout.SeasonText = SeasonName(DayOfYear);
	Readout.DeclinationText = FString::Printf(TEXT("%+.2f deg"), Declination);
	Readout.ElevationText = FString::Printf(TEXT("noon %.2f deg = 90-|lat-dec|"), NoonAltitude);
	Readout.AzimuthText = FString::Printf(TEXT("now az %.1f / alt %.1f (from N)"), Sun.AzimuthDeg, Sun.ElevationDeg);
	Readout.RiseSetText = FString::Printf(TEXT("rise %.1f / set %.1f deg, amp %.2f"), RiseAzimuth, SetAzimuth, Amplitude);
	Readout.SubsolarText = FString::Printf(TEXT("%+.2f deg lat = declination"), Declination);
	if (AstroWidget.IsValid())
	{
		AstroWidget->SetReadout(Readout);
	}

	const FVector Observer(0.0, -EarthRadius - 30.0, EarthCenterZ + 40.0);
	const double LiveAltitudeRad = FMath::DegreesToRadians(Sun.ElevationDeg);
	const double LiveAzimuthRad = FMath::DegreesToRadians(Sun.AzimuthDeg);
	const FVector LiveDirection(
		FMath::Cos(LiveAltitudeRad) * FMath::Sin(LiveAzimuthRad),
		FMath::Cos(LiveAltitudeRad) * FMath::Cos(LiveAzimuthRad),
		FMath::Sin(LiveAltitudeRad));
	const FVector LiveSunPosition = Observer + LiveDirection * 430.0;
	if (LiveSun)
	{
		LiveSun->SetActorLocation(LiveSunPosition);
	}
	ApplyBeam(LiveNoonRay, Observer, LiveSunPosition, 0.09f);

	const auto AzimuthPoint = [&Observer](double AzimuthDeg) -> FVector
	{
		const double Radians = FMath::DegreesToRadians(AzimuthDeg);
		return Observer + FVector(FMath::Sin(Radians), FMath::Cos(Radians), 0.0) * 430.0;
	};
	ApplyBeam(LiveRiseRay, Observer, AzimuthPoint(RiseAzimuth), 0.055f);
	ApplyBeam(LiveSetRay, Observer, AzimuthPoint(SetAzimuth), 0.055f);

	UE_LOG(LogTemp, Display, TEXT("GwsAstro LIVE lat=%.1f day=%d hour=%.1f decl=%.2f alt=%.2f rise=%.1f set=%.1f"),
		LatitudeDeg, DayOfYear, HourUtc, Declination, NoonAltitude, RiseAzimuth, SetAzimuth);
}

void AGwsAstronomyGameMode::HandleReturn()
{
	const FString MapPath = FPaths::Combine(FPaths::ProjectContentDir(), TEXT("world/world-registry/world-map-entry.json"));
	FString MapJson;
	FString Level;
	if (FFileHelper::LoadFileToString(MapJson, *MapPath)
		&& AGwsEntryGameMode::ResolveLevelAsset(MapJson, FName(TEXT("outer-world")), FName(TEXT("entry")), Level))
	{
		UGameplayStatics::OpenLevel(this, FName(*Level));
	}
	else
	{
		UGameplayStatics::OpenLevel(this, FName(TEXT("L-entry")));
	}
}
