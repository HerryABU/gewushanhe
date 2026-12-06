// Copyright HerryABU. All Rights Reserved.

#include "ui/gwssubsolarwidget.h"

#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	constexpr float CurveMaxLatitude = 23.44f;

	// Polar circles: |latitude| above this sees at least one polar day / night.
	constexpr float PolarCircleLatitude = 66.56f;

	// One layout routine for both painting and hit-testing, so a click always
	// lands where the disc is actually drawn.
	void GlobeLayout(const FVector2D& Size, FVector2D& OutCenter, float& OutRadius)
	{
		OutCenter = FVector2D(Size.X * 0.50f, Size.Y * 0.50f);
		OutRadius = FMath::Min(Size.Y * 0.42f, Size.X * 0.42f);
	}

	TSharedRef<SWidget> MakeSubsolarReadout(TSharedPtr<STextBlock>& OutText, const TCHAR* Label)
	{
		OutText = SNew(STextBlock)
			.Text(FText::FromString(FString::Printf(TEXT("%s  --"), Label)))
			.Font(FCoreStyle::GetDefaultFontStyle("Regular", 13))
			.ColorAndOpacity(FSlateColor(FLinearColor(0.88f, 0.93f, 0.99f, 1.0f)));
		return OutText.ToSharedRef();
	}
}

/* ---------------------------------------------------------------- curve -- */

void SSubsolarCurve::Construct(const FArguments& InArgs)
{
}

void SSubsolarCurve::SetMonth(float InMonth)
{
	Month = InMonth;
	Invalidate(EInvalidateWidgetReason::Paint);
}

FVector2D SSubsolarCurve::ComputeDesiredSize(float) const
{
	return FVector2D(240.0f, 150.0f);
}

int32 SSubsolarCurve::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
	const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
	int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	const FVector2D Size = AllottedGeometry.GetLocalSize();
	const float Left = Size.X * 0.10f;
	const float Right = Size.X * 0.95f;
	const float Top = Size.Y * 0.10f;
	const float Bottom = Size.Y * 0.90f;
	const float Mid = (Top + Bottom) * 0.5f;
	const float Amplitude = (Bottom - Top) * 0.5f;

	const auto LatitudeY = [&Mid, &Amplitude](float LatitudeDeg) -> float
	{
		return Mid - FMath::Clamp(LatitudeDeg / CurveMaxLatitude, -1.0f, 1.0f) * Amplitude;
	};
	const auto MonthX = [&Left, &Right](float Value) -> float
	{
		return Left + FMath::Clamp((Value - 3.0f) / 12.0f, 0.0f, 1.0f) * (Right - Left);
	};
	// Three reference lines: northern tropic, equator, southern tropic.
	const float ReferenceY[3] = { LatitudeY(CurveMaxLatitude), LatitudeY(0.0f), LatitudeY(-CurveMaxLatitude) };
	const FLinearColor ReferenceColor[3] = {
		FLinearColor(0.98f, 0.55f, 0.18f, 0.85f),
		FLinearColor(0.95f, 0.94f, 0.35f, 0.65f),
		FLinearColor(0.98f, 0.55f, 0.18f, 0.85f)
	};
	for (int32 Index = 0; Index < 3; ++Index)
	{
		TArray<FVector2D> Line;
		Line.Add(FVector2D(Left, ReferenceY[Index]));
		Line.Add(FVector2D(Right, ReferenceY[Index]));
		FSlateDrawElement::MakeLines(OutDrawElements, LayerId + 1,
			AllottedGeometry.ToPaintGeometry(), Line, ESlateDrawEffect::None,
			ReferenceColor[Index], true, 1.0f);
	}

	// Annual sine curve, 3..15 months.
	TArray<FVector2D> CurvePoints;
	for (int32 Step = 0; Step <= 120; ++Step)
	{
		const float Value = 3.0f + 12.0f * Step / 120.0f;
		const float Latitude = CurveMaxLatitude * FMath::Sin((Value - 3.0f) / 12.0f * 2.0f * PI);
		CurvePoints.Add(FVector2D(MonthX(Value), LatitudeY(Latitude)));
	}
	FSlateDrawElement::MakeLines(OutDrawElements, LayerId + 2,
		AllottedGeometry.ToPaintGeometry(), CurvePoints, ESlateDrawEffect::None,
		FLinearColor(0.25f, 0.85f, 1.0f, 1.0f), true, 2.0f);

	// Current month marker.
	const float MarkerLatitude = CurveMaxLatitude * FMath::Sin((Month - 3.0f) / 12.0f * 2.0f * PI);
	const FVector2D Marker(MonthX(Month), LatitudeY(MarkerLatitude));
	const FSlateBrush* Brush = FCoreStyle::Get().GetBrush("WhiteBrush");
	const FSlateLayoutTransform MarkerTransform(FVector2D(Marker.X - 4.0f, Marker.Y - 4.0f));
	FSlateDrawElement::MakeBox(OutDrawElements, LayerId + 3,
		AllottedGeometry.ToPaintGeometry(FVector2D(8.0f, 8.0f), MarkerTransform),
		Brush, ESlateDrawEffect::None, FLinearColor(0.98f, 0.15f, 0.12f, 1.0f));

	return LayerId + 4;
}

/* --------------------------------------------------------- compass rose -- */

void SCompassRose::Construct(const FArguments& InArgs)
{
}

void SCompassRose::SetState(float InSunAzimuthDeg, float InRiseAzimuthDeg,
	float InSetAzimuthDeg, float InViewAzimuthDeg, bool bInHasCrossing)
{
	if (FMath::IsNearlyEqual(SunAzimuthDeg, InSunAzimuthDeg, 0.4f)
		&& FMath::IsNearlyEqual(RiseAzimuthDeg, InRiseAzimuthDeg, 0.4f)
		&& FMath::IsNearlyEqual(SetAzimuthDeg, InSetAzimuthDeg, 0.4f)
		&& FMath::IsNearlyEqual(ViewAzimuthDeg, InViewAzimuthDeg, 0.4f)
		&& bHasCrossing == bInHasCrossing)
	{
		return;
	}
	SunAzimuthDeg = InSunAzimuthDeg;
	RiseAzimuthDeg = InRiseAzimuthDeg;
	SetAzimuthDeg = InSetAzimuthDeg;
	ViewAzimuthDeg = InViewAzimuthDeg;
	bHasCrossing = bInHasCrossing;
	Invalidate(EInvalidateWidgetReason::Paint);
}

FVector2D SCompassRose::ComputeDesiredSize(float) const
{
	return FVector2D(200.0f, 200.0f);
}

