// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "gwsexpressiontranslator.h"

namespace
{
	using GwsSym::FGwsSymNumber;

	/** 精确解析器：递归下降，只产出 GwsSym 符号数，不出现 float/double。 */
	class FExactParser
	{
	public:
		explicit FExactParser(const FString& InText) : Text(InText) {}

		bool Parse(FGwsSymNumber& OutValue, FString& OutError)
		{
			OutValue = ParseExpression(OutError);
			SkipWhite();
			if (OutError.IsEmpty() && Pos < Text.Len())
				OutError = FString::Printf(TEXT("位置 %d：多余字符 '%c'"), Pos, Text[Pos]);
			return OutError.IsEmpty() && OutValue.IsValid();
		}

	private:
		const FString& Text;
		int32 Pos = 0;

		void SkipWhite()
		{
			while (Pos < Text.Len() && FChar::IsWhitespace(Text[Pos]))
				++Pos;
		}

		bool Starts(const TCHAR* Token) const
		{
			const int32 N = FCString::Strlen(Token);
			if (Pos + N > Text.Len())
				return false;
			for (int32 i = 0; i < N; ++i)
			{
				if (Text[Pos + i] != Token[i])
					return false;
			}
			return true;
		}

		bool Expect(TCHAR C, FString& Error)
		{
			SkipWhite();
			if (Pos < Text.Len() && Text[Pos] == C)
			{
				++Pos;
				return true;
			}
			Error = FString::Printf(TEXT("位置 %d：期望 '%c'"), Pos, C);
			return false;
		}

		static bool SafeMulAdd10(int64 Value, int64 Digit, int64& Out)
		{
			const int64 Max = TNumericLimits<int64>::Max();
			if (Value > (Max - Digit) / 10)
				return false;
			Out = Value * 10 + Digit;
			return true;
		}

		FGwsSymNumber ParseNumber(FString& Error)
		{
			SkipWhite();
			int64 Num = 0;
			int64 Den = 1;
			bool bAny = false;
			while (Pos < Text.Len() && FChar::IsDigit(Text[Pos]))
			{
				if (!SafeMulAdd10(Num, Text[Pos] - TCHAR('0'), Num))
				{
					Error = FString::Printf(TEXT("位置 %d：整数部分溢出"), Pos);
					return FGwsSymNumber::Invalid();
				}
				++Pos;
				bAny = true;
			}
			if (Pos < Text.Len() && Text[Pos] == TCHAR('.'))
			{
				++Pos;
				int32 FracDigits = 0;
				while (Pos < Text.Len() && FChar::IsDigit(Text[Pos]))
				{
					if (FracDigits >= 18 || !SafeMulAdd10(Num, Text[Pos] - TCHAR('0'), Num)
						|| !SafeMulAdd10(Den, 0, Den))
					{
						Error = FString::Printf(TEXT("位置 %d：小数部分超出 18 位精度"), Pos);
						return FGwsSymNumber::Invalid();
					}
					++FracDigits;
					++Pos;
					bAny = true;
				}
			}
			if (!bAny)
			{
				Error = FString::Printf(TEXT("位置 %d：期望数字"), Pos);
				return FGwsSymNumber::Invalid();
			}
			return FGwsSymNumber::Fraction(Num, Den);
		}

