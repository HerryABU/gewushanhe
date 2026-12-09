// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "ui/gwsformulawidget.h"

#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"

void SGwsFormulaWidget::Construct(const FArguments& InArgs)
{
	Latex = InArgs._Latex;
	TextSize = FMath::Max(8.0f, InArgs._TextSize);
	Color = InArgs._Color;
	SetFormula(Latex);
}

void SGwsFormulaWidget::SetFormula(const FString& InLatex)
{
	Latex = InLatex;
	FString Error;
	UGwsFormulaLibrary::Build(Latex, TextSize, DrawList, Error);
	if (!DrawList.bValid)
		DrawList = BuildFallback(Latex, TextSize);
}

FGwsFormulaDrawList SGwsFormulaWidget::BuildFallback(const FString& Formula, float Size)
{
	FGwsFormulaDrawList Out;
	float CursorX = 0.0f;
	for (int32 i = 0; i < Formula.Len(); ++i)
	{
		const TCHAR C = Formula[i];
		if (C == TCHAR(' ') || C == TCHAR('\\'))
			continue;

		if (C == TCHAR('^') && i + 1 < Formula.Len())
		{
			FGwsFormulaGlyph G;
			G.Character = FString::Chr(Formula[++i]);
			G.Position = FVector2D(CursorX, -Size * 0.45f);
			G.Size = Size * 0.65f;
			G.Color = FLinearColor::White;
			Out.Glyphs.Add(MoveTemp(G));
			CursorX += Size * 0.45f;
			continue;
		}

		if (C == TCHAR('/') && i + 1 < Formula.Len())
		{
			const FString Numerator = Formula.Mid(0, i).TrimStartAndEnd();
			FGwsFormulaGlyph Top;
			Top.Character = Numerator.IsEmpty() ? FString(TEXT("a")) : Numerator.Right(1);
			Top.Position = FVector2D(CursorX, -Size * 0.55f);
			Top.Size = Size * 0.7f;
			Top.Color = FLinearColor::White;
			Out.Glyphs.Add(MoveTemp(Top));

			FGwsFormulaGlyph Bottom;
			Bottom.Character = FString::Chr(Formula[++i]);
			Bottom.Position = FVector2D(CursorX, Size * 0.35f);
			Bottom.Size = Size * 0.7f;
			Bottom.Color = FLinearColor::White;
			Out.Glyphs.Add(MoveTemp(Bottom));

			FGwsFormulaStroke Line;
			Line.Start = FVector2D(CursorX - 2.0f, 0.0f);
			Line.End = FVector2D(CursorX + Size * 0.7f + 2.0f, 0.0f);
			Line.Width = 1.0f;
			Line.Color = FLinearColor::White;
			Out.Strokes.Add(MoveTemp(Line));
			CursorX += Size * 0.8f;
			continue;
		}

		FGwsFormulaGlyph G;
		G.Character = FString::Chr(C);
		G.Position = FVector2D(CursorX, 0.0f);
		G.Size = Size;
		G.Color = FLinearColor::White;
		Out.Glyphs.Add(MoveTemp(G));
		CursorX += Size * 0.62f;
	}

	Out.Width = CursorX;
	Out.Height = Size * 1.6f;
	Out.Baseline = Size;
	Out.bValid = Out.Glyphs.Num() > 0;
	return Out;
}

int32 SGwsFormulaWidget::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
	const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
	int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	for (const FGwsFormulaStroke& Stroke : DrawList.Strokes)
	{
		TArray<FVector2D> Points;
		Points.Add(Stroke.Start);
		Points.Add(Stroke.End);
		FSlateDrawElement::MakeLines(OutDrawElements, LayerId + 1,
			AllottedGeometry.ToPaintGeometry(), Points, ESlateDrawEffect::None,
			Stroke.Color * Color, true, Stroke.Width);
	}

	for (const FGwsFormulaRect& Rect : DrawList.Rects)
	{
		FSlateDrawElement::MakeBox(OutDrawElements, LayerId + 2,
			AllottedGeometry.ToPaintGeometry(Rect.Size,
				FSlateLayoutTransform(Rect.Position)),
			FCoreStyle::Get().GetBrush("WhiteBrush"), ESlateDrawEffect::None,
			Rect.Color * Color);
	}

	for (const FGwsFormulaGlyph& Glyph : DrawList.Glyphs)
	{
		const int32 FontSize = FMath::Clamp(FMath::RoundToInt(Glyph.Size), 6, 96);
		const FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle(
			(Glyph.Style & 1) ? TEXT("Bold") : TEXT("Regular"), FontSize);
		// MicroTeX 给的是基线坐标；Slate MakeText 用左上角坐标
		const FVector2D Offset(Glyph.Position.X, Glyph.Position.Y - Glyph.Size * 0.8f);
		FSlateDrawElement::MakeText(OutDrawElements, LayerId + 3,
			AllottedGeometry.ToPaintGeometry(FVector2D(Glyph.Size * 1.2f, Glyph.Size * 1.5f),
				FSlateLayoutTransform(Offset)),
			Glyph.Character, Font, ESlateDrawEffect::None, Glyph.Color * Color);
	}

	return LayerId + 4;
}

FVector2D SGwsFormulaWidget::ComputeDesiredSize(float LayoutScaleMultiplier) const
{
	return FVector2D(FMath::Max(8.0f, DrawList.Width), FMath::Max(16.0f, DrawList.Height));
}
