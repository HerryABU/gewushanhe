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

	/** 内置分子案例条目（标题 + 数据 + 教学说明）。 */
	struct FMoleculeExample
	{
		FString Title;
		TArray<FVector2D> Atoms;
		TArray<FVector2D> Bonds;
		TArray<FString> Labels;
		FString Note;
	};

	/**
	 * 默认内置案例表（苯/乙醇/水/丙酮/氨/乙酸 + 丙酸卤代系列 6 例）。
	 * 电子云/空间填充视图下 δ− 富电子显红、δ+ 缺电子显蓝、中性灰。
	 */
	static TArray<FMoleculeExample> BuiltinExamples();

	/** 载入内置案例表第 Index 项；越界返回 false。 */
	bool LoadExample(int32 Index);
	/** ---- 编辑能力（玩家/学生可编辑原子，编辑后自动按 VSEPR 重算键角） ---- */
	struct FEditableMolecule
	{
		TArray<FString> Symbols;   // 各原子元素符号
		TArray<FVector2D> Bonds;   // X=AtomA, Y=AtomB, 键序存于 (X,Y) 之外的 Order 数组
		TArray<int32> Orders;      // 1/2/3
	};

	/** 由当前案例生成可编辑副本（隐式氢展开为显式原子，便于编辑）。 */
	FEditableMolecule GetEditable() const;

	/** 应用编辑后的分子：重建 2D 投影并调用 GwsOrganicStructure 按 VSEPR 生成正确键角。 */
	void ApplyEdit(const FEditableMolecule& Edit);

	/** 当前选中原子索引（-1 未选）。 */
	int32 GetSelectedAtom() const { return SelectedAtom; }
	void SetSelectedAtom(int32 Index);

	/** 编辑操作：改选中原子元素 / 给选中原子加一个原子 / 删除选中原子 / 切换选中键级。 */
	void ChangeSelectedElement(const FString& NewSymbol);
	void AddAtomToSelected(const FString& Symbol);
	void DeleteSelectedAtom();
	void CycleSelectedBondOrder();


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
	int32 SelectedAtom = INDEX_NONE;

	/** 单个原子的带符号电荷强度（δ− 负 / δ+ 正），供电子云配色。 */
	double AtomChargeStrength(int32 AtomIndex) const;

	/** 元素范德华半径（Å，教学值）：空间填充球按此比例拼接，H 小 / C 中 / O 中 / Cl 大。 */
	static double VanDerWaalsRadius(const FString& Element);

	/** 元素 CPK 配色（空间填充/球棍按元素着色）。 */
	static FLinearColor ElementColor(const FString& Element);
};