		FGwsSymNumber ParsePrimary(FString& Error)
		{
			SkipWhite();
			if (Pos >= Text.Len())
			{
				Error = TEXT("表达式意外结束");
				return FGwsSymNumber::Invalid();
			}

			if (Starts(TEXT("\\frac")))
			{
				Pos += 5;
				if (!Expect(TCHAR('{'), Error)) return FGwsSymNumber::Invalid();
				const FGwsSymNumber Numerator = ParseExpression(Error);
				if (!Error.IsEmpty()) return FGwsSymNumber::Invalid();
				if (!Expect(TCHAR('}'), Error)) return FGwsSymNumber::Invalid();
				if (!Expect(TCHAR('{'), Error)) return FGwsSymNumber::Invalid();
				const FGwsSymNumber Denominator = ParseExpression(Error);
				if (!Error.IsEmpty()) return FGwsSymNumber::Invalid();
				if (!Expect(TCHAR('}'), Error)) return FGwsSymNumber::Invalid();
				return Numerator / Denominator;
			}

			if (Starts(TEXT("\\sqrt")))
			{
				Pos += 5;
				if (!Expect(TCHAR('{'), Error)) return FGwsSymNumber::Invalid();
				SkipWhite();
				int64 Radicand = 0;
				bool bAny = false;
				while (Pos < Text.Len() && FChar::IsDigit(Text[Pos]))
				{
					if (!SafeMulAdd10(Radicand, Text[Pos] - TCHAR('0'), Radicand))
					{
						Error = FString::Printf(TEXT("位置 %d：被开方数溢出"), Pos);
						return FGwsSymNumber::Invalid();
					}
					++Pos;
					bAny = true;
				}
				if (!bAny)
				{
					Error = FString::Printf(TEXT("位置 %d：精确模式只支持 \\sqrt{整数}"), Pos);
					return FGwsSymNumber::Invalid();
				}
				if (!Expect(TCHAR('}'), Error)) return FGwsSymNumber::Invalid();
				return GwsSym::Sqrt(static_cast<int64>(Radicand));
			}

			if (Starts(TEXT("\\pi")))
			{
				Error = FString::Printf(TEXT("位置 %d：π 不在 GwsSym 能力范围，请用严格区间库"), Pos);
				return FGwsSymNumber::Invalid();
			}

			if (Text[Pos] == TCHAR('('))
			{
				++Pos;
				const FGwsSymNumber Inner = ParseExpression(Error);
				if (!Error.IsEmpty()) return FGwsSymNumber::Invalid();
				if (!Expect(TCHAR(')'), Error)) return FGwsSymNumber::Invalid();
				return Inner;
			}

			if (FChar::IsDigit(Text[Pos]) || Text[Pos] == TCHAR('.'))
				return ParseNumber(Error);

			Error = FString::Printf(TEXT("位置 %d：无法解析 '%c'"), Pos, Text[Pos]);
			return FGwsSymNumber::Invalid();
		}

		FGwsSymNumber ParsePower(FString& Error)
		{
			FGwsSymNumber Base = ParsePrimary(Error);
			if (!Error.IsEmpty()) return FGwsSymNumber::Invalid();
			SkipWhite();
			if (Pos < Text.Len() && Text[Pos] == TCHAR('^'))
			{
				++Pos;
				SkipWhite();
				int32 Exponent = 0;
				bool bAny = false;
				while (Pos < Text.Len() && FChar::IsDigit(Text[Pos]))
				{
					Exponent = Exponent * 10 + (Text[Pos] - TCHAR('0'));
					++Pos;
					bAny = true;
				}
				if (!bAny)
				{
					Error = FString::Printf(TEXT("位置 %d：精确模式只支持整数次幂"), Pos);
					return FGwsSymNumber::Invalid();
				}
				return GwsSym::Pow(Base, Exponent);
			}
			return Base;
		}

		FGwsSymNumber ParseUnary(FString& Error)
		{
			SkipWhite();
			if (Pos < Text.Len() && Text[Pos] == TCHAR('-'))
			{
				++Pos;
				return -ParseUnary(Error);
			}
			if (Pos < Text.Len() && Text[Pos] == TCHAR('+'))
			{
				++Pos;
				return ParseUnary(Error);
			}
			return ParsePower(Error);
		}

		FGwsSymNumber ParseTerm(FString& Error)
		{
			FGwsSymNumber Left = ParseUnary(Error);
			if (!Error.IsEmpty()) return FGwsSymNumber::Invalid();
			for (;;)
			{
				SkipWhite();
				if (Pos >= Text.Len()) break;
				const TCHAR Op = Text[Pos];
				const bool bExplicitTimes = Starts(TEXT("\\times")) || Starts(TEXT("\\cdot"));
				const bool bImplicit = (Op == TCHAR('(') || (Op == TCHAR('\\') && !bExplicitTimes));
				if (Op != TCHAR('*') && Op != TCHAR('/') && !bImplicit && !bExplicitTimes)
					break;
				if (!bImplicit)
					++Pos;
				if (bExplicitTimes)
					Pos += 5;	// \times / \cdot 整段吃掉
				// 隐乘（2\sqrt{2}、(a)(b)）不消耗字符，交给 ParseUnary 正常解析命令/括号
				const FGwsSymNumber Right = ParseUnary(Error);
				if (!Error.IsEmpty()) return FGwsSymNumber::Invalid();
				Left = (Op == TCHAR('/')) ? Left / Right : Left * Right;
			}
			return Left;
		}

