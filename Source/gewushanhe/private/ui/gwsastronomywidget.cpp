// Copyright HerryABU. All Rights Reserved.

#include "ui/gwsastronomywidget.h"

#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"
#include "ui/gwsformulawidget.h"

namespace
{
	TSharedRef<SWidget> MakeReadout(TSharedPtr<STextBlock>& OutText, const TCHAR* Label)
	{
		OutText = SNew(STextBlock)
			.Text(FText::FromString(FString::Printf(TEXT("%s  --"), Label)))
			.Font(FCoreStyle::GetDefaultFontStyle("Regular", 13))
			.ColorAndOpacity(FSlateColor(FLinearColor(0.86f, 0.92f, 0.98f, 1.0f)));
		return OutText.ToSharedRef();
	}
}

void SGwsAstronomyWidget::Construct(const FArguments& InArgs)
{
	OnParamsChanged = InArgs._OnParamsChanged;
	OnViewDrag = InArgs._OnViewDrag;
	OnViewPan = InArgs._OnViewPan;
	OnViewZoom = InArgs._OnViewZoom;
	OnReturn = InArgs._OnReturn;
	OnToSubsolar = InArgs._OnToSubsolar;

	const FSlateColor PanelText(FLinearColor(0.86f, 0.92f, 0.98f, 1.0f));
	const FSlateColor LabelText(FLinearColor(0.72f, 0.86f, 1.00f, 1.0f));

	ChildSlot
	[
		SNew(SOverlay)
		+ SOverlay::Slot()
		[
			SNew(SGwsAstroViewportSurface)
			.OnViewDrag(OnViewDrag)
			.OnViewPan(OnViewPan)
			.OnViewZoom(OnViewZoom)
		]
		+ SOverlay::Slot()
		.HAlign(HAlign_Left)
		.VAlign(VAlign_Top)
		.Padding(FMargin(16.0f, 16.0f))
		[
			SNew(SBox)
			.WidthOverride(450.0f)
			[
				SNew(SBorder)
				.BorderBackgroundColor(FLinearColor(0.02f, 0.05f, 0.09f, 0.92f))
				.Padding(FMargin(16.0f))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 12.0f))
					[
						SNew(STextBlock)
						.Text(FText::FromString(TEXT("SUN-EARTH INTERACTIVE / 日-地交互演示")))
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 17))
						.ColorAndOpacity(FSlateColor(FLinearColor(0.98f, 0.82f, 0.30f, 1.0f)))
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 8.0f))
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
						[
							SAssignNew(LatitudeLabel, STextBlock)
							.Text(GetLatitudeLabel())
							.Font(FCoreStyle::GetDefaultFontStyle("Regular", 13))
							.ColorAndOpacity(LabelText)
						]
						+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center).Padding(FMargin(10.0f, 0.0f, 0.0f, 0.0f))
						[
							SNew(SSlider)
							.MinValue(-90.0f)
							.MaxValue(90.0f)
							.Value(LatitudeDeg)
							.OnValueChanged(this, &SGwsAstronomyWidget::OnLatitudeChanged)
						]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 8.0f))
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
						[
							SAssignNew(DayLabel, STextBlock)
							.Text(GetDayLabel())
							.Font(FCoreStyle::GetDefaultFontStyle("Regular", 13))
							.ColorAndOpacity(LabelText)
						]
						+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center).Padding(FMargin(10.0f, 0.0f, 0.0f, 0.0f))
						[
							SNew(SSlider)
							.MinValue(1.0f)
							.MaxValue(365.0f)
							.Value(DayOfYear)
							.OnValueChanged(this, &SGwsAstronomyWidget::OnDayChanged)
						]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 10.0f))
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
						[
							SAssignNew(HourLabel, STextBlock)
							.Text(GetHourLabel())
							.Font(FCoreStyle::GetDefaultFontStyle("Regular", 13))
							.ColorAndOpacity(LabelText)
						]
						+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center).Padding(FMargin(10.0f, 0.0f, 0.0f, 0.0f))
						[
							SNew(SSlider)
							.MinValue(0.0f)
							.MaxValue(24.0f)
							.Value(HourUtc)
							.OnValueChanged(this, &SGwsAstronomyWidget::OnHourChanged)
						]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 4.0f, 0.0f, 8.0f))
					[
						MakeReadout(DateValue, TEXT("DATE"))
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 4.0f))
					[
						MakeReadout(SeasonValue, TEXT("SEASON"))
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 4.0f))
					[
						MakeReadout(DeclinationValue, TEXT("DECLINATION"))
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 4.0f))
					[
						MakeReadout(ElevationValue, TEXT("NOON ALTITUDE"))
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 4.0f))
					[
						MakeReadout(AzimuthValue, TEXT("AZIMUTH"))
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 4.0f))
					[
						MakeReadout(RiseSetValue, TEXT("RISE / SET"))
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 10.0f))
					[
						MakeReadout(SubsolarValue, TEXT("SUBSOLAR LAT"))
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 8.0f))
					[
						SAssignNew(FormulaReadout, SGwsFormulaWidget)
						.TextSize(14.0f)
						.Color(FLinearColor(0.95f, 0.95f, 0.90f, 1.0f))
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 8.0f))
					[
						SNew(STextBlock)
						.Text(FText::FromString(TEXT("左键拖动旋转 / RIGHT-DRAG PAN / WHEEL ZOOM")))
						.Font(FCoreStyle::GetDefaultFontStyle("Regular", 12))
						.ColorAndOpacity(FSlateColor(FLinearColor(0.60f, 0.72f, 0.84f, 1.0f)))
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 6.0f))
					[
						SNew(SButton)
						.OnClicked_Lambda([this]() -> FReply
						{
							OnToSubsolar.ExecuteIfBound();
							return FReply::Handled();
						})
						[
							SNew(STextBlock)
							.Text(FText::FromString(TEXT("公转直射点 / SUBSOLAR MODE")))
							.ColorAndOpacity(PanelText)
						]
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(SButton)
						.OnClicked_Lambda([this]() -> FReply
						{
							OnReturn.ExecuteIfBound();
							return FReply::Handled();
						})
						[
							SNew(STextBlock)
							.Text(FText::FromString(TEXT("返回入口 / RETURN TO GATE")))
							.ColorAndOpacity(PanelText)
						]
					]
				]
			]
		]
	];
}

