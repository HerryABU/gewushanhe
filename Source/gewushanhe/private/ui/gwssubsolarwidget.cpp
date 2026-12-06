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
				SNew(SBorder)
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
						.MinValue(-60.0f)
						.MaxValue(60.0f)
						.Value(GroundLatitude)
						.OnValueChanged_Lambda([this](float Value) { OnLatitudeSliderChanged(Value); })
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(8.0f, 0.0f, 0.0f, 0.0f))
					[
						SNew(STextBlock).Text(FText::FromString(TEXT("地面观测纬度")))
						.Font(FCoreStyle::GetDefaultFontStyle("Regular", 12))
						.ColorAndOpacity(FSlateColor(FLinearColor(0.60f, 0.72f, 0.84f, 1.0f)))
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
	GroundLatitude = FMath::Clamp(InLatitude, -60.0f, 60.0f);
	if (LatitudeLabel.IsValid())
	{
		LatitudeLabel->SetText(GetLatitudeLabel());
	}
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
