/*
 * GeoGebra - Dynamic Mathematics for Everyone
 * Copyright (c) GeoGebra GmbH, Altenbergerstr. 69, 4040 Linz, Austria
 * https://www.geogebra.org
 *
 * This file is licensed by GeoGebra GmbH under the EUPL 1.2 licence and
 * may be used under the EUPL 1.2 in compatible projects (see Article 5
 * and the Appendix of EUPL 1.2 for details).
 * You may obtain a copy of the licence at:
 * https://interoperable-europe.ec.europa.eu/collection/eupl/eupl-text-eupl-12
 *
 * Note: The overall GeoGebra software package is free to use for
 * non-commercial purposes only.
 * See https://www.geogebra.org/license for full licensing details
 *
 * C++ 移植说明：来源 GParser.java / FunctionParser.java (commit 1c327959)。
 */
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "ggbport/GgbExpression.h"

namespace
{
	constexpr double GwsGgbPi = 3.14159265358979323846;

	/** 词法记号。 */
	struct FGwsGgbToken
	{
		enum class EKind : uint8 { Number, Ident, Op, End, Invalid };
		EKind Kind = EKind::End;
		FString Text;
		double Number = 0.0;
		int32 Pos = 0;
	};

	/** 词法分析：数字/标识符/运算符；标识符的 pi/π 也在解析期当常量处理。 */
	TArray<FGwsGgbToken> GwsGgbTokenize(const FString& Text, FString& OutError)
	{
		TArray<FGwsGgbToken> Tokens;
		const int32 Len = Text.Len();
		int32 i = 0;
		while (i < Len)
		{
			const TCHAR C = Text[i];
			if (FChar::IsWhitespace(C)) { ++i; continue; }

			FGwsGgbToken T;
			T.Pos = i;
			if (FChar::IsDigit(C) || C == TCHAR('.'))
			{
				int32 Start = i;
				while (i < Len && (FChar::IsDigit(Text[i]) || Text[i] == TCHAR('.'))) ++i;
				const FString Num = Text.Mid(Start, i - Start);
				T.Kind = FGwsGgbToken::EKind::Number;
				T.Number = FCString::Atod(*Num);
				T.Text = Num;
				Tokens.Add(T);
				continue;
			}
			if (FChar::IsAlpha(C))
			{
				int32 Start = i;
				while (i < Len && (FChar::IsAlpha(Text[i]) || FChar::IsDigit(Text[i]))) ++i;
				T.Kind = FGwsGgbToken::EKind::Ident;
				T.Text = Text.Mid(Start, i - Start);
				Tokens.Add(T);
				continue;
			}
			// UTF-8 π 在 FString 里是两个 WCHAR 之外的字符；这里只按单个 TCHAR 处理数学符号。
			if (C == TCHAR(0x03C0))   // π
			{
				T.Kind = FGwsGgbToken::EKind::Ident;
				T.Text = TEXT("pi");
				++i;
				Tokens.Add(T);
				continue;
			}
			if (C == TCHAR('+') || C == TCHAR('-') || C == TCHAR('*') || C == TCHAR('/')
				|| C == TCHAR('^') || C == TCHAR('(') || C == TCHAR(')') || C == TCHAR(','))
			{
				T.Kind = FGwsGgbToken::EKind::Op;
				T.Text = FString::Chr(C);
				++i;
				Tokens.Add(T);
				continue;
			}
			OutError = FString::Printf(TEXT("位置 %d：无法识别的字符 '%c'"), i, C);
			Tokens.Reset();
			return Tokens;
		}
		FGwsGgbToken End;
		End.Kind = FGwsGgbToken::EKind::End;
		End.Pos = Len;
		Tokens.Add(End);
		return Tokens;
	}

	/** 递归下降解析器。 */
	class FGwsGgbParser
	{
	public:
		FGwsGgbParser(const TArray<FGwsGgbToken>& InTokens) : Tokens(InTokens) {}

		bool Parse(GgbPort::FGgbExpr& OutExpr, FString& OutError)
		{
			OutExpr = ParseSum(OutError);
			if (!OutError.IsEmpty()) return false;
			if (Peek().Kind != FGwsGgbToken::EKind::End)
			{
				OutError = FString::Printf(TEXT("位置 %d：多余记号 '%s'"), Peek().Pos, *Peek().Text);
				return false;
			}
			return true;
		}

	private:
		const FGwsGgbToken& Peek() const { return Tokens[Pos]; }
		FGwsGgbToken Take() { return Tokens[Pos++]; }
		bool IsOp(const TCHAR* Op) const
		{
			return Peek().Kind == FGwsGgbToken::EKind::Op && Peek().Text == FString(Op);
		}

