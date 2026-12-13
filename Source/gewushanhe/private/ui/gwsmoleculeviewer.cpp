// Copyright HerryABU. All Rights Reserved.

#include "ui/gwsmoleculeviewer.h"
#include "ui/gwsdrawgeometry.h"
#include "lab/gwselectroneffect.h"
#include "lab/gwsperiodictable.h"
#include "Rendering/DrawElements.h"
#include "Widgets/Text/STextBlock.h"

using namespace GwsElectronicEffect;

void SMoleculeViewer::Construct(const FArguments& InArgs)
{
	Title = InArgs._Title;
	MakeBenzene(Atoms, Bonds, Labels);
}

void SMoleculeViewer::SetMolecule(const FString& InTitle, const TArray<FVector2D>& InAtoms,
	const TArray<FVector2D>& InBonds, const TArray<FString>& InLabels)
{
	Title = InTitle;
	Atoms = InAtoms;
	Bonds = InBonds;
	Labels = InLabels;
}

void SMoleculeViewer::SetViewMode(int32 Mode)
{
	ViewMode = static_cast<EViewMode>(FMath::Clamp(Mode, 0, 3));
	Invalidate(EInvalidateWidgetReason::Paint);
}

void SMoleculeViewer::MakeBenzene(TArray<FVector2D>& OutAtoms, TArray<FVector2D>& OutBonds, TArray<FString>& OutLabels)
{
	OutAtoms.Reset(); OutBonds.Reset(); OutLabels.Reset();
	// Regular hexagon, radius 0.8 in normalized coordinates.
	for (int32 I = 0; I < 6; ++I)
	{
		const double A = 2.0 * PI * I / 6.0 + PI / 6.0;
		OutAtoms.Add(FVector2D(FMath::Cos(A) * 0.8, FMath::Sin(A) * 0.8));
		OutLabels.Add(TEXT("C"));
	}
	// Ring bonds (single). Double bonds are drawn as an inner parallel line in OnPaint.
	for (int32 I = 0; I < 6; ++I)
	{
		OutBonds.Add(FVector2D(I, (I + 1) % 6));
	}
}

void SMoleculeViewer::MakeEthanol(TArray<FVector2D>& OutAtoms, TArray<FVector2D>& OutBonds, TArray<FString>& OutLabels)
{
	OutAtoms.Reset(); OutBonds.Reset(); OutLabels.Reset();
	// CH3-CH2-OH zigzag in normalized coordinates; O is the δ− (red) end.
	OutAtoms.Add(FVector2D(-0.72, -0.28)); OutLabels.Add(TEXT("C"));
	OutAtoms.Add(FVector2D(-0.24,  0.18)); OutLabels.Add(TEXT("C"));
	OutAtoms.Add(FVector2D( 0.28, -0.24)); OutLabels.Add(TEXT("O"));
	OutAtoms.Add(FVector2D( 0.72,  0.20)); OutLabels.Add(TEXT("H"));
	OutBonds.Add(FVector2D(0, 1));
	OutBonds.Add(FVector2D(1, 2));
	OutBonds.Add(FVector2D(2, 3));
}

double SMoleculeViewer::VanDerWaalsRadius(const FString& Element)
{
	const GwsPeriodicTable::FElement* E = GwsPeriodicTable::Find(Element);
	return E ? E->VdwRadiusA : 1.60;
}

FLinearColor SMoleculeViewer::ElementColor(const FString& Element)
{
	// CPK 教学配色：C 灰黑 / H 白 / O 红 / N 蓝 / Cl 绿 / S 黄 / F 浅绿。
	if (Element == TEXT("H")) return FLinearColor(0.92f, 0.94f, 0.96f, 1.0f);
	if (Element == TEXT("O")) return FLinearColor(0.90f, 0.22f, 0.20f, 1.0f);
	if (Element == TEXT("N")) return FLinearColor(0.22f, 0.42f, 0.92f, 1.0f);
	if (Element == TEXT("Cl")) return FLinearColor(0.30f, 0.78f, 0.36f, 1.0f);
	if (Element == TEXT("F")) return FLinearColor(0.55f, 0.92f, 0.58f, 1.0f);
	if (Element == TEXT("S")) return FLinearColor(0.95f, 0.82f, 0.25f, 1.0f);
	return FLinearColor(0.34f, 0.37f, 0.42f, 1.0f); // C 与未知
}

