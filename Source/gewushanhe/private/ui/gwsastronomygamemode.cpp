// Copyright HerryABU. All Rights Reserved.

#include "ui/gwsastronomygamemode.h"

#include "Camera/CameraActor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Materials/MaterialInterface.h"
#include "environment/gwsastronomy.h"
#include "ui/gwsentrygamemode.h"

namespace
{
	constexpr double EarthRadius = 190.0;
	constexpr double EarthCenterZ = 420.0;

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
		.OnReturn(FOnGwsAstroReturn::CreateUObject(this, &AGwsAstronomyGameMode::HandleReturn));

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
	AstroWidget.Reset();
	Super::EndPlay(EndPlayReason);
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
	CameraYaw = FRotator::NormalizeAxis(CameraYaw + DeltaYaw);
	CameraPitch = FMath::Clamp(CameraPitch + DeltaPitch, -80.0f, 80.0f);
	UpdateCamera();
}

void AGwsAstronomyGameMode::HandleViewPan(float DeltaX, float DeltaY)
{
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
	CameraDistance = FMath::Clamp(CameraDistance + DeltaDistance, 700.0f, 9000.0f);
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
