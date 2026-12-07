// Copyright HerryABU. All Rights Reserved.

#include "ui/gwsmoleculeviewer.h"
#include "ui/gwsdrawgeometry.h"
#include "Rendering/DrawElements.h"
#include "Widgets/Text/STextBlock.h"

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
	ViewMode = static_cast<EViewMode>(FMath::Clamp(Mode, 0, 2));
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

	// Bonds: skeletal = thin lines; ball-and-stick / space-filling = thicker.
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
		if (ViewMode == EViewMode::Skeletal)
		{
			// 线圈式：只有一个小实心点，不要描边，免得抢了键线的视觉主体。
			GwsDraw::DrawDisc(OutDrawElements, LayerId + 4, AllottedGeometry, P, Radius, AtomColor);
		}
		else
		{
			GwsDraw::DrawBall(OutDrawElements, LayerId + 4, AllottedGeometry, Paint, P, Radius,
				AtomColor, AtomEdge, 1.5f);
		}
		// Carbon label, only in ball-and-stick mode to avoid clutter in skeletal.
		if (ViewMode == EViewMode::BallAndStick && Labels.IsValidIndex(I))
		{
			FSlateDrawElement::MakeText(OutDrawElements, LayerId + 6,
				AllottedGeometry.ToPaintGeometry(FVector2D(40.0f, 24.0f),
					FSlateLayoutTransform(FVector2D(P.X - 20.0f, P.Y - 12.0f))),
				Labels[I], FSlateFontInfo(FCoreStyle::GetDefaultFontStyle("Bold", 11)),
				ESlateDrawEffect::None, FLinearColor(0.02f, 0.06f, 0.12f, 1.0f));
		}
	}

	// Mode caption at the bottom.
	const TCHAR* ModeText = ViewMode == EViewMode::Skeletal ? TEXT("线圈式 · skeletal")
		: ViewMode == EViewMode::BallAndStick ? TEXT("球棍模型 · ball-and-stick")
		: TEXT("空间填充 · space-filling");
	FSlateDrawElement::MakeText(OutDrawElements, LayerId + 7,
		AllottedGeometry.ToPaintGeometry(FVector2D(Size.X - 20.0f, 24.0f),
			FSlateLayoutTransform(FVector2D(10.0f, Size.Y - 28.0f))),
		ModeText, FSlateFontInfo(FCoreStyle::GetDefaultFontStyle("Regular", 11)),
		ESlateDrawEffect::None, FLinearColor(0.75f, 0.78f, 0.82f, 1.0f));

	return LayerId + 8;
}
