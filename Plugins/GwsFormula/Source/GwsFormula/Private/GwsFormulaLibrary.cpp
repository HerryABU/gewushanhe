// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "GwsFormulaLibrary.h"

#include "latex.h"
#include "render.h"
#include "graphic/graphic.h"

#include "Interfaces/IPluginManager.h"
#include "Misc/Paths.h"

namespace
{
	/** MicroTeX 的字体抽象：UE 侧只保留度量，字形交给 Slate 字体绘制。 */
	class FGwsSlateFont : public tex::Font
	{
	public:
		FGwsSlateFont(float InSize, int32 InStyle) : Size(InSize), Style(InStyle) {}

		float getSize() const override { return Size; }

		tex::sptr<tex::Font> deriveFont(int style) const override
		{
			return std::make_shared<FGwsSlateFont>(Size, style);
		}

		bool operator==(const tex::Font& Other) const override
		{
			// UE 以 /GR- 编译，所有 tex::Font 都由本模块的 create/_create 构造，故 static_cast 安全
			const FGwsSlateFont* O = static_cast<const FGwsSlateFont*>(&Other);
			return O && O->Size == Size && O->Style == Style;
		}

		bool operator!=(const tex::Font& Other) const override { return !(*this == Other); }

		int32 GetStyle() const { return Style; }

	private:
		float Size;
		int32 Style;
	};

	class FGwsSlateTextLayout : public tex::TextLayout
	{
	public:
		FGwsSlateTextLayout(const std::wstring& InText, const tex::sptr<tex::Font>& InFont)
			: Text(InText), Font(InFont) {}

		void getBounds(tex::Rect& Bounds) override
		{
			const float Size = Font ? Font->getSize() : 12.0f;
			Bounds = tex::Rect(0, 0, static_cast<float>(Text.size()) * Size * 0.55f, Size);
		}

		void draw(tex::Graphics2D& G2, float X, float Y) override
		{
			G2.drawText(Text, X, Y);
		}

	private:
		std::wstring Text;
		tex::sptr<tex::Font> Font;
	};

	FLinearColor ToLinear(tex::color C)
	{
		const float A = static_cast<float>((C >> 24) & 0xff) / 255.0f;
		const float R = static_cast<float>((C >> 16) & 0xff) / 255.0f;
		const float G = static_cast<float>((C >> 8) & 0xff) / 255.0f;
		const float B = static_cast<float>(C & 0xff) / 255.0f;
		return FLinearColor(R, G, B, A == 0.0f ? 1.0f : A);
	}

	/** MicroTeX 的 Graphics2D 后端：把排版结果录成 Slate 可消费的绘制清单。 */
	class FGwsSlateGraphics2D : public tex::Graphics2D
	{
	public:
		explicit FGwsSlateGraphics2D(FGwsFormulaDrawList& InList) : List(InList) {}

		void setColor(tex::color C) override { Color = ToLinear(C); }
		tex::color getColor() const override { return 0xffffffff; }
		void setStroke(const tex::Stroke& S) override { Width = S.lineWidth; }
		const tex::Stroke& getStroke() const override { return Stroke; }
		void setStrokeWidth(float W) override { Width = W; }
		const tex::Font* getFont() const override { return CurrentFont; }
		void setFont(const tex::Font* F) override { CurrentFont = F; }

		void translate(float Dx, float Dy) override { OffX += Dx * ScaleX; OffY += Dy * ScaleY; }
		void scale(float Sx, float Sy) override { ScaleX *= Sx; ScaleY *= Sy; }
		void rotate(float Angle) override { Rotation += Angle; }
		void rotate(float Angle, float Px, float Py) override
		{
			Rotation += Angle;
			OffX += Px;
			OffY += Py;
		}
		void reset() override { ScaleX = ScaleY = 1.0f; OffX = OffY = Rotation = 0.0f; }
		float sx() const override { return ScaleX; }
		float sy() const override { return ScaleY; }

		void drawChar(wchar_t C, float X, float Y) override
		{
			FGwsFormulaGlyph G;
			G.Character = FString::Chr(C);
			G.Position = FVector2D(OffX + X * ScaleX, OffY + Y * ScaleY);
			G.Size = (CurrentFont ? CurrentFont->getSize() : 12.0f) * ScaleY;
			G.Color = Color;
			const FGwsSlateFont* SlateFont = static_cast<const FGwsSlateFont*>(CurrentFont);
			G.Style = SlateFont ? SlateFont->GetStyle() : 0;
			List.Glyphs.Add(MoveTemp(G));
		}