		FGwsSymNumber ParseExpression(FString& Error)
		{
			FGwsSymNumber Left = ParseTerm(Error);
			if (!Error.IsEmpty()) return FGwsSymNumber::Invalid();
			for (;;)
			{
				SkipWhite();
				if (Pos >= Text.Len()) break;
				const TCHAR Op = Text[Pos];
				if (Op != TCHAR('+') && Op != TCHAR('-')) break;
				++Pos;
				const FGwsSymNumber Right = ParseTerm(Error);
				if (!Error.IsEmpty()) return FGwsSymNumber::Invalid();
				Left = (Op == TCHAR('+')) ? Left + Right : Left - Right;
			}
			return Left;
		}
	};

	/** 找到 OpenPos 处 { 或 ( 对应的闭合符；LaTeX 里函数常用 (x)，分数常用 {a}。 */
	int32 FindMatching(const FString& S, int32 OpenPos)
	{
		const TCHAR Open = S[OpenPos];
		const TCHAR Close = (Open == TCHAR('{')) ? TCHAR('}') : TCHAR(')');
		int32 Depth = 0;
		for (int32 i = OpenPos; i < S.Len(); ++i)
		{
			if (S[i] == Open) ++Depth;
			else if (S[i] == Close)
			{
				--Depth;
				if (Depth == 0) return i;
			}
		}
		return INDEX_NONE;
	}

	void SkipSpaces(const FString& S, int32& Pos)
	{
		while (Pos < S.Len() && FChar::IsWhitespace(S[Pos])) ++Pos;
	}

	bool ReadGroup(const FString& S, int32& Pos, FString& Inner, FString& Error)
	{
		SkipSpaces(S, Pos);
		if (Pos >= S.Len() || (S[Pos] != TCHAR('{') && S[Pos] != TCHAR('(')))
		{
			Error = TEXT("FMath 转换：期望 '{' 或 '('");
			return false;
		}
		const int32 Close = FindMatching(S, Pos);
		if (Close == INDEX_NONE)
		{
			Error = TEXT("FMath 转换：括号不匹配");
			return false;
		}
		Inner = S.Mid(Pos + 1, Close - Pos - 1);
		Pos = Close + 1;
		return true;
	}

	/** 把 Output 末尾的原子（标识符/数字/括号块）摘出来作为幂的底数。 */
	FString TakeLastAtom(FString& Output)
	{
		int32 End = Output.Len();
		while (End > 0 && FChar::IsWhitespace(Output[End - 1])) --End;
		if (End <= 0) return FString();

		if (Output[End - 1] == TCHAR(')'))
		{
			int32 Depth = 0;
			int32 Start = End;
			while (Start > 0)
			{
				const TCHAR C = Output[Start - 1];
				if (C == TCHAR(')')) ++Depth;
				else if (C == TCHAR('('))
				{
					--Depth;
					if (Depth == 0) { --Start; break; }
				}
				--Start;
			}
			const FString Atom = Output.Mid(Start, End - Start);
			Output.RemoveAt(Start, End - Start);
			return Atom;
		}

		int32 Start = End;
		while (Start > 0 && (FChar::IsAlnum(Output[Start - 1]) || Output[Start - 1] == TCHAR('_')))
			--Start;
		if (Start == End) return FString();
		const FString Atom = Output.Mid(Start, End - Start);
		Output.RemoveAt(Start, End - Start);
		return Atom;
	}

	FString FStringFromAscii(const TCHAR* Text) { return FString(Text); }
}

namespace GwsExpressionTranslator
{
	bool EvaluateExact(const FString& Expression, FGwsSymNumber& OutValue, FString& OutError)
	{
		OutError.Empty();
		OutValue = FGwsSymNumber::Invalid();
		FExactParser Parser(Expression);
		return Parser.Parse(OutValue, OutError);
	}

