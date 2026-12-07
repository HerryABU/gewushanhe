// Copyright HerryABU. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/SLeafWidget.h"

/**
 * 有机分子"线圈式"演示控件：苯环骨架 + 键线 + 原子标签的 2D 投影。
 * 三种视图：线圈（skeletal，只画键线）、球棍（ball-and-stick）、空间填充（space-filling）。
 *
 * 数据来自 GwsMolecularGeometry / GwsChemistrySolver，本控件只负责绘制与切换。
 * 用 Slate 原生绘制图元（MakeLines / MakeCircles），与 SGlobePicker 同模式。
 */
class SMoleculeViewer : public SLeafWidget
{
public:
	enum class EViewMode : uint8 { Skeletal, BallAndStick, SpaceFilling };

	SLATE_BEGIN_ARGS(SMoleculeViewer) {}
	SLATE_ARGUMENT(FString, Title)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** 设置要显示的分子：原子位置（2D 投影，已归一化到 -1..1）与键连接。 */
	void SetMolecule(const FString& InTitle, const TArray<FVector2D>& InAtoms,
		const TArray<FVector2D>& InBonds, const TArray<FString>& InLabels);

	/** 切换视图：0=线圈 1=球棍 2=空间填充。 */
	void SetViewMode(int32 Mode);
	int32 GetViewMode() const { return static_cast<int32>(ViewMode); }

	/** 生成苯环 C6H6 的线圈数据（正六边形 + 交替双键）。 */
	static void MakeBenzene(TArray<FVector2D>& OutAtoms, TArray<FVector2D>& OutBonds, TArray<FString>& OutLabels);

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
		const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
		int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;
	virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override;

private:
	FString Title = TEXT("C6H6");
	TArray<FVector2D> Atoms;
	TArray<FVector2D> Bonds; // pairs of atom indices (X=from, Y=to)
	TArray<FString> Labels;
	EViewMode ViewMode = EViewMode::Skeletal;
};