int32 SCompassRose::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
	const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
	int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	const FVector2D Size = AllottedGeometry.GetLocalSize();
	const FVector2D Center(Size.X * 0.5f, Size.Y * 0.5f);
	const float R = FMath::Min(Size.X, Size.Y) * 0.44f;
	const FPaintGeometry Paint = AllottedGeometry.ToPaintGeometry();

	// Bearing -> disc position. 0 deg is north (up), growing clockwise, which
	// is exactly how the astronomy library reports azimuth.
	const auto PointAt = [&Center, R](double AzimuthDeg, float Radius) -> FVector2D
	{
		const double Rad = FMath::DegreesToRadians(AzimuthDeg);
		return FVector2D(Center.X + static_cast<float>(FMath::Sin(Rad)) * Radius,
			Center.Y - static_cast<float>(FMath::Cos(Rad)) * Radius);
	};

	// Disc background, reset per scanline so the panel behind never shows through.
	const FSlateBrush* DiscBrush = FCoreStyle::Get().GetBrush("WhiteBrush");
	for (float Y = Center.Y - R; Y <= Center.Y + R; Y += 1.5f)
	{
		const float Dy = Y - Center.Y;
		const float HalfW = FMath::Sqrt(FMath::Max(0.0f, R * R - Dy * Dy));
		FSlateDrawElement::MakeBox(OutDrawElements, LayerId,
			AllottedGeometry.ToPaintGeometry(FVector2D(HalfW * 2.0f, 1.8f),
				FSlateLayoutTransform(FVector2D(Center.X - HalfW, Y))),
			DiscBrush, ESlateDrawEffect::None, FLinearColor(0.035f, 0.055f, 0.090f, 1.0f));
	}
	// Two rings so the disc reads as an instrument, not a blob.
	for (int32 Ring = 0; Ring < 2; ++Ring)
	{
		TArray<FVector2D> Circle;
		const float Radius = R - Ring * 6.0f;
		for (int32 Step = 0; Step <= 72; ++Step)
		{
			const double Angle = 2.0 * PI * Step / 72.0;
			Circle.Add(FVector2D(Center.X + static_cast<float>(FMath::Cos(Angle)) * Radius,
				Center.Y + static_cast<float>(FMath::Sin(Angle)) * Radius));
		}
		FSlateDrawElement::MakeLines(OutDrawElements, LayerId + 1, Paint, Circle,
			ESlateDrawEffect::None, FLinearColor(0.30f, 0.48f, 0.66f, 1.0f), true,
			Ring == 0 ? 1.6f : 1.0f);
	}

	// Tick marks every 30 deg, longer at the four cardinal points.
	for (int32 Deg = 0; Deg < 360; Deg += 30)
	{
		const bool bCardinal = (Deg % 90) == 0;
		TArray<FVector2D> Tick;
		Tick.Add(PointAt(Deg, R * (bCardinal ? 0.80f : 0.90f)));
		Tick.Add(PointAt(Deg, R * 0.97f));
		FSlateDrawElement::MakeLines(OutDrawElements, LayerId + 2, Paint, Tick,
			ESlateDrawEffect::None,
			bCardinal ? FLinearColor(0.92f, 0.94f, 0.98f, 1.0f) : FLinearColor(0.45f, 0.60f, 0.76f, 1.0f),
			false, bCardinal ? 2.0f : 1.0f);
	}

	// Compass letters: Latin big, Chinese underneath, so both are unambiguous.
	const FSlateFontInfo BigFont = FCoreStyle::GetDefaultFontStyle("Bold", 15);
	const FSlateFontInfo SmallFont = FCoreStyle::GetDefaultFontStyle("Regular", 11);
	struct FCompassLabel { const TCHAR* Latin; const TCHAR* Chinese; double Azimuth; };
	const FCompassLabel Labels[] = {
		{ TEXT("N"), TEXT("北"), 0.0 },
		{ TEXT("E"), TEXT("东"), 90.0 },
		{ TEXT("S"), TEXT("南"), 180.0 },
		{ TEXT("W"), TEXT("西"), 270.0 },
	};
	for (const FCompassLabel& Label : Labels)
	{
		const FVector2D LatinPos = PointAt(Label.Azimuth, R * 0.70f);
		const FVector2D ChinesePos = PointAt(Label.Azimuth, R * 0.70f) + FVector2D(0.0f, 17.0f);
		FSlateDrawElement::MakeText(OutDrawElements, LayerId + 3,
			AllottedGeometry.ToPaintGeometry(FVector2D(26.0f, 20.0f),
				FSlateLayoutTransform(FVector2D(LatinPos.X - 13.0f, LatinPos.Y - 16.0f))),
			FString(Label.Latin), BigFont, ESlateDrawEffect::None,
			FLinearColor(1.0f, 0.95f, 0.70f, 1.0f));
		FSlateDrawElement::MakeText(OutDrawElements, LayerId + 3,
			AllottedGeometry.ToPaintGeometry(FVector2D(26.0f, 16.0f),
				FSlateLayoutTransform(FVector2D(ChinesePos.X - 13.0f, ChinesePos.Y - 14.0f))),
			FString(Label.Chinese), SmallFont, ESlateDrawEffect::None,
			FLinearColor(0.72f, 0.84f, 0.96f, 1.0f));
	}

	// View direction: a soft wedge from the centre, so "which way am I facing"
	// is obvious without reading the number.
	{
		TArray<FVector2D> Wedge;
		Wedge.Add(Center);
		Wedge.Add(PointAt(ViewAzimuthDeg - 14.0, R * 0.88f));
		Wedge.Add(PointAt(ViewAzimuthDeg + 14.0, R * 0.88f));
		Wedge.Add(Center);
		FSlateDrawElement::MakeLines(OutDrawElements, LayerId + 4, Paint, Wedge,
			ESlateDrawEffect::None, FLinearColor(0.55f, 0.75f, 1.0f, 1.0f), true, 1.2f);
	}

	// Sunrise / sunset bearings (cyan / magenta): only meaningful when the sun
	// really crosses the horizon that day.
	if (bHasCrossing)
	{
		for (int32 Index = 0; Index < 2; ++Index)
		{
			const double Azimuth = Index == 0 ? RiseAzimuthDeg : SetAzimuthDeg;
			TArray<FVector2D> Ray;
			Ray.Add(Center);
			Ray.Add(PointAt(Azimuth, R * 0.92f));
			FSlateDrawElement::MakeLines(OutDrawElements, LayerId + 4, Paint, Ray,
				ESlateDrawEffect::None,
				Index == 0 ? FLinearColor(0.25f, 0.92f, 0.92f, 1.0f) : FLinearColor(0.95f, 0.45f, 0.85f, 1.0f),
				false, 1.6f);
		}
	}

	// Sun bearing: solid amber ray plus a filled dot at the rim.
	{
		const FVector2D SunPos = PointAt(SunAzimuthDeg, R * 0.90f);
		TArray<FVector2D> Ray;
		Ray.Add(Center);
		Ray.Add(SunPos);
		FSlateDrawElement::MakeLines(OutDrawElements, LayerId + 5, Paint, Ray,
			ESlateDrawEffect::None, FLinearColor(1.0f, 0.72f, 0.16f, 1.0f), false, 2.6f);
		const FSlateBrush* White = FCoreStyle::Get().GetBrush("WhiteBrush");
		FSlateDrawElement::MakeBox(OutDrawElements, LayerId + 6,
			AllottedGeometry.ToPaintGeometry(FVector2D(11.0f, 11.0f),
				FSlateLayoutTransform(FVector2D(SunPos.X - 5.5f, SunPos.Y - 5.5f))),
			White, ESlateDrawEffect::None, FLinearColor(1.0f, 0.80f, 0.25f, 1.0f));
	}

	// Centre hub + the sun's azimuth in degrees.
	{
		const FSlateBrush* White = FCoreStyle::Get().GetBrush("WhiteBrush");
		FSlateDrawElement::MakeBox(OutDrawElements, LayerId + 6,
			AllottedGeometry.ToPaintGeometry(FVector2D(7.0f, 7.0f),
				FSlateLayoutTransform(FVector2D(Center.X - 3.5f, Center.Y - 3.5f))),
			White, ESlateDrawEffect::None, FLinearColor(0.90f, 0.94f, 1.0f, 1.0f));
	}

	return LayerId + 7;
}

/* --------------------------------------------------------- globe picker -- */

void SGlobePicker::Construct(const FArguments& InArgs)
{
	OnLatitudePicked = InArgs._OnLatitudePicked;
	OnEnterRequested = InArgs._OnEnterRequested;
}

void SGlobePicker::SetState(float InDeclinationDeg, float InPickedLatDeg)
{
	if (FMath::IsNearlyEqual(DeclinationDeg, InDeclinationDeg, 0.02f)
		&& FMath::IsNearlyEqual(PickedLatDeg, InPickedLatDeg, 0.05f))
	{
		return;
	}
	DeclinationDeg = InDeclinationDeg;
	PickedLatDeg = InPickedLatDeg;
	Invalidate(EInvalidateWidgetReason::Paint);
}