		// sum := product (('+'|'-') product)*
		GgbPort::FGgbExpr ParseSum(FString& Err)
		{
			GgbPort::FGgbExpr Left = ParseProduct(Err);
			while (Err.IsEmpty() && (IsOp(TEXT("+")) || IsOp(TEXT("-"))))
			{
				const FString Op = Take().Text;
				GgbPort::FGgbExpr Right = ParseProduct(Err);
				GgbPort::FGgbExpr Node;
				Node.Kind = GgbPort::EGgbExprNode::Binary;
				Node.Name = Op;
				Node.Children.Add(Left);
				Node.Children.Add(Right);
				Left = Node;
			}
			return Left;
		}

		// product := power (('*'|'/') power)*
		GgbPort::FGgbExpr ParseProduct(FString& Err)
		{
			GgbPort::FGgbExpr Left = ParsePower(Err);
			while (Err.IsEmpty() && (IsOp(TEXT("*")) || IsOp(TEXT("/"))))
			{
				const FString Op = Take().Text;
				GgbPort::FGgbExpr Right = ParsePower(Err);
				GgbPort::FGgbExpr Node;
				Node.Kind = GgbPort::EGgbExprNode::Binary;
				Node.Name = Op;
				Node.Children.Add(Left);
				Node.Children.Add(Right);
				Left = Node;
			}
			return Left;
		}

		// power := unary ('^' power)?   右结合
		GgbPort::FGgbExpr ParsePower(FString& Err)
		{
			GgbPort::FGgbExpr Base = ParseUnary(Err);
			if (Err.IsEmpty() && IsOp(TEXT("^")))
			{
				Take();
				GgbPort::FGgbExpr Exp = ParsePower(Err);
				GgbPort::FGgbExpr Node;
				Node.Kind = GgbPort::EGgbExprNode::Binary;
				Node.Name = TEXT("^");
				Node.Children.Add(Base);
				Node.Children.Add(Exp);
				return Node;
			}
			return Base;
		}

		// unary := ('+'|'-') unary | primary
		GgbPort::FGgbExpr ParseUnary(FString& Err)
		{
			if (IsOp(TEXT("+")) || IsOp(TEXT("-")))
			{
				const FString Op = Take().Text;
				GgbPort::FGgbExpr Operand = ParseUnary(Err);
				GgbPort::FGgbExpr Node;
				Node.Kind = GgbPort::EGgbExprNode::Unary;
				Node.Name = Op;
				Node.Children.Add(Operand);
				return Node;
			}
			return ParsePrimary(Err);
		}

		// primary := number | ident | ident '(' sum ')' | '(' sum ')'
		GgbPort::FGgbExpr ParsePrimary(FString& Err)
		{
			if (Peek().Kind == FGwsGgbToken::EKind::Number)
			{
				GgbPort::FGgbExpr Node;
				Node.Kind = GgbPort::EGgbExprNode::Number;
				Node.Number = Take().Number;
				return Node;
			}
			if (Peek().Kind == FGwsGgbToken::EKind::Ident)
			{
				const FString Name = Take().Text;
				if (IsOp(TEXT("(")))
				{
					Take();
					GgbPort::FGgbExpr Arg = ParseSum(Err);
					if (Err.IsEmpty() && !IsOp(TEXT(")")))
					{
						Err = FString::Printf(TEXT("位置 %d：函数 %s 缺少 ')'"), Peek().Pos, *Name);
						return GgbPort::FGgbExpr();
					}
					if (Err.IsEmpty()) Take();
					GgbPort::FGgbExpr Node;
					Node.Kind = GgbPort::EGgbExprNode::Function;
					Node.Name = Name.ToLower();
					Node.Children.Add(Arg);
					return Node;
				}
				GgbPort::FGgbExpr Node;
				if (Name.ToLower() == TEXT("pi"))
				{
					Node.Kind = GgbPort::EGgbExprNode::Number;
					Node.Number = GwsGgbPi;
				}
				else
				{
					Node.Kind = GgbPort::EGgbExprNode::Variable;
					Node.Name = Name;
				}
				return Node;
			}
			if (IsOp(TEXT("(")))
			{
				Take();
				GgbPort::FGgbExpr Inner = ParseSum(Err);
				if (Err.IsEmpty() && !IsOp(TEXT(")")))
				{
					Err = FString::Printf(TEXT("位置 %d：缺少 ')'"), Peek().Pos);
					return GgbPort::FGgbExpr();
				}
				if (Err.IsEmpty()) Take();
				return Inner;
			}
			Err = FString::Printf(TEXT("位置 %d：期望数字/变量/'('，得到 '%s'"), Peek().Pos, *Peek().Text);
			return GgbPort::FGgbExpr();
		}

