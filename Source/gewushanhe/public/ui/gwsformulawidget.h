// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include "CoreMinimal.h"
#include "Widgets/SLeafWidget.h"
#include "GwsFormulaLibrary.h"

/**
 * 公式显示控件。
 * 主路径：MicroTeX 排版（GwsFormula 插件）→ 绘制清单 → Slate 绘制。
 * 兜底路径：自写极简 Slate 子集（分数/上下标），MicroTeX 解析失败时使用。
 */
class SGwsFormulaWidget : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SGwsFormulaWidget)
		: _Latex(TEXT(""))
		, _TextSize(16.0f)
		, _Color(FLinearColor::White)
	{}
	SLATE_ARGUMENT(FString, Latex)
	SLATE_ARGUMENT(float, TextSize)
	SLATE_ARGUMENT(FLinearColor, Color)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** 运行时换公式；MicroTeX 失败时自动走兜底子集。 */
	void SetFormula(const FString& InLatex);

	/** 自写兜底子集：只处理普通字符、'/' 分数、'^' 上标。 */
	static FGwsFormulaDrawList BuildFallback(const FString& Latex, float TextSize);

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
		const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
		int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

	virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override;

private:
	FString Latex;
	float TextSize = 16.0f;
	FLinearColor Color = FLinearColor::White;
	FGwsFormulaDrawList DrawList;
};
