// Copyright HerryABU. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/SLeafWidget.h"

/**
 * 有机分子演示控件（参考 KingDraw 的"普通分子怎么画"：线圈/球棍/空间填充 + 电子云）。
 * 四种视图：线圈（skeletal）、球棍（ball-and-stick）、空间填充（space-filling）、
 *           电子云（红蓝静电势示意：δ− 富电子红 / δ+ 缺电子蓝 / 中性灰）。
 *
 * 数据来自 GwsOrganicStructure（键线式解析+3D构象）与 GwsElectronicEffect（δ±配色），
 * 本控件只负责绘制与切换；圆（原子球/电子云晕）由 GwsDraw 解析绘制，不用固定段数多边形。
 */
class SMoleculeViewer : public SLeafWidget
{
public:
	enum class EViewMode : uint8 { Skeletal, BallAndStick, SpaceFilling, ElectronCloud };

	SLATE_BEGIN_ARGS(SMoleculeViewer) {}
	SLATE_ARGUMENT(FString, Title)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/**
	 * 设置要显示的分子。
	 * @param InAtoms 原子 2D 投影位置（归一化 -1..1）
	 * @param InBonds 键连接（X=from, Y=to atom index）
	 * @param InLabels 原子标签/元素符号（"C"/"O"/"N"/"H"…），电子云视图据此算电负性差
	 */
	void SetMolecule(const FString& InTitle, const TArray<FVector2D>& InAtoms,
		const TArray<FVector2D>& InBonds, const TArray<FString>& InLabels);

	/** 切换视图：0=线圈 1=球棍 2=空间填充 3=电子云(红蓝)。 */
	void SetViewMode(int32 Mode);
	int32 GetViewMode() const { return static_cast<int32>(ViewMode); }

	/** 生成苯环 C6H6 的线圈数据（正六边形 + 交替双键）。 */
	static void MakeBenzene(TArray<FVector2D>& OutAtoms, TArray<FVector2D>& OutBonds, TArray<FString>& OutLabels);

	/** 生成乙醇 C2H5OH 的示例（含 O，电子云视图能看到 δ− 红端）。 */
	static void MakeEthanol(TArray<FVector2D>& OutAtoms, TArray<FVector2D>& OutBonds, TArray<FString>& OutLabels);

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
		const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
		int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;
	virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override;

private:
	FString Title = TEXT("C6H6");
	TArray<FVector2D> Atoms;
	TArray<FVector2D> Bonds; // pairs of atom indices (X=from, Y=to)
	TArray<FString> Labels;  // element symbols for delta+/- charge calculation
	EViewMode ViewMode = EViewMode::Skeletal;

	/** 单个原子的带符号电荷强度（δ− 负 / δ+ 正），供电子云配色。 */
	double AtomChargeStrength(int32 AtomIndex) const;
};