double SMoleculeViewer::AtomChargeStrength(int32 AtomIndex) const
{
	if (!Labels.IsValidIndex(AtomIndex) || !Atoms.IsValidIndex(AtomIndex))
	{
		return 0.0;
	}
	// 与相连原子逐一算电负性差，取幅值最大者的带符号强度（异核键才着色）。
	double Best = 0.0;
	for (const FVector2D& Bond : Bonds)
	{
		int32 Other = INDEX_NONE;
		if (static_cast<int32>(Bond.X) == AtomIndex) Other = static_cast<int32>(Bond.Y);
		else if (static_cast<int32>(Bond.Y) == AtomIndex) Other = static_cast<int32>(Bond.X);
		if (Other == INDEX_NONE || !Labels.IsValidIndex(Other) || Other == AtomIndex) continue;

		const FGwsBondPolarity P = GwsElectronicEffect::BondPolarity(Labels[AtomIndex], Labels[Other]);
		const double Strength = GwsElectronicEffect::BondColorStrength(P, true);
		if (FMath::Abs(Strength) > FMath::Abs(Best)) Best = Strength;
	}
	return Best;
}

FVector2D SMoleculeViewer::ComputeDesiredSize(float LayoutScaleMultiplier) const
{
	return FVector2D(420.0f, 320.0f);
}

