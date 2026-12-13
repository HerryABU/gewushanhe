// Copyright HerryABU. All Rights Reserved.

#include "ui/gwsmoleculeviewer.h"
#include "ui/gwsdrawgeometry.h"
#include "lab/gwselectroneffect.h"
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
	const float Radius = (ViewMode == EViewMode::SpaceFilling) ? Scale * 0.34f
		: (ViewMode == EViewMode::BallAndStick) ? Scale * 0.18f : Scale * 0.06f;
	const FLinearColor AtomColor(0.20f, 0.65f, 0.92f, 1.0f);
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

		if (ViewMode == EViewMode::Skeletal)
		{
			// 线圈式：只有一个小实心点，不要描边，免得抢了键线的视觉主体。
			GwsDraw::DrawDisc(OutDrawElements, LayerId + 8, AllottedGeometry, P, Radius, AtomColor);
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