FVector2D SGlobePicker::ComputeDesiredSize(float) const
{
	return FVector2D(560.0f, 560.0f);
}

int32 SGlobePicker::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
	const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
	int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	const FVector2D Size = AllottedGeometry.GetLocalSize();
	FVector2D Center;
	float R = 0.0f;
	GlobeLayout(Size, Center, R);
	const FPaintGeometry Paint = AllottedGeometry.ToPaintGeometry();
	// One-shot geometry report: a wrong allotted size makes the disc a
	// postage stamp and the click mapping useless, and that is invisible in
	// the painting code itself.
	{
		static int32 ReportCount = 0;
		if (ReportCount < 3)
		{
			++ReportCount;
			UE_LOG(LogTemp, Display, TEXT("GwsGlobePaint size=(%.1f,%.1f) center=(%.1f,%.1f) r=%.1f"),
				Size.X, Size.Y, Center.X, Center.Y, R);
		}
	}

	// Orthographic projection: (lat, lon) -> disc. +Y up, lon 0 faces the eye,
	// so only |lon| <= 90 deg is on the visible hemisphere.
	const auto Project = [&Center, R](double LatDeg, double LonDeg) -> FVector2D
	{
		const double LatRad = FMath::DegreesToRadians(LatDeg);
		const double LonRad = FMath::DegreesToRadians(LonDeg);
		return FVector2D(
			Center.X + static_cast<float>(FMath::Cos(LatRad) * FMath::Sin(LonRad)) * R,
			Center.Y - static_cast<float>(FMath::Sin(LatRad)) * R);
	};
	const auto LatitudeY = [&Center, R](double LatDeg) -> float
	{
		return Center.Y - static_cast<float>(FMath::Sin(FMath::DegreesToRadians(LatDeg))) * R;
	};
	const auto DiscHalfWidth = [R](double LatDeg) -> float
	{
		return R * static_cast<float>(FMath::Cos(FMath::DegreesToRadians(LatDeg)));
	};
	// Scanline fill between two latitudes: exact for a disc and independent of
	// any texture, so the polar bands read as solid zones. Filled with BOX
	// elements, not lines: a 1-px line has no thickness on every renderer and
	// the disc then looked like a couple of stray parallels.
	const FSlateBrush* FillBrush = FCoreStyle::Get().GetBrush("WhiteBrush");
	const auto FillBand = [&](double LatLow, double LatHigh, const FLinearColor& Color) -> int32
	{
		const double YLow = LatitudeY(LatHigh);   // higher latitude = smaller Y
		const double YHigh = LatitudeY(LatLow);
		if (YHigh - YLow < 0.5)
		{
			return 0;
		}
		for (double Y = YLow; Y < YHigh; Y += 1.5)
		{
			const double Dy = Y - Center.Y;
			const double HalfW = FMath::Sqrt(FMath::Max(0.0, R * R - Dy * Dy));
			if (HalfW < 0.5)
			{
				continue;
			}
			FSlateDrawElement::MakeBox(OutDrawElements, LayerId + 1,
				AllottedGeometry.ToPaintGeometry(
					FVector2D(static_cast<float>(HalfW * 2.0), 1.8f),
					FSlateLayoutTransform(
						FVector2D(static_cast<float>(Center.X - HalfW), static_cast<float>(Y)))),
				FillBrush, ESlateDrawEffect::None, Color);
		}
		return 1;
	};

	// 1) Ocean disc.
	FillBand(-90.0, 90.0, FLinearColor(0.075f, 0.145f, 0.265f, 1.0f));

	// 2) Polar day / polar night bands for the live declination. Summer in one
	//    hemisphere is polar day above 90-|decl| and polar night below -(90-|decl|).
	const double PolarBoundary = 90.0 - FMath::Abs(static_cast<double>(DeclinationDeg));
	bool bHasPolarDay = false;
	bool bHasPolarNight = false;
	if (PolarBoundary < 89.5)
	{
		const bool bNorthSummer = DeclinationDeg >= 0.0f;
		const double DayLow = bNorthSummer ? PolarBoundary : -90.0;
		const double DayHigh = bNorthSummer ? 90.0 : -PolarBoundary;
		const double NightLow = bNorthSummer ? -90.0 : PolarBoundary;
		const double NightHigh = bNorthSummer ? -PolarBoundary : 90.0;
		bHasPolarDay = FillBand(DayLow, DayHigh, FLinearColor(0.62f, 0.42f, 0.10f, 1.0f)) > 0;
		bHasPolarNight = FillBand(NightLow, NightHigh, FLinearColor(0.020f, 0.035f, 0.075f, 1.0f)) > 0;
	}

	// 3) Graticule: meridians and parallels every 15 degrees.
	const FLinearColor Grid(0.26f, 0.44f, 0.62f, 1.0f);
	TArray<FVector2D> Arc;
	for (int32 LonDeg = -90; LonDeg <= 90; LonDeg += 15)
	{
		Arc.Reset();
		for (int32 Step = 0; Step <= 60; ++Step)
		{
			const double LatDeg = -90.0 + 180.0 * Step / 60.0;
			Arc.Add(Project(LatDeg, LonDeg));
		}
		FSlateDrawElement::MakeLines(OutDrawElements, LayerId + 2, Paint, Arc,
			ESlateDrawEffect::None, Grid, false, 1.0f);
	}
	for (int32 LatDeg = -75; LatDeg <= 75; LatDeg += 15)
	{
		TArray<FVector2D> Parallel;
		for (int32 Step = 0; Step <= 40; ++Step)
		{
			const double LonDeg = -90.0 + 180.0 * Step / 40.0;
			Parallel.Add(Project(LatDeg, LonDeg));
		}
		FSlateDrawElement::MakeLines(OutDrawElements, LayerId + 2, Paint, Parallel,
			ESlateDrawEffect::None, Grid, false, 1.0f);
	}

	// 4) Reference parallels: equator, both tropics, both polar circles.
	struct FRefLine { double Latitude; FLinearColor Color; float Thickness; };
	const FRefLine RefLines[] = {
		{ 0.0, FLinearColor(0.96f, 0.80f, 0.32f, 1.0f), 2.6f },
		{ CurveMaxLatitude, FLinearColor(0.94f, 0.56f, 0.22f, 1.0f), 2.0f },
		{ -CurveMaxLatitude, FLinearColor(0.94f, 0.56f, 0.22f, 1.0f), 2.0f },
		{ PolarCircleLatitude, FLinearColor(0.42f, 0.80f, 1.0f, 1.0f), 2.0f },
		{ -PolarCircleLatitude, FLinearColor(0.42f, 0.80f, 1.0f, 1.0f), 2.0f },
	};
	for (const FRefLine& Ref : RefLines)
	{
		const float HalfW = DiscHalfWidth(Ref.Latitude) * 0.995f;
		const float Y = LatitudeY(Ref.Latitude);
		TArray<FVector2D> Line;
		Line.Add(FVector2D(Center.X - HalfW, Y));
		Line.Add(FVector2D(Center.X + HalfW, Y));
		FSlateDrawElement::MakeLines(OutDrawElements, LayerId + 3, Paint, Line,
			ESlateDrawEffect::None, Ref.Color, false, Ref.Thickness);
	}

	// 5) Live subsolar parallel (red) - the only place with a 90 deg sun.
	{
		const float HalfW = DiscHalfWidth(DeclinationDeg) * 0.995f;
		const float Y = LatitudeY(DeclinationDeg);
		TArray<FVector2D> Line;
		Line.Add(FVector2D(Center.X - HalfW, Y));
		Line.Add(FVector2D(Center.X + HalfW, Y));
		FSlateDrawElement::MakeLines(OutDrawElements, LayerId + 4, Paint, Line,
			ESlateDrawEffect::None, FLinearColor(1.0f, 0.24f, 0.20f, 1.0f), false, 3.0f);
	}

	// 6) Picked observer parallel (green) with end ticks.
	{
		const float HalfW = DiscHalfWidth(PickedLatDeg) * 0.995f;
		const float Y = LatitudeY(PickedLatDeg);
		TArray<FVector2D> Line;
		Line.Add(FVector2D(Center.X - HalfW, Y));
		Line.Add(FVector2D(Center.X + HalfW, Y));
		FSlateDrawElement::MakeLines(OutDrawElements, LayerId + 5, Paint, Line,
			ESlateDrawEffect::None, FLinearColor(0.20f, 0.90f, 0.55f, 1.0f), false, 3.4f);
		const FSlateBrush* White = FCoreStyle::Get().GetBrush("WhiteBrush");
		for (float Side = -1.0f; Side <= 1.0f; Side += 2.0f)
		{
			const FVector2D Tick(Center.X + Side * HalfW - 5.0f, Y - 5.0f);
			FSlateDrawElement::MakeBox(OutDrawElements, LayerId + 5,
				AllottedGeometry.ToPaintGeometry(FVector2D(10.0f, 10.0f),
					FSlateLayoutTransform(Tick)),
				White, ESlateDrawEffect::None, FLinearColor(0.20f, 0.90f, 0.55f, 1.0f));
		}
	}

	// 7) Disc outline + limb highlight.
	TArray<FVector2D> Limb;
	for (int32 Step = 0; Step <= 96; ++Step)
	{
		const double Angle = 2.0 * PI * Step / 96.0;
		Limb.Add(FVector2D(Center.X + static_cast<float>(FMath::Cos(Angle)) * R,
			Center.Y + static_cast<float>(FMath::Sin(Angle)) * R));
	}
	FSlateDrawElement::MakeLines(OutDrawElements, LayerId + 6, Paint, Limb,
		ESlateDrawEffect::None, FLinearColor(0.36f, 0.58f, 0.80f, 1.0f), true, 2.0f);

	// 8) Parallel labels: short text right inside the limb.
	const FSlateFontInfo LabelFont = FCoreStyle::GetDefaultFontStyle("Bold", 11);
	const auto Label = [&](const FString& Text, double Latitude, const FLinearColor& Color, int32 InLayer)
	{
		const float Y = LatitudeY(Latitude);
		const float HalfW = DiscHalfWidth(Latitude) * 0.86f;
		const FSlateLayoutTransform Transform(FVector2D(Center.X + HalfW - 62.0f, Y - 8.0f));
		FSlateDrawElement::MakeText(OutDrawElements, InLayer,
			AllottedGeometry.ToPaintGeometry(FVector2D(70.0f, 16.0f), Transform),
			Text, LabelFont, ESlateDrawEffect::None, Color);
	};
	Label(TEXT("N pole 90"), 86.0, FLinearColor(0.72f, 0.82f, 0.94f, 1.0f), LayerId + 7);
	Label(TEXT("polar 66.5"), PolarCircleLatitude, FLinearColor(0.42f, 0.80f, 1.0f, 1.0f), LayerId + 7);
	Label(TEXT("tropic 23.4"), CurveMaxLatitude, FLinearColor(0.94f, 0.56f, 0.22f, 1.0f), LayerId + 7);
	Label(TEXT("equator 0"), 0.0, FLinearColor(0.96f, 0.80f, 0.32f, 1.0f), LayerId + 7);
	Label(TEXT("tropic 23.4S"), -CurveMaxLatitude, FLinearColor(0.94f, 0.56f, 0.22f, 1.0f), LayerId + 7);
	Label(TEXT("polar 66.5S"), -PolarCircleLatitude, FLinearColor(0.42f, 0.80f, 1.0f, 1.0f), LayerId + 7);
	Label(TEXT("S pole 90"), -86.0, FLinearColor(0.72f, 0.82f, 0.94f, 1.0f), LayerId + 7);

	return LayerId + 8;
}

