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

private:
	FText GetMonthLabel() const;
	FText GetSpeedLabel() const;
	FText GetLatitudeLabel() const;
	void OnMonthSliderChanged(float Value);
	void OnLatitudeSliderChanged(float Value);
	void OnSpeedSliderChanged(float Value);
	void JumpToMonth(float Value);
	FReply OnPlayClicked();
	FReply OnViewClicked(int32 ViewId);
	void OnLayerChanged(int32 LayerId, ECheckBoxState State);

	FOnGwsSubsolarMonthChanged OnMonthChanged;
	FOnGwsSubsolarSpeedChanged OnSpeedChanged;
	FOnGwsSubsolarLatitudeChanged OnGroundLatitudeChanged;
	FOnGwsSubsolarLayerChanged OnLayerChangedDelegate;
	FOnGwsSubsolarViewSelected OnViewSelected;
	FOnGwsSubsolarPlayToggled OnPlayToggled;
	FOnGwsSubsolarReturn OnReturn;
	FOnGwsSubsolarToDiurnal OnToDiurnal;

	float Month = 3.0f;
	float SpeedMultiplier = 1.0f;
	float GroundLatitude = 39.9f;
	bool bPlaying = true;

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
	TSharedPtr<SSubsolarCurve> Curve;
};