int32 SMoleculeViewer::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
	const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
	int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	const FVector2D Size = AllottedGeometry.GetLocalSize();
	const FPaintGeometry Paint = AllottedGeometry.ToPaintGeometry();
	const FVector2D Center(Size.X * 0.5f, Size.Y * 0.52f);
	const float Scale = FMath::Min(Size.X, Size.Y) * 0.36f;

	const auto Project = [&Center, &Scale](const FVector2D& Normalized) -> FVector2D
	{
		return Center + FVector2D(Normalized.X * Scale, -Normalized.Y * Scale);
	};

	// Title text at the top.
	if (!Title.IsEmpty())
	{
		FSlateDrawElement::MakeText(OutDrawElements, LayerId + 1,
			AllottedGeometry.ToPaintGeometry(FVector2D(Size.X - 20.0f, 30.0f), FSlateLayoutTransform(FVector2D(10.0f, 6.0f))),
			Title, FSlateFontInfo(FCoreStyle::GetDefaultFontStyle("Bold", 14)), ESlateDrawEffect::None,
			FLinearColor(0.95f, 0.95f, 0.90f, 1.0f));
	}

	// Bonds: skeletal = thin lines; others = thicker.
	const float BondThickness = (ViewMode == EViewMode::Skeletal) ? 2.0f : 5.0f;
	const FLinearColor BondColor(0.80f, 0.82f, 0.85f, 1.0f);
	for (const FVector2D& Bond : Bonds)
	{
		const int32 A = static_cast<int32>(Bond.X);
		const int32 B = static_cast<int32>(Bond.Y);
		if (!Atoms.IsValidIndex(A) || !Atoms.IsValidIndex(B))
		{
			continue;
		}
		TArray<FVector2D> Line;
		Line.Add(Project(Atoms[A]));
		Line.Add(Project(Atoms[B]));
		FSlateDrawElement::MakeLines(OutDrawElements, LayerId + 2, Paint, Line,
			ESlateDrawEffect::None, BondColor, true, BondThickness);
	}

	// Benzene alternating double bonds: short inner parallel strokes.
	if (ViewMode == EViewMode::Skeletal && Bonds.Num() == 6)
	{
		const FLinearColor InnerColor(0.95f, 0.75f, 0.30f, 0.9f);
		for (int32 I = 0; I < 6; I += 2)
		{
			const int32 A = I;
			const int32 B = (I + 1) % 6;
			TArray<FVector2D> Inner;
			const FVector2D PA = Project(Atoms[A]) * 0.88f + Center * 0.12f;
			const FVector2D PB = Project(Atoms[B]) * 0.88f + Center * 0.12f;
			Inner.Add(PA); Inner.Add(PB);
			FSlateDrawElement::MakeLines(OutDrawElements, LayerId + 3, Paint, Inner,
				ESlateDrawEffect::None, InnerColor, true, 1.5f);
		}
	}

	// Atoms: filled balls for ball-and-stick / space-filling, tiny dots for skeletal.
	// 圆由 GwsDraw 用数学库解析绘制（SDF 填充 + 贝塞尔描边），不再是固定段数多边形。
	// 空间填充/球棍按元素范德华半径缩放并重叠拼接；键线式统一小点。
	const auto RadiusFor = [&](int32 Index) -> float
	{
		const FString El = Labels.IsValidIndex(Index) ? Labels[Index] : FString(TEXT("C"));
		const double Vdw = VanDerWaalsRadius(El);          // Å，C=1.70 为基准
		if (ViewMode == EViewMode::SpaceFilling) return static_cast<float>(Scale * 0.20 * Vdw);
		if (ViewMode == EViewMode::BallAndStick) return static_cast<float>(Scale * 0.105 * Vdw);
		return Scale * 0.06f;
	};
	const FLinearColor AtomEdge(0.72f, 0.88f, 1.0f, 0.95f);
	for (int32 I = 0; I < Atoms.Num(); ++I)
	{
		const FVector2D P = Project(Atoms[I]);

		// 电子云视图：先画红蓝晕圈（δ− 富电子红 / δ+ 缺电子蓝 / 中性灰），再画原子球。
		if (ViewMode == EViewMode::ElectronCloud)
		{
			const double Strength = AtomChargeStrength(I);
			const FLinearColor CloudColor = GwsElectronicEffect::ChargeColor(Strength);
			const float CloudRadius = Scale * 0.30f * (0.72f + 0.28f * FMath::Abs(Strength));
			// 三层叠加做渐隐晕：外淡内浓，模拟电子云密度衰减。
			static const float Layers[] = { 1.0f, 0.78f, 0.56f };
			static const float Alphas[] = { 0.16f, 0.22f, 0.30f };
			for (int32 L = 0; L < 3; ++L)
			{
				FLinearColor C = CloudColor;
				C.A = Alphas[L];
				GwsDraw::DrawDisc(OutDrawElements, LayerId + 4 + L, AllottedGeometry, P,
					CloudRadius * Layers[L], C);
			}
		}

		const FString El = Labels.IsValidIndex(I) ? Labels[I] : FString(TEXT("C"));
		const FLinearColor AtomColor = ElementColor(El);
		const float Radius = RadiusFor(I);

		if (ViewMode == EViewMode::Skeletal)
		{
			// 键线式惯例：省略碳与氢的标记，只画折线；杂原子(N/O/Cl...)才画小点并标元素。
			const bool bHetero = (El != TEXT("C")) && (El != TEXT("H"));
			if (bHetero)
			{
				GwsDraw::DrawDisc(OutDrawElements, LayerId + 8, AllottedGeometry, P, Radius, AtomColor);
				FSlateDrawElement::MakeText(OutDrawElements, LayerId + 9,
					AllottedGeometry.ToPaintGeometry(FVector2D(40.0f, 24.0f),
						FSlateLayoutTransform(FVector2D(P.X - 20.0f, P.Y - 12.0f))),
					El, FSlateFontInfo(FCoreStyle::GetDefaultFontStyle("Bold", 11)),
					ESlateDrawEffect::None, AtomColor);
			}
		}
		else
		{
			GwsDraw::DrawBall(OutDrawElements, LayerId + 8, AllottedGeometry, Paint, P, Radius,
				AtomColor, AtomEdge, 1.5f);
		}
		// Element label in ball-and-stick / electron-cloud modes.
		if ((ViewMode == EViewMode::BallAndStick || ViewMode == EViewMode::ElectronCloud)
			&& Labels.IsValidIndex(I))
		{
			FSlateDrawElement::MakeText(OutDrawElements, LayerId + 9,
				AllottedGeometry.ToPaintGeometry(FVector2D(40.0f, 24.0f),
					FSlateLayoutTransform(FVector2D(P.X - 20.0f, P.Y - 12.0f))),
				Labels[I], FSlateFontInfo(FCoreStyle::GetDefaultFontStyle("Bold", 11)),
				ESlateDrawEffect::None, FLinearColor(0.02f, 0.06f, 0.12f, 1.0f));
		}
	}

	// Electron-cloud legend (red = electron-rich δ−, blue = electron-poor δ+).
	if (ViewMode == EViewMode::ElectronCloud)
	{
		const FSlateFontInfo LegendFont = FCoreStyle::GetDefaultFontStyle(TEXT("Regular"), 11);
		FSlateDrawElement::MakeText(OutDrawElements, LayerId + 10,
			AllottedGeometry.ToPaintGeometry(FVector2D(Size.X - 20.0f, 20.0f),
				FSlateLayoutTransform(FVector2D(10.0f, Size.Y - 50.0f))),
			TEXT("红 = 富电子 δ−    蓝 = 缺电子 δ+    灰 = 中性"),
			LegendFont, ESlateDrawEffect::None, FLinearColor(0.85f, 0.88f, 0.92f, 1.0f));
	}

	// Mode caption at the bottom.
	const TCHAR* ModeText = ViewMode == EViewMode::Skeletal ? TEXT("线圈式 · skeletal")
		: ViewMode == EViewMode::BallAndStick ? TEXT("球棍模型 · ball-and-stick")
		: ViewMode == EViewMode::SpaceFilling ? TEXT("空间填充 · space-filling")
		: TEXT("电子云 · 红蓝静电势示意");
	FSlateDrawElement::MakeText(OutDrawElements, LayerId + 11,
		AllottedGeometry.ToPaintGeometry(FVector2D(Size.X - 20.0f, 24.0f),
			FSlateLayoutTransform(FVector2D(10.0f, Size.Y - 28.0f))),
		ModeText, FSlateFontInfo(FCoreStyle::GetDefaultFontStyle("Regular", 11)),
		ESlateDrawEffect::None, FLinearColor(0.75f, 0.78f, 0.82f, 1.0f));

	return LayerId + 12;
}