FReply SGlobePicker::OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	if (MouseEvent.GetEffectingButton() != EKeys::LeftMouseButton)
	{
		return FReply::Unhandled();
	}
	bDragging = true;
	bDragged = false;
	PressScreenPos = MouseEvent.GetScreenSpacePosition();
	PickAt(MyGeometry, MouseEvent.GetScreenSpacePosition());
	return FReply::Handled().CaptureMouse(SharedThis(this));
}

FReply SGlobePicker::OnMouseMove(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	if (bDragging)
	{
		// A few pixels of slack: a real click always jitters slightly, and
		// treating that as a drag would make the page impossible to enter.
		if (!bDragged
			&& FVector2D::Distance(MouseEvent.GetScreenSpacePosition(), PressScreenPos) > 6.0f)
		{
			bDragged = true;
		}
		PickAt(MyGeometry, MouseEvent.GetScreenSpacePosition());
	}
	return FReply::Handled();
}

FReply SGlobePicker::OnMouseButtonUp(const FGeometry&, const FPointerEvent&)
{
	bDragging = false;
	if (!bDragged)
	{
		// Clean click on the sphere = "take me to this place".
		OnEnterRequested.ExecuteIfBound();
	}
	bDragged = false;
	return FReply::Handled().ReleaseMouseCapture();
}

void SGlobePicker::PickAt(const FGeometry& MyGeometry, const FVector2D& ScreenPosition)
{
	const FVector2D Size = MyGeometry.GetLocalSize();
	FVector2D Center;
	float R = 0.0f;
	GlobeLayout(Size, Center, R);
	const FVector2D Local = MyGeometry.AbsoluteToLocal(ScreenPosition);
	if (R <= 1.0f)
	{
		return;
	}
	const double Dx = (Local.X - Center.X) / R;
	const double Dy = (Center.Y - Local.Y) / R;
	// Outside the disc: keep the previous pick instead of snapping to a pole,
	// which would make a near-miss click look like "Antarctica".
	if (Dx * Dx + Dy * Dy > 1.0)
	{
		return;
	}
	const double Latitude = FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(Dy, -1.0, 1.0)));
	PickedLatDeg = static_cast<float>(Latitude);
	Invalidate(EInvalidateWidgetReason::Paint);
	OnLatitudePicked.ExecuteIfBound(PickedLatDeg);
}

/* --------------------------------------------------------------- widget -- */

