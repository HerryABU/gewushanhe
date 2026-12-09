// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "ui/gwschartwidget.h"
#include "gwsdrawgeometry.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"

namespace
{
	constexpr float ChartMarginLeft = 52.0f;
	constexpr float ChartMarginRight = 18.0f;
	constexpr float ChartMarginTop = 32.0f;
	constexpr float ChartMarginBottom = 42.0f;
	constexpr int32 CurveSamples = 96;

	FLinearColor GwsChartAxisColor() { return FLinearColor(0.62f, 0.68f, 0.78f, 0.85f); }
	FLinearColor GwsChartGridColor() { return FLinearColor(0.35f, 0.42f, 0.55f, 0.35f); }
	FLinearColor GwsChartPointColor() { return FLinearColor(0.43f, 0.85f, 1.0f, 1.0f); }
	FLinearColor GwsChartCurveColor() { return FLinearColor(1.0f, 0.72f, 0.36f, 1.0f); }
	FLinearColor GwsChartResidualColor() { return FLinearColor(1.0f, 0.42f, 0.42f, 0.75f); }

	/** 取数据范围，留 8% 余量；全相等时给 ±1 防除零。 */
	void GwsChartRange(const TArray<double>& Vals, double& OutMin, double& OutMax)
	{
		if (Vals.Num() == 0)
		{
			OutMin = -1.0; OutMax = 1.0;
			return;
		}
		double Lo = Vals[0], Hi = Vals[0];
		for (double V : Vals)
		{
			if (FMath::IsFinite(V)) { Lo = FMath::Min(Lo, V); Hi = FMath::Max(Hi, V); }
		}
		const double Span = Hi - Lo;
		if (FMath::IsNearlyZero(Span))
		{
			OutMin = Lo - 1.0; OutMax = Hi + 1.0;
		}
		else
		{
			OutMin = Lo - Span * 0.08;
			OutMax = Hi + Span * 0.08;
		}
	}
}

void SGwsChartWidget::Construct(const FArguments& InArgs)
{
	Title = InArgs._Title;
	DesiredSize = InArgs._Size;
	bShowResiduals = InArgs._ShowResiduals;
}

void SGwsChartWidget::SetData(const TArray<double>& X, const TArray<double>& Y, GwsFit::EGwsFitType Type)
{
	Xs = X;
	Ys = Y;
	FitResult = GwsFit::Fit(Xs, Ys, Type);
}

void SGwsChartWidget::AddPoint(double X, double Y)
{
	Xs.Add(X);
	Ys.Add(Y);
	FitResult = GwsFit::Fit(Xs, Ys, FitResult.Type);
}

void SGwsChartWidget::Clear()
{
	Xs.Reset();
	Ys.Reset();
	FitResult = GwsFit::FGwsFitResult();
}

FVector2D SGwsChartWidget::DataToCanvas(double X, double Y, const FVector2D& CanvasSize,
	double XMin, double XMax, double YMin, double YMax) const
{
	const float PlotW = CanvasSize.X - ChartMarginLeft - ChartMarginRight;
	const float PlotH = CanvasSize.Y - ChartMarginTop - ChartMarginBottom;
	const double TX = (X - XMin) / (XMax - XMin);
	const double TY = (Y - YMin) / (YMax - YMin);
	return FVector2D(
		ChartMarginLeft + static_cast<float>(TX) * PlotW,
		CanvasSize.Y - ChartMarginBottom - static_cast<float>(TY) * PlotH);
}