	FString ToFMath(const FString& Expression, FString& OutError)
	{
		OutError.Empty();
		FString Output;
		int32 Pos = 0;
		auto Group = [&](FString& Out) -> bool
		{
			if (!ReadGroup(Expression, Pos, Out, OutError))
				return false;
			Out = ToFMath(Out, OutError);	// 组内可能还有 \frac / \sin，递归翻译
			return OutError.IsEmpty();
		};
		while (Pos < Expression.Len())
		{
			TCHAR C = Expression[Pos];
			if (FChar::IsWhitespace(C)) { ++Pos; continue; }

			if (C == TCHAR('\\'))
			{
				if (Expression.Mid(Pos, 5) == TEXT("\\frac"))
				{
					Pos += 5;
					FString A, B;
					if (!Group(A) || !Group(B))
						return FString();
					Output += TEXT("(") + A + TEXT(" / ") + B + TEXT(")");
				}
				else if (Expression.Mid(Pos, 5) == TEXT("\\sqrt"))
				{
					Pos += 5;
					FString A;
					if (!Group(A)) return FString();
					Output += TEXT("FMath::Sqrt(") + A + TEXT(")");
				}
				else if (Expression.Mid(Pos, 4) == TEXT("\\sin"))
				{
					Pos += 4;
					FString A;
					if (!Group(A)) return FString();
					Output += TEXT("FMath::Sin(") + A + TEXT(")");
				}
				else if (Expression.Mid(Pos, 4) == TEXT("\\cos"))
				{
					Pos += 4;
					FString A;
					if (!Group(A)) return FString();
					Output += TEXT("FMath::Cos(") + A + TEXT(")");
				}
				else if (Expression.Mid(Pos, 4) == TEXT("\\tan"))
				{
					Pos += 4;
					FString A;
					if (!Group(A)) return FString();
					Output += TEXT("FMath::Tan(") + A + TEXT(")");
				}
				else if (Expression.Mid(Pos, 4) == TEXT("\\log"))
				{
					Pos += 4;
					FString A;
					if (!Group(A)) return FString();
					Output += TEXT("FMath::Loge(") + A + TEXT(")");
				}
				else if (Expression.Mid(Pos, 4) == TEXT("\\exp"))
				{
					Pos += 4;
					FString A;
					if (!Group(A)) return FString();
					Output += TEXT("FMath::Exp(") + A + TEXT(")");
				}
				else if (Expression.Mid(Pos, 4) == TEXT("\\pi"))
				{
					Pos += 3;
					Output += TEXT("PI");
				}
				else if (Expression.Mid(Pos, 5) == TEXT("\\times") || Expression.Mid(Pos, 5) == TEXT("\\cdot"))
				{
					Pos += 5;
					Output += TEXT("*");
				}
				else if (Expression.Mid(Pos, 5) == TEXT("\\left") || Expression.Mid(Pos, 6) == TEXT("\\right"))
				{
					Pos += Expression.Mid(Pos, 6) == TEXT("\\right") ? 6 : 5;
				}
				else
				{
					// 希腊字母：\theta -> Theta，作为变量名交给调用方
					if (Pos + 1 < Expression.Len() && FChar::IsAlpha(Expression[Pos + 1]))
					{
						const TCHAR Letter = Expression[Pos + 1];
						TCHAR Name[2] = { Letter, 0 };
						FString Var = FStringFromAscii(Name);
						Var[0] = FChar::ToUpper(Var[0]);
						Output += Var;
						Pos += 2;
					}
					else
					{
						OutError = FString::Printf(TEXT("位置 %d：不支持的 LaTeX 命令"), Pos);
						return FString();
					}
				}
				continue;
			}

			if (C == TCHAR('^'))
			{
				++Pos;
				FString Exponent;
				if (Pos < Expression.Len() && Expression[Pos] == TCHAR('{'))
				{
					if (!ReadGroup(Expression, Pos, Exponent, OutError)) return FString();
				}
				else if (Pos < Expression.Len())
				{
					Exponent = FString::Chr(Expression[Pos]);
					++Pos;
				}
				else
				{
					OutError = TEXT("FMath 转换：'^' 后缺少指数");
					return FString();
				}
				const FString Base = TakeLastAtom(Output);
				if (Base.IsEmpty())
				{
					OutError = TEXT("FMath 转换：'^' 前缺少底数");
					return FString();
				}
				Output += TEXT("FMath::Pow(") + Base + TEXT(", ") + Exponent + TEXT(")");
				continue;
			}

			Output += C;
			++Pos;
		}
		return Output;
	}

	FString ToString(const FGwsSymNumber& Value)
	{
		return Value.ToString();
	}
}