void SGwsAstroViewportSurface::Construct(const FArguments& InArgs)
{
	OnViewDrag = InArgs._OnViewDrag;
	OnViewPan = InArgs._OnViewPan;
	OnViewZoom = InArgs._OnViewZoom;
	ChildSlot[
		SNew(SBorder)
		.BorderImage(FCoreStyle::Get().GetBrush("NoBorder"))
	];
}

FReply SGwsAstroViewportSurface::OnMouseButtonDown(const FGeometry&, const FPointerEvent& MouseEvent)
{
	if (MouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		bOrbitDragging = true;
	}
	else if (MouseEvent.GetEffectingButton() == EKeys::RightMouseButton)
	{
		bPanDragging = true;
	}
	return FReply::Handled().CaptureMouse(SharedThis(this));
}

FReply SGwsAstroViewportSurface::OnMouseMove(const FGeometry&, const FPointerEvent& MouseEvent)
{
	const FVector2D Delta = MouseEvent.GetCursorDelta();
	if (bOrbitDragging)
	{
		OnViewDrag.ExecuteIfBound(Delta.X * 0.35f, -Delta.Y * 0.35f);
	}
	else if (bPanDragging)
	{
		OnViewPan.ExecuteIfBound(Delta.X, Delta.Y);
	}
	return FReply::Handled();
}

FReply SGwsAstroViewportSurface::OnMouseButtonUp(const FGeometry&, const FPointerEvent&)
{
	bOrbitDragging = false;
	bPanDragging = false;
	return FReply::Handled().ReleaseMouseCapture();
}

FReply SGwsAstroViewportSurface::OnMouseWheel(const FGeometry&, const FPointerEvent& MouseEvent)
{
	OnViewZoom.ExecuteIfBound(MouseEvent.GetWheelDelta() * 240.0f);
	return FReply::Handled();
}

FText SGwsAstronomyWidget::GetLatitudeLabel() const
{
	return FText::FromString(FString::Printf(TEXT("LAT  %+5.1f"), LatitudeDeg));
}

FText SGwsAstronomyWidget::GetDayLabel() const
{
	return FText::FromString(FString::Printf(TEXT("DAY  %d/365"), FMath::RoundToInt(DayOfYear)));
}

FText SGwsAstronomyWidget::GetHourLabel() const
{
	const int32 Hours = FMath::Clamp(FMath::FloorToInt(HourUtc), 0, 23);
	const int32 Minutes = FMath::Clamp(FMath::RoundToInt((HourUtc - Hours) * 60.0f), 0, 59);
	return FText::FromString(FString::Printf(TEXT("UTC  %02d:%02d"), Hours, Minutes));
}

void SGwsAstronomyWidget::OnLatitudeChanged(float Value)
{
	LatitudeDeg = Value;
	if (LatitudeLabel.IsValid())
	{
		LatitudeLabel->SetText(GetLatitudeLabel());
	}
	BroadcastParams();
}

void SGwsAstronomyWidget::OnDayChanged(float Value)
{
	DayOfYear = Value;
	if (DayLabel.IsValid())
	{
		DayLabel->SetText(GetDayLabel());
	}
	BroadcastParams();
}

void SGwsAstronomyWidget::OnHourChanged(float Value)
{
	HourUtc = Value;
	if (HourLabel.IsValid())
	{
		HourLabel->SetText(GetHourLabel());
	}
	BroadcastParams();
}

void SGwsAstronomyWidget::BroadcastParams() const
{
	OnParamsChanged.ExecuteIfBound(LatitudeDeg, FMath::RoundToInt(DayOfYear), HourUtc);
}

void SGwsAstronomyWidget::SetReadout(const FGwsAstroReadout& Readout)
{
	const auto Apply = [](const TSharedPtr<STextBlock>& Text, const TCHAR* Label, const FString& Value)
	{
		if (Text.IsValid())
		{
			Text->SetText(FText::FromString(FString::Printf(TEXT("%s  %s"), Label, *Value)));
		}
	};
	Apply(DateValue, TEXT("DATE"), Readout.DateText);
	Apply(SeasonValue, TEXT("SEASON"), Readout.SeasonText);
	Apply(DeclinationValue, TEXT("DECLINATION"), Readout.DeclinationText);
	Apply(ElevationValue, TEXT("NOON ALTITUDE"), Readout.ElevationText);
	Apply(AzimuthValue, TEXT("AZIMUTH"), Readout.AzimuthText);
	Apply(RiseSetValue, TEXT("RISE / SET"), Readout.RiseSetText);
	Apply(SubsolarValue, TEXT("SUBSOLAR LAT"), Readout.SubsolarText);
	if (FormulaReadout.IsValid())
	{
		// 公式渲染统一走 LTX/MicroTeX，不再用普通文本拼数学式
		const FString Latex = FString::Printf(TEXT("$\\delta=%s,\\ h=%s,\\ A=%s$"),
			*Readout.DeclinationText, *Readout.ElevationText, *Readout.AzimuthText);
		FormulaReadout->SetFormula(Latex);
	}
}
