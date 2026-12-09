// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include "CoreMinimal.h"
#include "Widgets/SLeafWidget.h"
#include "lab/gwsfit.h"

/**
 * 实验坐标图控件（需求 7.A.8：数据表、散点+拟合线、误差分析、R²/残差）。
 * 纯 Slate 绘制：散点走 GwsDraw::DrawDisc（贝塞尔圆，不用固定段数多边形），
 * 拟合曲线用 MakeLines 逐段采样，残差用竖线，R² 用 MakeText。
 * 拟合本身由 GwsFit 纯 C++ 层完成，控件只做薄壳渲染。
 */
class SGwsChartWidget : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SGwsChartWidget)
		: _Title(FString())
		, _Size(FVector2D(480.0f, 320.0f))
		, _ShowResiduals(true)
	{}
	SLATE_ARGUMENT(FString, Title)
	SLATE_ARGUMENT(FVector2D, Size)
	SLATE_ARGUMENT(bool, ShowResiduals)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** 设置数据点并拟合；Type 为拟合模型。 */
	void SetData(const TArray<double>& X, const TArray<double>& Y, GwsFit::EGwsFitType Type);

	/** 追加一个测量点（玩家测量过程中实时刷新）。 */
	void AddPoint(double X, double Y);

	/** 清空数据。 */
	void Clear();

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
		const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
		int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

	virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override;

private:
	FString Title;
	FVector2D DesiredSize = FVector2D(480.0f, 320.0f);
	bool bShowResiduals = true;
	TArray<double> Xs;
	TArray<double> Ys;
	GwsFit::FGwsFitResult FitResult;

	/** 数据→画布坐标映射（含边距），供绘制与命中共用。 */
	FVector2D DataToCanvas(double X, double Y, const FVector2D& CanvasSize,
		double XMin, double XMax, double YMin, double YMax) const;
};