		const TArray<FGwsGgbToken>& Tokens;
		int32 Pos = 0;
	};

	bool GwsGgbIsKnownFunction(const FString& Name)
	{
		return Name == TEXT("sin") || Name == TEXT("cos") || Name == TEXT("tan")
			|| Name == TEXT("sqrt") || Name == TEXT("abs") || Name == TEXT("log")
			|| Name == TEXT("exp");
	}
}

GgbPort::FGgbParseResult GgbPort::ParseExpression(const FString& Text)
{
	FGgbParseResult Result;
	FString LexError;
	const TArray<FGwsGgbToken> Tokens = GwsGgbTokenize(Text, LexError);
	if (!LexError.IsEmpty())
	{
		Result.Error = LexError;
		return Result;
	}
	FGwsGgbParser Parser(Tokens);
	Result.bValid = Parser.Parse(Result.Expr, Result.Error);
	return Result;
}

bool GgbPort::EvaluateExpression(const FGgbExpr& Expr,
	const TMap<FString, double>& Variables, double& OutValue, bool& bHadUndefined, FString& OutError)
{
	OutValue = 0.0;
	switch (Expr.Kind)
	{
	case EGgbExprNode::Number:
		OutValue = Expr.Number;
		return true;
	case EGgbExprNode::Variable:
	{
		if (const double* V = Variables.Find(Expr.Name))
		{
			OutValue = *V;
			return true;
		}
		bHadUndefined = true;
		OutValue = 0.0;   // GGB 对未定义变量按 0 处理
		return true;
	}
	case EGgbExprNode::Unary:
	{
		double Operand = 0.0;
		if (!EvaluateExpression(Expr.Children[0], Variables, Operand, bHadUndefined, OutError)) return false;
		OutValue = (Expr.Name == TEXT("-")) ? -Operand : Operand;
		return true;
	}
	case EGgbExprNode::Binary:
	{
		double L = 0.0, R = 0.0;
		if (!EvaluateExpression(Expr.Children[0], Variables, L, bHadUndefined, OutError)) return false;
		if (!EvaluateExpression(Expr.Children[1], Variables, R, bHadUndefined, OutError)) return false;
		if (Expr.Name == TEXT("+")) OutValue = L + R;
		else if (Expr.Name == TEXT("-")) OutValue = L - R;
		else if (Expr.Name == TEXT("*")) OutValue = L * R;
		else if (Expr.Name == TEXT("/"))
		{
			if (FMath::IsNearlyZero(R)) { OutError = TEXT("除零"); return false; }
			OutValue = L / R;
		}
		else if (Expr.Name == TEXT("^")) OutValue = FMath::Pow(L, R);
		else { OutError = FString::Printf(TEXT("未知运算符 %s"), *Expr.Name); return false; }
		return true;
	}
	case EGgbExprNode::Function:
	{
		if (!GwsGgbIsKnownFunction(Expr.Name))
		{
			OutError = FString::Printf(TEXT("不支持的函数 %s"), *Expr.Name);
			return false;
		}
		double Arg = 0.0;
		if (!EvaluateExpression(Expr.Children[0], Variables, Arg, bHadUndefined, OutError)) return false;
		if (Expr.Name == TEXT("sin")) OutValue = FMath::Sin(Arg);
		else if (Expr.Name == TEXT("cos")) OutValue = FMath::Cos(Arg);
		else if (Expr.Name == TEXT("tan")) OutValue = FMath::Tan(Arg);
		else if (Expr.Name == TEXT("sqrt"))
		{
			if (Arg < 0.0) { OutError = TEXT("sqrt 定义域错误"); return false; }
			OutValue = FMath::Sqrt(Arg);
		}
		else if (Expr.Name == TEXT("abs")) OutValue = FMath::Abs(Arg);
		else if (Expr.Name == TEXT("log"))
		{
			if (Arg <= 0.0) { OutError = TEXT("log 定义域错误"); return false; }
			OutValue = FMath::LogX(FMath::e, Arg);
		}
		else if (Expr.Name == TEXT("exp")) OutValue = FMath::Exp(Arg);
		return true;
	}
	default:
		OutError = TEXT("未知表达式节点");
		return false;
	}
}

FString GgbPort::SolverVersion()
{
	return TEXT("GgbPort::Expression 1.0 (GGB subset: +-*/^, unary, funcs, variables; EUPL->AGPL)");
}