int32 SGwsChartWidget::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
	const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
	int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	const FVector2D Size = AllottedGeometry.GetLocalSize();
	const FPaintGeometry PaintGeom = AllottedGeometry.ToPaintGeometry();
	const int32 BaseLayer = LayerId;

	// 背景
	FSlateDrawElement::MakeBox(OutDrawElements, BaseLayer, PaintGeom,
		FCoreStyle::Get().GetBrush("WhiteBrush"), ESlateDrawEffect::None,
		FLinearColor(0.04f, 0.06f, 0.11f, 1.0f));

	double XMin = -1.0, XMax = 1.0, YMin = -1.0, YMax = 1.0;
	GwsChartRange(Xs, XMin, XMax);
	GwsChartRange(Ys, YMin, YMax);

	// 网格（5 条水平 + 5 条垂直）
	const int32 GridLines = 5;
	for (int32 i = 0; i <= GridLines; ++i)
	{
		const double T = static_cast<double>(i) / GridLines;
		const float XPos = ChartMarginLeft + static_cast<float>(T) * (Size.X - ChartMarginLeft - ChartMarginRight);
		const float YPos = ChartMarginTop + static_cast<float>(T) * (Size.Y - ChartMarginTop - ChartMarginBottom);
		TArray<FVector2D> VLine; VLine.Add(FVector2D(XPos, ChartMarginTop)); VLine.Add(FVector2D(XPos, Size.Y - ChartMarginBottom));
		TArray<FVector2D> HLine; HLine.Add(FVector2D(ChartMarginLeft, YPos)); HLine.Add(FVector2D(Size.X - ChartMarginRight, YPos));
		FSlateDrawElement::MakeLines(OutDrawElements, BaseLayer + 1, PaintGeom, VLine, ESlateDrawEffect::None, GwsChartGridColor(), false, 1.0f);
		FSlateDrawElement::MakeLines(OutDrawElements, BaseLayer + 1, PaintGeom, HLine, ESlateDrawEffect::None, GwsChartGridColor(), false, 1.0f);
	}

	// 坐标轴
	TArray<FVector2D> AxisX; AxisX.Add(FVector2D(ChartMarginLeft, Size.Y - ChartMarginBottom)); AxisX.Add(FVector2D(Size.X - ChartMarginRight, Size.Y - ChartMarginBottom));
	TArray<FVector2D> AxisY; AxisY.Add(FVector2D(ChartMarginLeft, ChartMarginTop)); AxisY.Add(FVector2D(ChartMarginLeft, Size.Y - ChartMarginBottom));
	FSlateDrawElement::MakeLines(OutDrawElements, BaseLayer + 2, PaintGeom, AxisX, ESlateDrawEffect::None, GwsChartAxisColor(), false, 1.5f);
	FSlateDrawElement::MakeLines(OutDrawElements, BaseLayer + 2, PaintGeom, AxisY, ESlateDrawEffect::None, GwsChartAxisColor(), false, 1.5f);

	// 轴刻度文本与标题
	const FSlateFontInfo SmallFont = FCoreStyle::GetDefaultFontStyle(TEXT("Regular"), 10);
	auto DrawText = [&](int32 Layer, const FVector2D& Pos, const FString& Text, const FLinearColor& Color)
	{
		FSlateDrawElement::MakeText(OutDrawElements, Layer,
			AllottedGeometry.ToPaintGeometry(FVector2D(120.0f, 16.0f), FSlateLayoutTransform(Pos)),
			Text, SmallFont, ESlateDrawEffect::None, Color);
	};
	DrawText(BaseLayer + 3, FVector2D(4.0f, 4.0f), Title, FLinearColor::White);
	const FString R2Text = FitResult.bValid
		? FString::Printf(TEXT("R2=%.4f"), FitResult.RSquared)
		: TEXT("R2=--");
	DrawText(BaseLayer + 3, FVector2D(Size.X - 110.0f, 4.0f), R2Text, GwsChartCurveColor());
	for (int32 i = 0; i <= GridLines; ++i)
	{
		const double TX = XMin + (XMax - XMin) * i / GridLines;
		const double TY = YMin + (YMax - YMin) * i / GridLines;
		const float XP = ChartMarginLeft + static_cast<float>(i) / GridLines * (Size.X - ChartMarginLeft - ChartMarginRight);
		const float YP = Size.Y - ChartMarginBottom - static_cast<float>(i) / GridLines * (Size.Y - ChartMarginTop - ChartMarginBottom);
		DrawText(BaseLayer + 3, FVector2D(XP - 12.0f, Size.Y - ChartMarginBottom + 6.0f), FString::Printf(TEXT("%.2f"), TX), GwsChartAxisColor());
		DrawText(BaseLayer + 3, FVector2D(6.0f, YP - 7.0f), FString::Printf(TEXT("%.2f"), TY), GwsChartAxisColor());
	}

	// 残差竖线（散点到拟合值）
	if (bShowResiduals && FitResult.bValid)
	{
		TArray<FVector2D> ResidualLines;
		for (int32 i = 0; i < Xs.Num() && i < FitResult.Residuals.Num(); ++i)
		{
			const double FitY = Ys[i] - FitResult.Residuals[i];   // residual = measured - fitted
			const FVector2D PData = DataToCanvas(Xs[i], Ys[i], Size, XMin, XMax, YMin, YMax);
			const FVector2D PFit = DataToCanvas(Xs[i], FitY, Size, XMin, XMax, YMin, YMax);
			ResidualLines.Add(PData);
			ResidualLines.Add(PFit);
		}
		FSlateDrawElement::MakeLines(OutDrawElements, BaseLayer + 3, PaintGeom, ResidualLines,
			ESlateDrawEffect::None, GwsChartResidualColor(), false, 1.0f);
	}

	// 拟合曲线（采样后连线）
	if (FitResult.bValid)
	{
		TArray<FVector2D> Curve;
		Curve.Reserve(CurveSamples);
		for (int32 i = 0; i < CurveSamples; ++i)
		{
			const double X = XMin + (XMax - XMin) * i / (CurveSamples - 1);
			const double Y = GwsFit::Evaluate(FitResult, X);
			if (FMath::IsFinite(Y))
			{
				Curve.Add(DataToCanvas(X, Y, Size, XMin, XMax, YMin, YMax));
			}
		}
		if (Curve.Num() >= 2)
		{
			FSlateDrawElement::MakeLines(OutDrawElements, BaseLayer + 4, PaintGeom, Curve,
				ESlateDrawEffect::None, GwsChartCurveColor(), false, 2.0f);
		}
	}

	// 散点：GwsDraw 贝塞尔圆（符合项目绘图约定，不用固定段数多边形）
	for (int32 i = 0; i < Xs.Num(); ++i)
	{
		const FVector2D P = DataToCanvas(Xs[i], Ys[i], Size, XMin, XMax, YMin, YMax);
		GwsDraw::DrawDisc(OutDrawElements, BaseLayer + 5, AllottedGeometry, P, 4.0f, GwsChartPointColor());
	}

	return BaseLayer + 6;
}

FVector2D SGwsChartWidget::ComputeDesiredSize(float LayoutScaleMultiplier) const
{
	return DesiredSize;
}