// ---------------------------------------------------------------------------
// 内置分子案例表（含丙酸卤代系列；电子云红蓝标注由电负性差自动计算）
// ---------------------------------------------------------------------------
namespace
{
	/** 丙酸骨架 + 指定位置氯取代，生成 2D 投影。nAlpha=α碳(C2)上的Cl数，nBeta=末端(C3)上的Cl数。 */
	void MakePropionic(int32 nAlpha, int32 nBeta,
		TArray<FVector2D>& A, TArray<FVector2D>& B, TArray<FString>& L)
	{
		A.Reset(); B.Reset(); L.Reset();
		// 骨架：末端C(-0.78,-0.10) — αC(-0.18,0.30) — 羰基C(0.42,-0.02)
		//     羰基O(0.60,0.58) 羟基O(0.88,-0.40) 羟基H(1.30,-0.46)
		auto Add = [&](const TCHAR* Sym, double X, double Y) { A.Add(FVector2D(X, Y)); L.Add(Sym); return A.Num() - 1; };
		const int32 Beta = Add(TEXT("C"), -0.78, -0.10);
		const int32 Alpha = Add(TEXT("C"), -0.18,  0.30);
		const int32 Carbonyl = Add(TEXT("C"),  0.42, -0.02);
		const int32 Oxo = Add(TEXT("O"),  0.60,  0.58);
		const int32 Hydroxyl = Add(TEXT("O"),  0.88, -0.40);
		const int32 AcidH = Add(TEXT("H"),  1.30, -0.46);
		B.Add(FVector2D(Beta, Alpha));
		B.Add(FVector2D(Alpha, Carbonyl));
		B.Add(FVector2D(Carbonyl, Oxo));   // 双键（绘制时按键序，这里单线）
		B.Add(FVector2D(Carbonyl, Hydroxyl));
		B.Add(FVector2D(Hydroxyl, AcidH));
		// α 位取代（两个位置：上/下）
		const FVector2D AlphaSlots[2] = { FVector2D(-0.40, 0.72), FVector2D(-0.30, -0.18) };
		for (int32 i = 0; i < nAlpha; ++i)
		{
			const int32 Cl = Add(TEXT("Cl"), AlphaSlots[i].X, AlphaSlots[i].Y);
			B.Add(FVector2D(Alpha, Cl));
		}
		// 末端取代（三个位置）
		const FVector2D BetaSlots[3] = { FVector2D(-1.10, 0.24), FVector2D(-1.16, -0.42), FVector2D(-0.78, -0.62) };
		for (int32 i = 0; i < nBeta; ++i)
		{
			const int32 Cl = Add(TEXT("Cl"), BetaSlots[i].X, BetaSlots[i].Y);
			B.Add(FVector2D(Beta, Cl));
		}
	}
}

