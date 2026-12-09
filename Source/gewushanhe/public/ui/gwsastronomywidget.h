// Copyright HerryABU. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class STextBlock;
class SSlider;
class SGwsFormulaWidget;

DECLARE_DELEGATE_ThreeParams(FOnGwsAstroParamsChanged, float /*LatitudeDeg*/, int32 /*DayOfYear*/, float /*HourUtc*/);
DECLARE_DELEGATE_TwoParams(FOnGwsAstroViewDrag, float /*DeltaYaw*/, float /*DeltaPitch*/);
DECLARE_DELEGATE_TwoParams(FOnGwsAstroViewPan, float /*DeltaX*/, float /*DeltaY*/);
DECLARE_DELEGATE_OneParam(FOnGwsAstroViewZoom, float /*DeltaDistance*/);
DECLARE_DELEGATE(FOnGwsAstroReturn);
DECLARE_DELEGATE(FOnGwsAstroToSubsolar);

/** Full-viewport mouse surface: forwards orbit / pan / zoom to the owner. */
class SGwsAstroViewportSurface : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SGwsAstroViewportSurface) {}
		SLATE_EVENT(FOnGwsAstroViewDrag, OnViewDrag)
		SLATE_EVENT(FOnGwsAstroViewPan, OnViewPan)
		SLATE_EVENT(FOnGwsAstroViewZoom, OnViewZoom)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseMove(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseButtonUp(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseWheel(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;

private:
	FOnGwsAstroViewDrag OnViewDrag;
	FOnGwsAstroViewPan OnViewPan;
	FOnGwsAstroViewZoom OnViewZoom;
	bool bOrbitDragging = false;
	bool bPanDragging = false;
};

/** Plain strings so the game mode owns all astronomy formatting. */
struct FGwsAstroReadout
{
	FString DateText;
	FString DeclinationText;
	FString ElevationText;
	FString AzimuthText;
	FString RiseSetText;
	FString SubsolarText;
	FString SeasonText;
};

/**
 * Interactive overlay for the astronomy levels. The lower Slate layer swallows
 * viewport mouse input and reports orbit/pan/zoom deltas; the upper layer hosts
 * the official SSlider controls and a live readout panel.
 */
class SGwsAstronomyWidget : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SGwsAstronomyWidget) {}
		SLATE_EVENT(FOnGwsAstroParamsChanged, OnParamsChanged)
		SLATE_EVENT(FOnGwsAstroViewDrag, OnViewDrag)
		SLATE_EVENT(FOnGwsAstroViewPan, OnViewPan)
		SLATE_EVENT(FOnGwsAstroViewZoom, OnViewZoom)
		SLATE_EVENT(FOnGwsAstroReturn, OnReturn)
		SLATE_EVENT(FOnGwsAstroToSubsolar, OnToSubsolar)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	void SetReadout(const FGwsAstroReadout& Readout);

private:
	FText GetLatitudeLabel() const;
	FText GetDayLabel() const;
	FText GetHourLabel() const;
	void OnLatitudeChanged(float Value);
	void OnDayChanged(float Value);
	void OnHourChanged(float Value);
	void BroadcastParams() const;

	FOnGwsAstroParamsChanged OnParamsChanged;
	FOnGwsAstroViewDrag OnViewDrag;
	FOnGwsAstroViewPan OnViewPan;
	FOnGwsAstroViewZoom OnViewZoom;
	FOnGwsAstroReturn OnReturn;
	FOnGwsAstroToSubsolar OnToSubsolar;

	float LatitudeDeg = 39.9f;
	float DayOfYear = 172.0f;
	float HourUtc = 12.0f;

	TSharedPtr<STextBlock> LatitudeLabel;
	TSharedPtr<STextBlock> DayLabel;
	TSharedPtr<STextBlock> HourLabel;
	TSharedPtr<STextBlock> DateValue;
	TSharedPtr<STextBlock> DeclinationValue;
	TSharedPtr<STextBlock> ElevationValue;
	TSharedPtr<STextBlock> AzimuthValue;
	TSharedPtr<STextBlock> RiseSetValue;
	TSharedPtr<STextBlock> SubsolarValue;
	TSharedPtr<STextBlock> SeasonValue;
	// LTX/MicroTeX 数学文字读数（统一公式渲染出口）
	TSharedPtr<SGwsFormulaWidget> FormulaReadout;
};