void SGwsSubsolarWidget::Construct(const FArguments& InArgs)
{
	OnMonthChanged = InArgs._OnMonthChanged;
	OnSpeedChanged = InArgs._OnSpeedChanged;
	OnGroundLatitudeChanged = InArgs._OnGroundLatitudeChanged;
	OnLayerChangedDelegate = InArgs._OnLayerChanged;
	OnViewSelected = InArgs._OnViewSelected;
	OnPlayToggled = InArgs._OnPlayToggled;
	OnReturn = InArgs._OnReturn;
	OnToDiurnal = InArgs._OnToDiurnal;
	OnGroundPathToggled = InArgs._OnGroundPathToggled;
	OnGlobeLatitudePicked = InArgs._OnGlobeLatitudePicked;
	OnGlobeEnterDelegate = InArgs._OnGlobeEnter;

	const FSlateColor PanelText(FLinearColor(0.88f, 0.93f, 0.99f, 1.0f));
	const FSlateColor LabelText(FLinearColor(0.70f, 0.86f, 1.00f, 1.0f));

	ChildSlot
	[
		SNew(SOverlay)
		+ SOverlay::Slot()
		[
			SNew(SGwsAstroViewportSurface)
			.OnViewDrag(InArgs._OnViewDrag)
			.OnViewPan(InArgs._OnViewPan)
			.OnViewZoom(InArgs._OnViewZoom)
		]
		+ SOverlay::Slot()
		.HAlign(HAlign_Left)
		.VAlign(VAlign_Top)
		.Padding(FMargin(16.0f, 16.0f))
		[
			SNew(SBox)
			.WidthOverride(420.0f)
			[
				SAssignNew(LeftPanel, SBorder)
				.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
				.BorderBackgroundColor(FLinearColor(0.02f, 0.05f, 0.09f, 0.92f))
				.Padding(FMargin(16.0f))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 10.0f))
					[
						SNew(STextBlock)
						.Text(FText::FromString(TEXT("SUBSOLAR POINT MIGRATION / 太阳直射点移动")))
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 17))
						.ColorAndOpacity(FSlateColor(FLinearColor(0.98f, 0.82f, 0.30f, 1.0f)))
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 4.0f))
					[
						MakeSubsolarReadout(MonthValue, TEXT("月份"))
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 4.0f))
					[
						MakeSubsolarReadout(TermValue, TEXT("节气"))
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 4.0f))
					[
						MakeSubsolarReadout(SeasonValue, TEXT("季节"))
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 4.0f))
					[
						MakeSubsolarReadout(SubsolarValue, TEXT("直射点纬度"))
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 4.0f))
					[
						MakeSubsolarReadout(DistanceValue, TEXT("日地距离"))
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 10.0f))
					[
						MakeSubsolarReadout(SpeedValue, TEXT("公转速度"))
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 4.0f, 0.0f, 4.0f))
					[
						SNew(STextBlock)
						.Text(FText::FromString(TEXT("ANNUAL SUBSOLAR CYCLE / 直射点回归周期")))
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 13))
						.ColorAndOpacity(LabelText)
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						SAssignNew(Curve, SSubsolarCurve)
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 6.0f, 0.0f, 0.0f))
					[
						SNew(STextBlock)
						.Text(FText::FromString(TEXT("S TROPIC  |  EQUATOR  |  N TROPIC")))
						.Font(FCoreStyle::GetDefaultFontStyle("Regular", 11))
						.ColorAndOpacity(FSlateColor(FLinearColor(0.60f, 0.72f, 0.84f, 1.0f)))
					]
				]
			]
		]
		+ SOverlay::Slot()
		.HAlign(HAlign_Right)
		.VAlign(VAlign_Top)
		.Padding(FMargin(16.0f, 16.0f))
		[
			SNew(SBox)
			.WidthOverride(250.0f)
			[
				SNew(SBorder)
				.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
				.BorderBackgroundColor(FLinearColor(0.02f, 0.05f, 0.09f, 0.92f))
				.Padding(FMargin(14.0f))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 8.0f))
					[
						SNew(STextBlock)
						.Text(FText::FromString(TEXT("LAYERS / 图层")))
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 14))
						.ColorAndOpacity(LabelText)
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(SCheckBox).IsChecked(true)
						.OnCheckStateChanged_Lambda([this](ECheckBoxState State) { OnLayerChanged(0, State); })
						[
							SNew(STextBlock).Text(FText::FromString(TEXT("ORBIT / 公转轨道"))).ColorAndOpacity(PanelText)
						]
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(SCheckBox).IsChecked(true)
						.OnCheckStateChanged_Lambda([this](ECheckBoxState State) { OnLayerChanged(1, State); })
						[
							SNew(STextBlock).Text(FText::FromString(TEXT("EARTH AXIS / 地轴"))).ColorAndOpacity(PanelText)
						]
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(SCheckBox).IsChecked(true)
						.OnCheckStateChanged_Lambda([this](ECheckBoxState State) { OnLayerChanged(2, State); })
						[
							SNew(STextBlock).Text(FText::FromString(TEXT("SUBSOLAR / 直射点"))).ColorAndOpacity(PanelText)
						]
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(SCheckBox).IsChecked(true)
						.OnCheckStateChanged_Lambda([this](ECheckBoxState State) { OnLayerChanged(3, State); })
						[
							SNew(STextBlock).Text(FText::FromString(TEXT("SEASON MARKS / 节气"))).ColorAndOpacity(PanelText)
						]
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(SCheckBox).IsChecked(true)
						.OnCheckStateChanged_Lambda([this](ECheckBoxState State) { OnLayerChanged(4, State); })
						[
							SNew(STextBlock).Text(FText::FromString(TEXT("GRATICULE / 经纬网"))).ColorAndOpacity(PanelText)
						]
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(SCheckBox).IsChecked(true)
						.OnCheckStateChanged_Lambda([this](ECheckBoxState State) { OnLayerChanged(5, State); })
						[
							SNew(STextBlock).Text(FText::FromString(TEXT("SUN PATH / 太阳轨迹"))).ColorAndOpacity(PanelText)
						]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 12.0f, 0.0f, 8.0f))
					[
						SNew(STextBlock)
						.Text(FText::FromString(TEXT("VIEWS / 视角")))
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 14))
						.ColorAndOpacity(LabelText)
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 5.0f))
					[
						SNew(SButton).OnClicked_Lambda([this]() { return OnViewClicked(0); })
						[
							SNew(STextBlock).Text(FText::FromString(TEXT("TOP / 俯视轨道平面"))).ColorAndOpacity(PanelText)
						]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 5.0f))
					[
						SNew(SButton).OnClicked_Lambda([this]() { return OnViewClicked(1); })
						[
							SNew(STextBlock).Text(FText::FromString(TEXT("SIDE / 侧视黄赤交角"))).ColorAndOpacity(PanelText)
						]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 5.0f))
					[
						SNew(SButton).OnClicked_Lambda([this]() { return OnViewClicked(2); })
						[
							SNew(STextBlock).Text(FText::FromString(TEXT("FOLLOW / 追踪地球"))).ColorAndOpacity(PanelText)
						]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 5.0f))
					[
						SNew(SButton).OnClicked_Lambda([this]() { return OnViewClicked(4); })
						[
							SNew(STextBlock).Text(FText::FromString(TEXT("GLOBE / 地球选点 点经纬度"))).ColorAndOpacity(PanelText)
						]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 5.0f))
					[
						SNew(SButton).OnClicked_Lambda([this]() { return OnViewClicked(3); })
						[
							SNew(STextBlock).Text(FText::FromString(TEXT("GROUND / 地面观察 高度角·影子"))).ColorAndOpacity(PanelText)
						]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 5.0f, 0.0f, 0.0f))
					[
						SNew(SButton).OnClicked_Lambda([this]() { return OnToDiurnal.ExecuteIfBound(), FReply::Handled(); })
						[
							SNew(STextBlock).Text(FText::FromString(TEXT("DIURNAL / 周日视运动"))).ColorAndOpacity(PanelText)
						]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 5.0f, 0.0f, 0.0f))
					[
						SNew(SButton).OnClicked_Lambda([this]() { return OnReturn.ExecuteIfBound(), FReply::Handled(); })
						[
							SNew(STextBlock).Text(FText::FromString(TEXT("RETURN / 返回"))).ColorAndOpacity(PanelText)
						]
					]
				]
			]
		]
		+ SOverlay::Slot()
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Bottom)
		.Padding(FMargin(0.0f, 0.0f, 0.0f, 24.0f))
		[
			SNew(SBorder)
			.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
			.BorderBackgroundColor(FLinearColor(0.02f, 0.05f, 0.09f, 0.92f))
			.Padding(FMargin(16.0f, 12.0f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 10.0f))
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0.0f, 0.0f, 12.0f, 0.0f))
					[
						SNew(SButton).OnClicked_Lambda([this]() { return OnPlayClicked(); })
						[
							SAssignNew(PlayLabel, STextBlock)
							.Text(FText::FromString(TEXT("暂停")))
							.Font(FCoreStyle::GetDefaultFontStyle("Bold", 14))
							.ColorAndOpacity(PanelText)
						]
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0.0f, 0.0f, 10.0f, 0.0f))
					[
						SAssignNew(MonthLabel, STextBlock)
						.Text(GetMonthLabel())
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 14))
						.ColorAndOpacity(LabelText)
					]
					+ SHorizontalBox::Slot().FillWidth(1.0f).MinWidth(200.0f).VAlign(VAlign_Center)
					[
						SAssignNew(MonthSlider, SSlider)
						.MinValue(3.0f)
						.MaxValue(15.0f)
						.Value(Month)
						.OnValueChanged_Lambda([this](float Value) { OnMonthSliderChanged(Value); })
					]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 12.0f))
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0.0f, 0.0f, 10.0f, 0.0f))
					[
						SAssignNew(SpeedLabel, STextBlock)
						.Text(GetSpeedLabel())
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 14))
						.ColorAndOpacity(FSlateColor(FLinearColor(0.98f, 0.70f, 0.30f, 1.0f)))
					]
					+ SHorizontalBox::Slot().FillWidth(1.0f).MinWidth(200.0f).VAlign(VAlign_Center)
					[
						SNew(SSlider)
						.MinValue(-3.0f)
						.MaxValue(3.0f)
						.Value(SpeedMultiplier)
						.OnValueChanged_Lambda([this](float Value) { OnSpeedSliderChanged(Value); })
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(8.0f, 0.0f, 0.0f, 0.0f))
					[
						SNew(STextBlock).Text(FText::FromString(TEXT("← 反向 / 暂停 / 正向 →")))
						.Font(FCoreStyle::GetDefaultFontStyle("Regular", 12))
						.ColorAndOpacity(FSlateColor(FLinearColor(0.60f, 0.72f, 0.84f, 1.0f)))
					]
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SAssignNew(LatitudeRow, SHorizontalBox)
					.Visibility(EVisibility::Collapsed)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0.0f, 0.0f, 10.0f, 0.0f))
					[
						SAssignNew(LatitudeLabel, STextBlock)
						.Text(GetLatitudeLabel())
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 14))
						.ColorAndOpacity(FSlateColor(FLinearColor(0.50f, 0.92f, 0.72f, 1.0f)))
					]
					+ SHorizontalBox::Slot().FillWidth(1.0f).MinWidth(200.0f).VAlign(VAlign_Center)
					[
						SNew(SSlider)
						.MinValue(-89.5f)
						.MaxValue(89.5f)
						.Value(GroundLatitude)
						.OnValueChanged_Lambda([this](float Value) { OnLatitudeSliderChanged(Value); })
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(8.0f, 0.0f, 0.0f, 0.0f))
					[
						SNew(STextBlock).Text(FText::FromString(TEXT("地面观测纬度（可到极圈内）")))
						.Font(FCoreStyle::GetDefaultFontStyle("Regular", 12))
						.ColorAndOpacity(FSlateColor(FLinearColor(0.60f, 0.72f, 0.84f, 1.0f)))
					]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 6.0f, 0.0f, 0.0f))
				[
					SAssignNew(CompassRow, SHorizontalBox)
					.Visibility(EVisibility::Collapsed)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0.0f, 0.0f, 10.0f, 0.0f))
					[
						SNew(SButton).OnClicked_Lambda([this]() { return OnPathClicked(); })
						[
							SAssignNew(PathButtonLabel, STextBlock)
							.Text(GetPathButtonLabel())
							.Font(FCoreStyle::GetDefaultFontStyle("Bold", 13))
							.ColorAndOpacity(FSlateColor(FLinearColor(0.98f, 0.82f, 0.40f, 1.0f)))
						]
					]
					+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
					[
						SNew(STextBlock)
						.Text(FText::FromString(
							TEXT("方位：东 E · 南 S · 西 W · 北 N（球面天文方位，随纬度/季节变化）")))
						.Font(FCoreStyle::GetDefaultFontStyle("Regular", 12))
						.ColorAndOpacity(FSlateColor(FLinearColor(0.72f, 0.84f, 0.96f, 1.0f)))
					]
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SAssignNew(GroundInfo, STextBlock)
					.Text(FText::GetEmpty())
					.Visibility(EVisibility::Collapsed)
					.AutoWrapText(true)
					.Font(FCoreStyle::GetDefaultFontStyle("Regular", 13))
					.ColorAndOpacity(FSlateColor(FLinearColor(0.90f, 0.94f, 1.0f, 1.0f)))
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(FMargin(0.0f, 0.0f, 6.0f, 0.0f))
					[
						SNew(SButton).OnClicked_Lambda([this]() { JumpToMonth(3.0f); return FReply::Handled(); })
						[
							SNew(STextBlock).Text(FText::FromString(TEXT("春分")))
							.Font(FCoreStyle::GetDefaultFontStyle("Bold", 20)).ColorAndOpacity(FSlateColor(FLinearColor(0.55f, 0.90f, 0.75f, 1.0f)))
						]
					]
					+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(FMargin(6.0f, 0.0f, 6.0f, 0.0f))
					[
						SNew(SButton).OnClicked_Lambda([this]() { JumpToMonth(6.0f); return FReply::Handled(); })
						[
							SNew(STextBlock).Text(FText::FromString(TEXT("夏至")))
							.Font(FCoreStyle::GetDefaultFontStyle("Bold", 20)).ColorAndOpacity(FSlateColor(FLinearColor(1.0f, 0.72f, 0.35f, 1.0f)))
						]
					]
					+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(FMargin(6.0f, 0.0f, 6.0f, 0.0f))
					[
						SNew(SButton).OnClicked_Lambda([this]() { JumpToMonth(9.0f); return FReply::Handled(); })
						[
							SNew(STextBlock).Text(FText::FromString(TEXT("秋分")))
							.Font(FCoreStyle::GetDefaultFontStyle("Bold", 20)).ColorAndOpacity(FSlateColor(FLinearColor(0.85f, 0.80f, 0.55f, 1.0f)))
						]
					]
					+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(FMargin(6.0f, 0.0f, 0.0f, 0.0f))
					[
						SNew(SButton).OnClicked_Lambda([this]() { JumpToMonth(12.0f); return FReply::Handled(); })
						[
							SNew(STextBlock).Text(FText::FromString(TEXT("冬至")))
							.Font(FCoreStyle::GetDefaultFontStyle("Bold", 20)).ColorAndOpacity(FSlateColor(FLinearColor(0.60f, 0.78f, 1.0f, 1.0f)))
						]
					]
				]
			]
		]
		+ SOverlay::Slot()
		.HAlign(HAlign_Right)
		.VAlign(VAlign_Bottom)
		.Padding(FMargin(0.0f, 0.0f, 18.0f, 18.0f))
		[
			// Ground-stage compass rose: N/E/S/W with the sun, rise, set and
			// view bearings. Visible only while the ground view is active.
			SAssignNew(CompassBox, SBorder)
			.Visibility(EVisibility::Collapsed)
			.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
			.BorderBackgroundColor(FLinearColor(0.02f, 0.05f, 0.09f, 0.90f))
			.Padding(FMargin(6.0f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(2.0f, 0.0f, 0.0f, 2.0f))
				[
					SNew(STextBlock)
					.Text(FText::FromString(TEXT("COMPASS / 方位盘")))
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 12))
					.ColorAndOpacity(FSlateColor(FLinearColor(0.98f, 0.82f, 0.30f, 1.0f)))
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SBox)
					.WidthOverride(200.0f)
					.HeightOverride(200.0f)
					[
						SAssignNew(CompassRose, SCompassRose)
					]
				]
			]
		]
		+ SOverlay::Slot()
		[
			// Globe page: a full-screen sheet so nothing from the orbital view
			// distracts from the sphere. Collapsed until GLOBE is selected.
			SAssignNew(GlobeLayer, SBorder)
			.Visibility(EVisibility::Collapsed)
			.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
			.BorderBackgroundColor(FLinearColor(0.008f, 0.016f, 0.032f, 0.995f))
			.Padding(FMargin(0.0f))
			[
				// The globe takes whatever width is left over, so the disc is as
				// large as the window allows instead of a hard-coded 560 px that
				// ends up a postage stamp under a high-DPI layout scale.
				// HAlign_Fill is load-bearing: a centred alignment keeps the
				// leaf at its desired 560 px and the disc never grows with the
				// window, which is exactly the "tiny globe" symptom.
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.0f).HAlign(HAlign_Fill).VAlign(VAlign_Fill)
				[
					SAssignNew(GlobePicker, SGlobePicker)
					.OnLatitudePicked_Lambda([this](float LatitudeDeg) { OnGlobePicked(LatitudeDeg); })
					.OnEnterRequested_Lambda([this]() { OnGlobeEnterDelegate.ExecuteIfBound(); })
				]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					.Padding(FMargin(24.0f, 0.0f, 0.0f, 0.0f))
					[
						SNew(SBox)
						.WidthOverride(380.0f)
						[
							SNew(SBorder)
							.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
							.BorderBackgroundColor(FLinearColor(0.03f, 0.06f, 0.11f, 0.96f))
							.Padding(FMargin(18.0f))
							[
								SNew(SVerticalBox)
							+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 6.0f))
							[
								SNew(STextBlock)
								.Text(FText::FromString(TEXT("EARTH GLOBE / 地球选点")))
								.Font(FCoreStyle::GetDefaultFontStyle("Bold", 20))
								.ColorAndOpacity(FSlateColor(FLinearColor(0.98f, 0.82f, 0.30f, 1.0f)))
							]
							+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 12.0f))
							[
								SNew(STextBlock)
								.Text(FText::FromString(TEXT("在地球上点击任意位置 → 以该纬度进入地面观察")))
								.AutoWrapText(true)
								.Font(FCoreStyle::GetDefaultFontStyle("Regular", 13))
								.ColorAndOpacity(FSlateColor(FLinearColor(0.72f, 0.84f, 0.96f, 1.0f)))
							]
							+ SVerticalBox::Slot().AutoHeight()
							[
								SAssignNew(GlobeValue, STextBlock)
								.Text(GetPickLabel())
								.AutoWrapText(true)
								.Font(FCoreStyle::GetDefaultFontStyle("Bold", 15))
								.ColorAndOpacity(FSlateColor(FLinearColor(0.20f, 0.90f, 0.55f, 1.0f)))
							]
							+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 6.0f, 0.0f, 12.0f))
							[
								SAssignNew(GlobePolarValue, STextBlock)
								.Text(GetPolarLabel())
								.AutoWrapText(true)
								.Font(FCoreStyle::GetDefaultFontStyle("Regular", 13))
								.ColorAndOpacity(FSlateColor(FLinearColor(0.94f, 0.72f, 0.42f, 1.0f)))
							]
							+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 14.0f))
							[
								SNew(STextBlock)
								.Text(FText::FromString(
									TEXT("图例  黄线 赤道   橙线 回归线 23.44°\n蓝线 极圈 66.56°   红线 当前直射纬度\n绿线 选中纬度   橙色/深蓝 极昼/极夜区")))
								.AutoWrapText(true)
								.Font(FCoreStyle::GetDefaultFontStyle("Regular", 12))
								.ColorAndOpacity(FSlateColor(FLinearColor(0.62f, 0.74f, 0.88f, 1.0f)))
							]
							+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 6.0f))
							[
								SNew(SButton).OnClicked_Lambda([this]()
								{
									OnGlobeEnterDelegate.ExecuteIfBound();
									return FReply::Handled();
								})
								[
									SNew(STextBlock)
									.Text(FText::FromString(TEXT("进入地面观察  →")))
									.Font(FCoreStyle::GetDefaultFontStyle("Bold", 16))
									.ColorAndOpacity(FSlateColor(FLinearColor(0.98f, 0.86f, 0.50f, 1.0f)))
								]
							]
							+ SVerticalBox::Slot().AutoHeight()
							[
								SNew(SButton).OnClicked_Lambda([this]
								{
									// Back to the orbit view; the picked latitude is kept.
									OnViewSelected.ExecuteIfBound(0);
									return FReply::Handled();
								})
								[
									SNew(STextBlock)
									.Text(FText::FromString(TEXT("关闭 / 返回轨道"))).ColorAndOpacity(FSlateColor(FLinearColor(0.86f, 0.90f, 0.96f, 1.0f)))
								]
							]
						]
					]
				]
			]
		]
	];
}