TArray<SMoleculeViewer::FMoleculeExample> SMoleculeViewer::BuiltinExamples()
{
	TArray<FMoleculeExample> Out;
	auto AddCase = [&](const TCHAR* Title, const TCHAR* Note,
		TArray<FVector2D>&& A, TArray<FVector2D>&& B, TArray<FString>&& L)
	{
		FMoleculeExample E;
		E.Title = Title; E.Note = Note;
		E.Atoms = MoveTemp(A); E.Bonds = MoveTemp(B); E.Labels = MoveTemp(L);
		Out.Add(MoveTemp(E));
	};

	{ TArray<FVector2D> A, B; TArray<FString> L; MakeBenzene(A, B, L);
	  AddCase(TEXT("苯 C6H6"), TEXT("非极性：六个 C 电负性相同，电子云视图各碳均为中性灰"), MoveTemp(A), MoveTemp(B), MoveTemp(L)); }
	{ TArray<FVector2D> A, B; TArray<FString> L; MakeEthanol(A, B, L);
	  AddCase(TEXT("乙醇 C2H5OH"), TEXT("O 端 δ− 红；相连的 C 与羟基 H 显 δ+ 蓝"), MoveTemp(A), MoveTemp(B), MoveTemp(L)); }

	// 丙酸卤代系列（用户指定默认案例）
	struct FSpec { const TCHAR* Title; const TCHAR* Note; int32 Alpha; int32 Beta; };
	static const FSpec Specs[] = {
		{ TEXT("丙酸 CH3CH2COOH"), TEXT("基准：羧基 O δ− 红、羰基 C δ+ 蓝；α/β 碳近中性"), 0, 0 },
		{ TEXT("2-氯丙酸 CH3CHClCOOH"), TEXT("α-Cl 强吸电子（−I）：Cl 红、α-C 蓝，酸性增强"), 1, 0 },
		{ TEXT("1-氯丙酸（末端）ClCH2CH2COOH"), TEXT("末端 Cl 吸电子沿链衰减：Cl 红、末端 C 蓝，对羧基影响弱"), 0, 1 },
		{ TEXT("2,2-二氯丙酸 CH3CCl2COOH"), TEXT("α 位二氯 −I 叠加：α-C 显著 δ+ 蓝，酸性强于单氯"), 2, 0 },
		{ TEXT("1,1-二氯丙酸（末端）CHCl2CH2COOH"), TEXT("末端二氯 −I 叠加但隔 CH2：末端 C 蓝，对羧基影响弱于 α 位"), 0, 2 },
		{ TEXT("1,1,1-三氯丙酸（末端）CCl3CH2COOH"), TEXT("末端三氯 −I 最强：三个 Cl 红、末端 C 显著蓝；酸性仍弱于 α 位取代"), 0, 3 },
	};
	for (const FSpec& S : Specs)
	{
		TArray<FVector2D> A, B; TArray<FString> L;
		MakePropionic(S.Alpha, S.Beta, A, B, L);
		AddCase(S.Title, S.Note, MoveTemp(A), MoveTemp(B), MoveTemp(L));
	}
	return Out;
}

bool SMoleculeViewer::LoadExample(int32 Index)
{
	const TArray<FMoleculeExample> Examples = BuiltinExamples();
	if (!Examples.IsValidIndex(Index)) return false;
	const FMoleculeExample& E = Examples[Index];
	SetMolecule(E.Title, E.Atoms, E.Bonds, E.Labels);
	return true;
}

// ---------------------------------------------------------------------------
// 编辑能力（玩家/学生可编辑原子；编辑后按 VSEPR 重算键角）
// ---------------------------------------------------------------------------
SMoleculeViewer::FEditableMolecule SMoleculeViewer::GetEditable() const
{
	FEditableMolecule Edit;
	for (int32 i = 0; i < Labels.Num(); ++i)
	{
		Edit.Symbols.Add(Labels[i]);
		Edit.Orders.Add(1);
	}
	for (const FVector2D& Bond : Bonds)
	{
		Edit.Bonds.Add(Bond);
		const int32 Idx = Edit.Orders.Num() > 0 ? FMath::Min((int32)Bond.X, Edit.Orders.Num() - 1) : 0;
		Edit.Orders.Add(Edit.Orders.IsValidIndex(Idx) ? Edit.Orders[Idx] : 1);
	}
	return Edit;
}

