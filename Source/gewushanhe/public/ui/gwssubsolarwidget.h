// Copyright HerryABU. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SLeafWidget.h"
#include "ui/gwsastronomywidget.h"

class SCheckBox;
class SSlider;
class STextBlock;

DECLARE_DELEGATE_OneParam(FOnGwsSubsolarMonthChanged, float /*Month*/);
DECLARE_DELEGATE_OneParam(FOnGwsSubsolarSpeedChanged, float /*SpeedMultiplier*/);
DECLARE_DELEGATE_OneParam(FOnGwsSubsolarLatitudeChanged, float /*LatitudeDeg*/);
DECLARE_DELEGATE_TwoParams(FOnGwsSubsolarLayerChanged, int32 /*LayerId*/, bool /*bVisible*/);
DECLARE_DELEGATE_OneParam(FOnGwsSubsolarViewSelected, int32 /*0=top 1=side 2=follow*/);
DECLARE_DELEGATE(FOnGwsSubsolarPlayToggled);
DECLARE_DELEGATE(FOnGwsSubsolarReturn);
DECLARE_DELEGATE(FOnGwsSubsolarToDiurnal);
DECLARE_DELEGATE_OneParam(FOnGwsGlobePathToggled, bool /*bVisible*/);
DECLARE_DELEGATE_OneParam(FOnGwsGlobeLatPicked, float /*LatitudeDeg*/);
DECLARE_DELEGATE(FOnGwsGlobeEnter);

/** Annual subsolar-latitude cycle, drawn with official Slate primitives. */
class SSubsolarCurve : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SSubsolarCurve) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	void SetMonth(float InMonth);

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
		const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
		int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;
	virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override;

private:
	float Month = 3.0f;
};

/** Plain readout strings; the game mode owns all astronomy formatting. */
struct FGwsSubsolarReadout
{
	FString MonthText;
	FString TermText;
	FString SeasonText;
	FString SubsolarText;
	FString DistanceText;
	FString SpeedText;
};

/**
 * Plan-view compass rose for the ground stage: N/E/S/W plus the Chinese names,
 * sun bearing, sunrise / sunset bearings and the current view direction. The
 * 3D deck letters are billboarded, but a first-person eye can only see a slice
 * of the horizon at a time, so the rose is what guarantees "east is here" is
 * always readable no matter where the camera points.
 */
class SCompassRose : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SCompassRose) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	void SetState(float InSunAzimuthDeg, float InRiseAzimuthDeg, float InSetAzimuthDeg,
		float InViewAzimuthDeg, bool bInHasCrossing);

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
		const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
		int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;
	virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override;

private:
	float SunAzimuthDeg = 90.0f;
	float RiseAzimuthDeg = 90.0f;
	float SetAzimuthDeg = 270.0f;
	float ViewAzimuthDeg = 90.0f;
	bool bHasCrossing = true;
};

/**
 * Orthographic lat/long globe used as the "pick a place" page: parallels and
 * meridians every 15 deg, plus the equator / tropics / polar circles, the live
 * subsolar parallel and the polar-day / polar-night bands for the current month.
 * A click anywhere on the disc is converted back to a latitude, so the polar
 * caps are directly reachable and polar day / night can be demonstrated.
 */