FText SGwsSubsolarWidget::GetMonthLabel() const
{
	const int32 Whole = FMath::Clamp(FMath::FloorToInt(Month), 3, 15);
	const int32 DisplayMonth = Whole > 12 ? Whole - 12 : Whole;
	return FText::FromString(FString::Printf(TEXT("月份 %d 月"), DisplayMonth));
}

FText SGwsSubsolarWidget::GetSpeedLabel() const
{
	const TCHAR* Direction = SpeedMultiplier > 0.05f ? TEXT("正向")
		: (SpeedMultiplier < -0.05f ? TEXT("反向") : TEXT("暂停"));
	return FText::FromString(FString::Printf(TEXT("速度 %s %.1fx"), Direction, SpeedMultiplier));
}

FText SGwsSubsolarWidget::GetLatitudeLabel() const
{
	const TCHAR* Hemisphere = GroundLatitude >= 0.0f ? TEXT("N") : TEXT("S");
	return FText::FromString(FString::Printf(TEXT("纬度 %.1f%s"),
		FMath::Abs(GroundLatitude), Hemisphere));
}

FText SGwsSubsolarWidget::GetPickLabel() const
{
	const TCHAR* Hemisphere = PickedLatitude >= 0.0f ? TEXT("N") : TEXT("S");
	const float Abs = FMath::Abs(PickedLatitude);
	const TCHAR* Zone = Abs >= PolarCircleLatitude
		? TEXT("（极圈内）")
		: (Abs <= CurveMaxLatitude ? TEXT("（热带）") : TEXT("（温带）"));
	return FText::FromString(FString::Printf(TEXT("选中纬度 %.1f°%s %s"),
		Abs, Hemisphere, Zone));
}