		void drawText(const std::wstring& Text, float X, float Y) override
		{
			for (wchar_t C : Text)
				drawChar(C, X, Y);
				// 简单等宽推进；MicroTeX 主要用 drawChar 排数学符号
		}

		void drawLine(float X1, float Y1, float X2, float Y2) override
		{
			FGwsFormulaStroke S;
			S.Start = FVector2D(OffX + X1 * ScaleX, OffY + Y1 * ScaleY);
			S.End = FVector2D(OffX + X2 * ScaleX, OffY + Y2 * ScaleY);
			S.Width = FMath::Max(1.0f, Width * ScaleY);
			S.Color = Color;
			List.Strokes.Add(MoveTemp(S));
		}

		void addRect(float X, float Y, float W, float H, float R, bool bFill)
		{
			FGwsFormulaRect Rect;
			Rect.Position = FVector2D(OffX + X * ScaleX, OffY + Y * ScaleY);
			Rect.Size = FVector2D(W * ScaleX, H * ScaleY);
			Rect.bFilled = bFill;
			Rect.Radius = R;
			Rect.Color = Color;
			List.Rects.Add(MoveTemp(Rect));
		}

		void drawRect(float X, float Y, float W, float H) override { addRect(X, Y, W, H, 0, false); }
		void fillRect(float X, float Y, float W, float H) override { addRect(X, Y, W, H, 0, true); }
		void drawRoundRect(float X, float Y, float W, float H, float Rx, float Ry) override
		{
			addRect(X, Y, W, H, FMath::Min(Rx, Ry), false);
		}
		void fillRoundRect(float X, float Y, float W, float H, float Rx, float Ry) override
		{
			addRect(X, Y, W, H, FMath::Min(Rx, Ry), true);
		}

	private:
		FGwsFormulaDrawList& List;
		tex::Stroke Stroke;
		const tex::Font* CurrentFont = nullptr;
		FLinearColor Color = FLinearColor::White;
		float ScaleX = 1.0f, ScaleY = 1.0f;
		float OffX = 0.0f, OffY = 0.0f;
		float Rotation = 0.0f;
		float Width = 1.0f;
	};
}

namespace tex
{
	Font* Font::create(const std::string& /*File*/, float Size)
	{
		return new FGwsSlateFont(Size, 0);
	}

	sptr<Font> Font::_create(const std::string& /*Name*/, int Style, float Size)
	{
		return std::make_shared<FGwsSlateFont>(Size, Style);
	}

	sptr<TextLayout> TextLayout::create(const std::wstring& Src, const sptr<Font>& Font)
	{
		return std::make_shared<FGwsSlateTextLayout>(Src, Font);
	}
}

void UGwsFormulaLibrary::Build(const FString& Latex, float TextSize, FGwsFormulaDrawList& OutList, FString& Error)
{
	OutList = FGwsFormulaDrawList();
	Error.Empty();

	static bool bInitialized = false;
	if (!bInitialized)
	{
		const TSharedPtr<IPlugin> Plugin = IPluginManager::Get().FindPlugin(TEXT("GwsFormula"));
		const FString ResRoot = Plugin.IsValid()
			? Plugin->GetBaseDir() / TEXT("Resources/MicroTeX")
			: FPaths::ProjectDir() / TEXT("Plugins/GwsFormula/Resources/MicroTeX");
		const std::string ResPath = TCHAR_TO_UTF8(*ResRoot);
		tex::LaTeX::init(ResPath);
		bInitialized = true;
	}

	tex::TeXRender* Render = tex::LaTeX::parse(std::wstring(*Latex), 720,
		FMath::Max(8.0f, TextSize), FMath::Max(8.0f, TextSize) * 1.2f, 0xffffffff);
	if (!Render)
	{
		Error = TEXT("MicroTeX 解析失败（公式可能不完整）");
		return;
	}

	FGwsSlateGraphics2D Graphics(OutList);
	Render->draw(Graphics, 0, 0);
	OutList.Width = static_cast<float>(Render->getWidth());
	OutList.Height = static_cast<float>(Render->getHeight());
	OutList.Baseline = Render->getBaseline();
	OutList.bValid = OutList.Glyphs.Num() > 0 || OutList.Strokes.Num() > 0;
	delete Render;

	if (!OutList.bValid)
		Error = TEXT("MicroTeX 未产出任何可绘制元素");
}