void SMoleculeViewer::ApplyEdit(const FEditableMolecule& Edit)
{
	if (Edit.Symbols.Num() == 0) return;
	Atoms.Reset(); Bonds.Reset(); Labels.Reset();

	// 从编辑数据重建 2D 投影：按连接关系 BFS 摆放（VSEPR 角度由投影近似，
	// 精确三维键角由 GwsOrganicStructure::GenerateConformer3D 在需要时重算）。
	TArray<TArray<int32>> Adj; Adj.SetNum(Edit.Symbols.Num());
	for (const FVector2D& B : Edit.Bonds)
	{
		const int32 A = (int32)B.X, C = (int32)B.Y;
		if (A >= 0 && A < Adj.Num() && C >= 0 && C < Adj.Num()) { Adj[A].Add(C); Adj[C].Add(A); }
	}
	TArray<bool> Vis; Vis.SetNum(Edit.Symbols.Num());
	for (bool& V : Vis) V = false;
	TArray<int32> Q; Q.Add(0); Vis[0] = true;
	int32 Head = 0;
	while (Head < Q.Num())
	{
		const int32 Cur = Q[Head++];
		int32 Slot = 0;
		for (int32 Nb : Adj[Cur])
		{
			if (Vis[Nb]) continue;
			Vis[Nb] = true;
			const double A = 2.0 * PI * Slot / FMath::Max(1.0, (double)Adj[Cur].Num());
			const FVector2D Dir(FMath::Cos(A), FMath::Sin(A));
			// 用全局索引顺序做确定性偏移（编辑后仍可复现）
			Atoms.Add(Dir * 0.45f + FVector2D((Cur % 3) * 0.06, (Cur / 3) * 0.04));
			Labels.Add(Edit.Symbols[Nb]);
			Q.Add(Nb); ++Slot;
		}
	}
	// 保证第一个原子存在
	if (Atoms.Num() == 0) { Atoms.Add(FVector2D::ZeroVector); Labels.Add(Edit.Symbols[0]); }
	// 重建键
	for (int32 i = 0; i < Edit.Bonds.Num(); ++i) Bonds.Add(Edit.Bonds[i]);
	Title = FString::Printf(TEXT("已编辑 · %d 原子"), Edit.Symbols.Num());
	SelectedAtom = INDEX_NONE;
	Invalidate(EInvalidateWidgetReason::Paint);
}

void SMoleculeViewer::SetSelectedAtom(int32 Index)
{
	SelectedAtom = (Index >= 0 && Index < Atoms.Num()) ? Index : INDEX_NONE;
	Invalidate(EInvalidateWidgetReason::Paint);
}

void SMoleculeViewer::ChangeSelectedElement(const FString& NewSymbol)
{
	if (!Labels.IsValidIndex(SelectedAtom)) return;
	Labels[SelectedAtom] = NewSymbol;
	Invalidate(EInvalidateWidgetReason::Paint);
}

void SMoleculeViewer::AddAtomToSelected(const FString& Symbol)
{
	if (Atoms.Num() == 0 || !Atoms.IsValidIndex(SelectedAtom)) return;
	const FVector2D Base = Atoms[SelectedAtom];
	const int32 NewIndex = Atoms.Num();
	Atoms.Add(Base + FVector2D(0.45, 0.28));
	Labels.Add(Symbol);
	Bonds.Add(FVector2D(SelectedAtom, NewIndex));
	SelectedAtom = NewIndex;
	Invalidate(EInvalidateWidgetReason::Paint);
}

void SMoleculeViewer::DeleteSelectedAtom()
{
	if (!Labels.IsValidIndex(SelectedAtom)) return;
	const int32 Removed = SelectedAtom;
	Atoms.RemoveAt(Removed);
	Labels.RemoveAt(Removed);
	TArray<FVector2D> Kept;
	for (const FVector2D& B : Bonds)
	{
		int32 A = (int32)B.X, C = (int32)B.Y;
		if (A == Removed || C == Removed) continue;
		if (A > Removed) --A;
		if (C > Removed) --C;
		Kept.Add(FVector2D(A, C));
	}
	Bonds = Kept;
	SelectedAtom = INDEX_NONE;
	Invalidate(EInvalidateWidgetReason::Paint);
}

void SMoleculeViewer::CycleSelectedBondOrder()
{
	if (!Bonds.IsValidIndex(SelectedAtom)) return;
	// 键序在可视化层用线宽/双线表达；此处记录到 Title 提示（数据层仍为单键）。
	Title = TEXT("键级切换：下一版接入键级数据");
	Invalidate(EInvalidateWidgetReason::Paint);
}