FText SGwsSubsolarWidget::GetPolarLabel() const
{
	// The polar day / night boundary is 90 - |declination|; from |decl| = 23.44
	// at the solstices it falls exactly on the polar circles (66.56 deg).
	const float Boundary = 90.0f - FMath::Abs(DeclinationDeg);
	if (Boundary >= 89.99f)
	{
		return FText::FromString(TEXT("极昼/极夜：赤纬 0°，无（春/秋分）"));
	}
	const TCHAR* Summer = DeclinationDeg >= 0.0f ? TEXT("N") : TEXT("S");
	const TCHAR* Winter = DeclinationDeg >= 0.0f ? TEXT("S") : TEXT("N");
	return FText::FromString(FString::Printf(
		TEXT("极昼 %s %.1f°以上   极夜 %s %.1f°以下  （赤纬 %.1f°）"),
		Summer, Boundary, Winter, Boundary, DeclinationDeg));
}

FText SGwsSubsolarWidget::GetPathButtonLabel() const
{
	return FText::FromString(bShowSunPath
		? TEXT("太阳轨迹：显示中  ▸ 点击隐藏")
		: TEXT("太阳轨迹：已隐藏  ▸ 点击显示"));
}

void SGwsSubsolarWidget::OnLatitudeSliderChanged(float Value)
{
	GroundLatitude = Value;
	if (LatitudeLabel.IsValid())
	{
		LatitudeLabel->SetText(GetLatitudeLabel());
	}
	OnGroundLatitudeChanged.ExecuteIfBound(GroundLatitude);
}