class SGlobePicker : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SGlobePicker) {}
		SLATE_EVENT(FOnGwsGlobeLatPicked, OnLatitudePicked)
		SLATE_EVENT(FOnGwsGlobeEnter, OnEnterRequested)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	void SetState(float InDeclinationDeg, float InPickedLatDeg);

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
		const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
		int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;
	virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override;

	virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseMove(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseButtonUp(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;

private:
	void PickAt(const FGeometry& MyGeometry, const FVector2D& ScreenPosition);

	FOnGwsGlobeLatPicked OnLatitudePicked;
	/** Fire only for a clean click (press + release without dragging), which
	 *  is the "click a place and go there" gesture. A drag is just tuning. */
	FOnGwsGlobeEnter OnEnterRequested;
	float DeclinationDeg = 0.0f;
	float PickedLatDeg = 39.9f;
	bool bDragging = false;
	bool bDragged = false;
	FVector2D PressScreenPos = FVector2D::ZeroVector;
};

/**
 * Slate overlay for the revolution / subsolar-point stage. It ports the
 * teaching elements of the reference page: month scrubber, solar-term
 * shortcuts, annual cycle chart, layer toggles and top / side / follow views.
 */
class SGwsSubsolarWidget : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SGwsSubsolarWidget) {}
		SLATE_EVENT(FOnGwsSubsolarMonthChanged, OnMonthChanged)
		SLATE_EVENT(FOnGwsSubsolarSpeedChanged, OnSpeedChanged)
		SLATE_EVENT(FOnGwsSubsolarLatitudeChanged, OnGroundLatitudeChanged)
		SLATE_EVENT(FOnGwsSubsolarLayerChanged, OnLayerChanged)
		SLATE_EVENT(FOnGwsSubsolarViewSelected, OnViewSelected)
		SLATE_EVENT(FOnGwsSubsolarPlayToggled, OnPlayToggled)
		SLATE_EVENT(FOnGwsSubsolarReturn, OnReturn)
		SLATE_EVENT(FOnGwsSubsolarToDiurnal, OnToDiurnal)
		SLATE_EVENT(FOnGwsGlobePathToggled, OnGroundPathToggled)
		SLATE_EVENT(FOnGwsGlobeLatPicked, OnGlobeLatitudePicked)
		SLATE_EVENT(FOnGwsGlobeEnter, OnGlobeEnter)
		SLATE_EVENT(FOnGwsAstroViewDrag, OnViewDrag)
		SLATE_EVENT(FOnGwsAstroViewPan, OnViewPan)
		SLATE_EVENT(FOnGwsAstroViewZoom, OnViewZoom)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	void SetReadout(const FGwsSubsolarReadout& Readout);
	void SetMonth(float InMonth);
	void SetPlaying(bool bPlaying);
	void SetGroundMode(bool bInGround);
	void SetLatitude(float InLatitude);
	void SetGroundInfo(const FString& InInfo);

	// Globe picker page.
	void SetGlobeMode(bool bInGlobe);
	void SetGlobeState(float InDeclinationDeg, float InPickedLatDeg);
	void SetGroundPathVisible(bool bVisible);
	void SetCompassState(float InSunAzimuthDeg, float InRiseAzimuthDeg,
		float InSetAzimuthDeg, float InViewAzimuthDeg, bool bHasCrossing);

private:
	FText GetMonthLabel() const;
	FText GetSpeedLabel() const;
	FText GetLatitudeLabel() const;
	FText GetPickLabel() const;
	FText GetPolarLabel() const;
	FText GetPathButtonLabel() const;
	void OnMonthSliderChanged(float Value);
	void OnLatitudeSliderChanged(float Value);
	void OnSpeedSliderChanged(float Value);
	void JumpToMonth(float Value);
	FReply OnPlayClicked();
	FReply OnViewClicked(int32 ViewId);
	FReply OnPathClicked();
	void OnLayerChanged(int32 LayerId, ECheckBoxState State);
	void OnGlobePicked(float LatitudeDeg);

	FOnGwsSubsolarMonthChanged OnMonthChanged;
	FOnGwsSubsolarSpeedChanged OnSpeedChanged;
	FOnGwsSubsolarLatitudeChanged OnGroundLatitudeChanged;
	FOnGwsSubsolarLayerChanged OnLayerChangedDelegate;
	FOnGwsSubsolarViewSelected OnViewSelected;
	FOnGwsSubsolarPlayToggled OnPlayToggled;
	FOnGwsSubsolarReturn OnReturn;
	FOnGwsSubsolarToDiurnal OnToDiurnal;
	FOnGwsGlobePathToggled OnGroundPathToggled;
	FOnGwsGlobeLatPicked OnGlobeLatitudePicked;
	FOnGwsGlobeEnter OnGlobeEnterDelegate;

	float Month = 3.0f;
	float SpeedMultiplier = 1.0f;
	float GroundLatitude = 39.9f;
	float DeclinationDeg = 0.0f;
	float PickedLatitude = 39.9f;
	bool bPlaying = true;
	bool bShowSunPath = true;

	TSharedPtr<STextBlock> MonthLabel;
	TSharedPtr<STextBlock> SpeedLabel;
	TSharedPtr<SWidget> LatitudeRow;
	TSharedPtr<STextBlock> LatitudeLabel;
	TSharedPtr<STextBlock> GroundInfo;
	TSharedPtr<SSlider> MonthSlider;
	TSharedPtr<STextBlock> MonthValue;
	TSharedPtr<STextBlock> TermValue;
	TSharedPtr<STextBlock> SeasonValue;
	TSharedPtr<STextBlock> SubsolarValue;
	TSharedPtr<STextBlock> DistanceValue;
	TSharedPtr<STextBlock> SpeedValue;
	TSharedPtr<STextBlock> PlayLabel;
	TSharedPtr<STextBlock> PathButtonLabel;
	TSharedPtr<SSubsolarCurve> Curve;

	// Globe page: full-screen layer with the painted sphere and its readouts.
	TSharedPtr<SWidget> LeftPanel;
	TSharedPtr<SWidget> GlobeLayer;
	TSharedPtr<SGlobePicker> GlobePicker;
	TSharedPtr<STextBlock> GlobeValue;
	TSharedPtr<STextBlock> GlobePolarValue;
	TSharedPtr<SWidget> CompassRow;
	TSharedPtr<SWidget> CompassBox;
	TSharedPtr<SCompassRose> CompassRose;
};