void SGwsSubsolarWidget::SetLatitude(float InLatitude)
{
	GroundLatitude = FMath::Clamp(InLatitude, -89.5f, 89.5f);
	if (LatitudeLabel.IsValid())
	{
		LatitudeLabel->SetText(GetLatitudeLabel());
	}
}

void SGwsSubsolarWidget::SetGlobeMode(bool bInGlobe)
{
	if (GlobeLayer.IsValid())
	{
		GlobeLayer->SetVisibility(bInGlobe ? EVisibility::Visible : EVisibility::Collapsed);
	}
	// The globe sheet is opaque, but collapsing the orbit panels keeps them
	// from stealing mouse input and from flashing through during the fade.
	if (LeftPanel.IsValid())
	{
		LeftPanel->SetVisibility(bInGlobe ? EVisibility::Collapsed : EVisibility::Visible);
	}
}

void SGwsSubsolarWidget::SetGlobeState(float InDeclinationDeg, float InPickedLatDeg)
{
	DeclinationDeg = InDeclinationDeg;
	PickedLatitude = FMath::Clamp(InPickedLatDeg, -89.5f, 89.5f);
	if (GlobePicker.IsValid())
	{
		GlobePicker->SetState(DeclinationDeg, PickedLatitude);
	}
	if (GlobeValue.IsValid())
	{
		GlobeValue->SetText(GetPickLabel());
	}
	if (GlobePolarValue.IsValid())
	{
		GlobePolarValue->SetText(GetPolarLabel());
	}
}

void SGwsSubsolarWidget::SetGroundPathVisible(bool bVisible)
{
	bShowSunPath = bVisible;
	if (PathButtonLabel.IsValid())
	{
		PathButtonLabel->SetText(GetPathButtonLabel());
	}
}

void SGwsSubsolarWidget::OnGlobePicked(float LatitudeDeg)
{
	PickedLatitude = LatitudeDeg;
	if (GlobeValue.IsValid())
	{
		GlobeValue->SetText(GetPickLabel());
	}
	OnGlobeLatitudePicked.ExecuteIfBound(LatitudeDeg);
}

FReply SGwsSubsolarWidget::OnPathClicked()
{
	bShowSunPath = !bShowSunPath;
	if (PathButtonLabel.IsValid())
	{
		PathButtonLabel->SetText(GetPathButtonLabel());
	}
	OnGroundPathToggled.ExecuteIfBound(bShowSunPath);
	return FReply::Handled();
}

void SGwsSubsolarWidget::SetGroundMode(bool bInGround)
{
	if (LatitudeRow.IsValid())
	{
		LatitudeRow->SetVisibility(bInGround ? EVisibility::Visible : EVisibility::Collapsed);
	}
	if (GroundInfo.IsValid())
	{
		GroundInfo->SetVisibility(bInGround ? EVisibility::Visible : EVisibility::Collapsed);
	}
	if (CompassRow.IsValid())
	{
		CompassRow->SetVisibility(bInGround ? EVisibility::Visible : EVisibility::Collapsed);
	}
	if (CompassBox.IsValid())
	{
		CompassBox->SetVisibility(bInGround ? EVisibility::Visible : EVisibility::Collapsed);
	}
}

void SGwsSubsolarWidget::SetCompassState(float InSunAzimuthDeg, float InRiseAzimuthDeg,
	float InSetAzimuthDeg, float InViewAzimuthDeg, bool bHasCrossing)
{
	if (CompassRose.IsValid())
	{
		CompassRose->SetState(InSunAzimuthDeg, InRiseAzimuthDeg, InSetAzimuthDeg,
			InViewAzimuthDeg, bHasCrossing);
	}
}

void SGwsSubsolarWidget::SetGroundInfo(const FString& InInfo)
{
	if (GroundInfo.IsValid())
	{
		GroundInfo->SetText(FText::FromString(InInfo));
	}
}

void SGwsSubsolarWidget::OnSpeedSliderChanged(float Value)
{
	SpeedMultiplier = Value;
	if (SpeedLabel.IsValid())
	{
		SpeedLabel->SetText(GetSpeedLabel());
	}
	OnSpeedChanged.ExecuteIfBound(SpeedMultiplier);
}

void SGwsSubsolarWidget::OnMonthSliderChanged(float Value)
{
	Month = Value;
	if (MonthLabel.IsValid())
	{
		MonthLabel->SetText(GetMonthLabel());
	}
	if (Curve.IsValid())
	{
		Curve->SetMonth(Month);
	}
	OnMonthChanged.ExecuteIfBound(Month);
}

void SGwsSubsolarWidget::JumpToMonth(float Value)
{
	Month = Value;
	if (MonthSlider.IsValid())
	{
		MonthSlider->SetValue(Month);
	}
	if (MonthLabel.IsValid())
	{
		MonthLabel->SetText(GetMonthLabel());
	}
	if (Curve.IsValid())
	{
		Curve->SetMonth(Month);
	}
	OnMonthChanged.ExecuteIfBound(Month);
}

FReply SGwsSubsolarWidget::OnPlayClicked()
{
	bPlaying = !bPlaying;
	if (PlayLabel.IsValid())
	{
		PlayLabel->SetText(FText::FromString(bPlaying ? TEXT("暂停") : TEXT("播放")));
	}
	OnPlayToggled.ExecuteIfBound();
	return FReply::Handled();
}

FReply SGwsSubsolarWidget::OnViewClicked(int32 ViewId)
{
	OnViewSelected.ExecuteIfBound(ViewId);
	return FReply::Handled();
}

void SGwsSubsolarWidget::OnLayerChanged(int32 LayerId, ECheckBoxState State)
{
	OnLayerChangedDelegate.ExecuteIfBound(LayerId, State == ECheckBoxState::Checked);
}

void SGwsSubsolarWidget::SetMonth(float InMonth)
{
	Month = InMonth;
	if (MonthLabel.IsValid())
	{
		MonthLabel->SetText(GetMonthLabel());
	}
	if (MonthSlider.IsValid())
	{
		MonthSlider->SetValue(Month);
	}
	if (Curve.IsValid())
	{
		Curve->SetMonth(Month);
	}
}

void SGwsSubsolarWidget::SetPlaying(bool bInPlaying)
{
	bPlaying = bInPlaying;
	if (PlayLabel.IsValid())
	{
		PlayLabel->SetText(FText::FromString(bPlaying ? TEXT("暂停") : TEXT("播放")));
	}
}

void SGwsSubsolarWidget::SetReadout(const FGwsSubsolarReadout& Readout)
{
	const auto Apply = [](const TSharedPtr<STextBlock>& Text, const TCHAR* Label, const FString& Value)
	{
		if (Text.IsValid())
		{
			Text->SetText(FText::FromString(FString::Printf(TEXT("%s  %s"), Label, *Value)));
		}
	};
	Apply(MonthValue, TEXT("月份"), Readout.MonthText);
	Apply(TermValue, TEXT("节气"), Readout.TermText);
	Apply(SeasonValue, TEXT("季节"), Readout.SeasonText);
	Apply(SubsolarValue, TEXT("直射点纬度"), Readout.SubsolarText);
	Apply(DistanceValue, TEXT("日地距离"), Readout.DistanceText);
	Apply(SpeedValue, TEXT("公转速度"), Readout.SpeedText);
}
