// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include "gwsstdtypes.h"

#include <string>
#include <vector>
#include <cstdint>
#include <cmath>
#include <algorithm>
#include <limits>

/**
 * GwsSym —— 精确符号数（GwsSym::FGwsSymNumber）
 *
 * 【禁止事项】严禁用 float / double 去"模仿"符号数学。√2 不是 1.41421356，
 * 1/3 不是 0.33333333。本库内部的加、减、乘、除、比较、判号全部是 **整数运算**，
 * 慢一点无所谓，但结果必须精确、可回代验证。全库只有 Approximate() 一个浮点出口，
 * 专供绘制与日志，**任何判定/比较都不得经过它**。
 *
 * 表示：一个数 = 有限个单项之和，每项形如
 *
 *        (Num / Den) · √Radicand
 *
 *   Num、Den 为 int64_t（Den > 0，已约分到最简分数），Radicand 为**无平方因子**正整数
 *   （Radicand = 1 表示该项是纯有理数）。因为 Radicand 无平方因子，任意两个不同
 *   Radicand 的项在 Q 上线性无关，所以"按 Radicand 合并同类项"后表示是唯一的
 *   —— 这保证了 == 与 ToString() 的确定性。
 *
 * 能精确表示的东西：
 *
 *        GwsSym::Fraction(1, 3)                  -> 1/3
 *        GwsSym::Sqrt(2)                         -> √2
 *        GwsSym::Sqrt(8)                         -> 2√2     （自动提平方因子）
 *        GwsSym::Sqrt(2) * GwsSym::Sqrt(2)       -> 2
 *        GwsSym::Sqrt(1) ...                     -> 1
 *        1/3 + 1/6                               -> 1/2
 *        √2 + 1                                  -> 1 + √2  （两项，保持精确）
 *        1/(1 + √2)                              -> -1 + √2 （有理化，递归消根号）
 *        1/(√2 + √3)                             -> -√2 + √3
 *
 * 不能表示的东西（明确失败，绝不退回浮点近似）：
 *
 *        - 三次及以上的根（√[3]2 属于三次扩张，单项式表示装不下）
 *        - 复数
 *        - 超出 int64_t 的中间结果（含分母相乘膨胀）→ IsValid() == false
 *        - 分母为零 → IsValid() == false
 *
 * 用法与普通 UE 代码无异，看不到任何"转码"或规范化步骤（全在内部完成）：
 *
 *        using GwsSym::FGwsSymNumber;
 *        FGwsSymNumber X = GwsSym::Sqrt(2) + GwsSym::Fraction(1, 3);
 *        if (X * X == GwsSym::Integer(2) + ...) { ... }   // 精确比较，不用 epsilon
 *
 * 为什么不用接近浮点：物理/化学里的配平系数、几何里的化简结果一旦落到浮点，
 * 就会出现"1/3*3 != 1"这类不可回代的结果，测试只能靠容差，等于没有证明。
 */
namespace GwsSym
{
	/** 中间结果溢出 / 非法输入的统一回报：不抛异常（UE 风格），置位非法标志。 */
	using Int = int64_t;

	/** 允许的最大 Radicand：试除提平方因子是 O(√R)，1e12 已经足够快。 */
	inline constexpr Int MaxRadicandLimit = 1000000000000LL;

	/** 递归消根号 / 递归判号的最大深度，超过则判定"表达不出来"，不猜。 */
	inline constexpr int32_t MaxRecursionDepth = 24;

	// ---------------------------------------------------------------- 整数原语

	inline Int IntMax() { return std::numeric_limits<Int>::max(); }
	inline Int IntMin() { return std::numeric_limits<Int>::lowest(); }

	/** 绝对值；MinInt64 没有对应正数，直接判非法。 */
	inline bool AbsI64(Int Value, Int& Out)
	{
		if (Value == IntMin())
		{
			return false;
		}
		Out = (Value < 0) ? -Value : Value;
		return true;
	}

	/** 精确加，溢出返回 false（绝不回退浮点）。 */
	inline bool AddI64(Int A, Int B, Int& Out)
	{
		if ((B > 0 && A > IntMax() - B) || (B < 0 && A < IntMin() - B))
		{
			return false;
		}
		Out = A + B;
		return true;
	}

	/** 精确乘，溢出返回 false。 */
	inline bool MulI64(Int A, Int B, Int& Out)
	{
		if (A == 0 || B == 0)
		{
			Out = 0;
			return true;
		}
		// MinInt64 只能乘 ±1，直接排除，省掉补码边界的所有麻烦。
		if (A == IntMin() || B == IntMin())
		{
			return false;
		}
		const bool bNegative = (A < 0) != (B < 0);
		const uint64_t UA = static_cast<uint64_t>(A < 0 ? -A : A);
		const uint64_t UB = static_cast<uint64_t>(B < 0 ? -B : B);
		if (UA > static_cast<uint64_t>(IntMax()) / UB)
		{
			return false;
		}
		const uint64_t Product = UA * UB;
		Out = bNegative ? -static_cast<Int>(Product) : static_cast<Int>(Product);
		return true;
	}

	/** 欧几里得 gcd，输入先取绝对值。 */
	inline bool GcdI64(Int A, Int B, Int& Out)
	{
		if (!AbsI64(A, A) || !AbsI64(B, B))
		{
			return false;
		}
		while (B != 0)
		{
			const Int T = A % B;
			A = B;
			B = T;
		}
		Out = A;
		return true;
	}

	/**
	 * 把 √R 化成 Coef·√Radicand，Radicand 无平方因子：√8 → 2√2，√18 → 3√2。
	 * 返回 false 表示 R 非法（负数/零/超出 MaxRadicandLimit/系数溢出）。
	 */
	inline bool FactorSquare(Int Radicand, Int& OutCoef, Int& OutRadicand)
	{
		if (Radicand <= 0 || Radicand > MaxRadicandLimit)
		{
			return false;
		}
		OutCoef = 1;
		Int Rest = Radicand;
		for (Int Divisor = 2; Divisor * Divisor <= Rest; ++Divisor)
		{
			const Int Square = Divisor * Divisor;
			while (Rest % Square == 0)
			{
				Rest /= Square;
				if (!MulI64(OutCoef, Divisor, OutCoef))
				{
					return false;
				}
			}
		}
		OutRadicand = Rest;
		return true;
	}

	// ---------------------------------------------------------------- 单项

	/** 一项：(Num/Den)·√Radicand，规范形式见文件头不变量。 */
	struct FGwsSymTerm
	{
		Int Num = 0;
		Int Den = 1;
		Int Radicand = 1;
	};

	// ---------------------------------------------------------------- 多项式（有限和）

	class FGwsSymNumber;

	// 前置声明：这两个函数用公开接口实现，但仍需在类之前可见（默认参数只写一次）。
	inline int32_t SignOf(const FGwsSymNumber& Number, int32_t Depth = 0);
	inline FGwsSymNumber Divide(const FGwsSymNumber& Numerator, const FGwsSymNumber& Denominator, int32_t Depth = 0);

	class FGwsSymNumber
	{
	public:
		FGwsSymNumber() = default;

		/** 非法数：任何后续运算都保持非法，ToString() 返回 "<invalid>"。 */
		static FGwsSymNumber Invalid()
		{
			FGwsSymNumber Result;
			Result.bValid = false;
			return Result;
		}

		static FGwsSymNumber Integer(Int Value)
		{
			FGwsSymNumber Result;
			Result.AddTerm(Value, 1, 1);
			return Result;
		}

		static FGwsSymNumber Fraction(Int Numerator, Int Denominator)
		{
			FGwsSymNumber Result;
			Result.AddTerm(Numerator, Denominator, 1);
			return Result;
		}

		/** √Radicand，自动提平方因子；负数与超范围返回 Invalid()。 */
		static FGwsSymNumber Sqrt(Int Radicand)
		{
			FGwsSymNumber Result;
			Result.AddTerm(1, 1, Radicand);
			return Result;
		}

		/** 整数次幂；负指数先求倒数（照样精确，1/√2 → √2/2）。 */
		static FGwsSymNumber Pow(const FGwsSymNumber& Base, int32_t Exponent)
		{
			if (!Base.IsValid())
			{
				return Invalid();
			}
			if (Exponent == 0)
			{
				return Integer(1);
			}
			// INT32_MIN 取负会溢出，直接判非法而不是靠运气。
			if (Exponent == std::numeric_limits<int32_t>::lowest())
			{
				return Invalid();
			}
			const int32_t Magnitude = (Exponent < 0) ? -Exponent : Exponent;
			FGwsSymNumber Accumulated = Integer(1);
			for (int32_t I = 0; I < Magnitude; ++I)
			{
				Accumulated = Accumulated * Base;
				if (!Accumulated.IsValid())
				{
					return Invalid();
				}
			}
			return (Exponent < 0) ? (Divide(Integer(1), Accumulated, 0)) : Accumulated;
		}

		// ------------------------------------------------------------ 查询

		bool IsValid() const { return bValid; }
		bool IsZero() const { return bValid && Terms.size() == 0; }
		int32_t NumTerms() const { return Terms.size(); }

		/** 全部项都是有理数（没有根号）。 */
		bool IsRational() const
		{
			if (!bValid)
			{
				return false;
			}
			for (const FGwsSymTerm& Term : Terms)
			{
				if (Term.Radicand != 1)
				{
					return false;
				}
			}
			return true;
		}

		/** 最高阶项的 Radicand（空数返回 1），用于递归降维。Terms 始终按 Radicand 升序。 */
		Int MaxRadicand() const
		{
			return Terms.size() > 0 ? Terms.back().Radicand : 1;
		}

		const std::vector<FGwsSymTerm>& GetTerms() const { return Terms; }

		// ------------------------------------------------------------ 四则

		FGwsSymNumber operator-() const
		{
			FGwsSymNumber Result;
			if (!bValid)
			{
				return Invalid();
			}
			for (const FGwsSymTerm& Term : Terms)
			{
				Int Negated;
				if (!MulI64(Term.Num, -1, Negated))
				{
					return Invalid();
				}
				Result.AddTerm(Negated, Term.Den, Term.Radicand);
			}
			return Result;
		}

		FGwsSymNumber operator+(const FGwsSymNumber& Rhs) const
		{
			if (!bValid || !Rhs.bValid)
			{
				return Invalid();
			}
			FGwsSymNumber Result = *this;
			for (const FGwsSymTerm& Term : Rhs.Terms)
			{
				Result.AddTerm(Term.Num, Term.Den, Term.Radicand);
			}
			return Result;
		}

		FGwsSymNumber operator-(const FGwsSymNumber& Rhs) const { return *this + (-Rhs); }

		FGwsSymNumber operator*(const FGwsSymNumber& Rhs) const
		{
			if (!bValid || !Rhs.bValid)
			{
				return Invalid();
			}
			FGwsSymNumber Result;
			for (const FGwsSymTerm& Left : Terms)
			{
				for (const FGwsSymTerm& Right : Rhs.Terms)
				{
					Int Numerator, Denominator, Radicand;
					if (!MulI64(Left.Num, Right.Num, Numerator)
						|| !MulI64(Left.Den, Right.Den, Denominator)
						|| !MulI64(Left.Radicand, Right.Radicand, Radicand))
					{
						return Invalid();
					}
					Result.AddTerm(Numerator, Denominator, Radicand);
					if (!Result.bValid)
					{
						return Invalid();
					}
				}
			}
			return Result;
		}

		FGwsSymNumber operator/(const FGwsSymNumber& Rhs) const { return Divide(*this, Rhs, 0); }

		/** 精确相等：规范形式唯一，逐项比即可（Radicand 无平方因子 ⇒ Q 上线性无关）。 */
		bool operator==(const FGwsSymNumber& Rhs) const
		{
			return Compare(*this, Rhs) == 0;
		}

		bool operator!=(const FGwsSymNumber& Rhs) const { return !(*this == Rhs); }
		bool operator<(const FGwsSymNumber& Rhs) const { return Compare(*this, Rhs) < 0; }
		bool operator>(const FGwsSymNumber& Rhs) const { return Compare(*this, Rhs) > 0; }

		// ------------------------------------------------------------ 输出

		/**
		 * 唯一允许的浮点出口：绘制 / 日志用。
		 * ⚠️ 任何比较、判号、相等性判断都必须走 Compare/SignOf，禁止在这里绕道。
		 */
		double Approximate() const
		{
			double Total = 0.0;
			for (const FGwsSymTerm& Term : Terms)
			{
				const double Root = (Term.Radicand == 1) ? 1.0 : std::sqrt(static_cast<double>(Term.Radicand));
				Total += (static_cast<double>(Term.Num) / static_cast<double>(Term.Den)) * Root;
			}
			return Total;
		}

		/** 形如 "1/3 + √2 - 2√5"，完全精确、与平台无关。 */
		std::string ToString() const
		{
			if (!bValid)
			{
				return "<invalid>";
			}
			if (Terms.size() == 0)
			{
				return "0";
			}
			std::string Out;
			for (int32_t Index = 0; Index < Terms.size(); ++Index)
			{
				const FGwsSymTerm& Term = Terms[Index];
				std::string Magnitude = TermToString(Term);
				const bool bNegative = Term.Num < 0;
				// 首项带符号；后续项用 " + " / " - " 连接，读起来像数学书写。
				if (Index > 0)
				{
					Out += bNegative ? " - " : " + ";
					Out += Magnitude;
				}
				else
				{
					Out += bNegative ? "-" + Magnitude : Magnitude;
				}
			}
			return Out;
		}

		/**
		 * 精确比较：-1 / 0 / 1，出错返回 -2（调用方需先查 IsValid）。
		 * 判号用"按最高根号降维 + 平方比较"，全程整数。
		 */
		static int32_t Compare(const FGwsSymNumber& Left, const FGwsSymNumber& Right)
		{
			if (!Left.bValid || !Right.bValid)
			{
				return -2;
			}
			return SignOf(Left - Right, 0);
		}

	private:
		/** 规范地加入一项（约分 + 提平方因子 + 合并同类项 + 按 Radicand 升序）。 */
		void AddTerm(Int Numerator, Int Denominator, Int Radicand)
		{
			if (!bValid || Numerator == 0)
			{
				return;
			}
			if (Denominator == 0 || Numerator == IntMin() || Denominator == IntMin()
				|| Radicand <= 0 || Radicand > MaxRadicandLimit)
			{
				bValid = false;
				return;
			}
			if (Denominator < 0)
			{
				Numerator = -Numerator;
				Denominator = -Denominator;
			}

			// √Radicand 提平方因子：系数并进分子。
			Int SquareCoef = 1;
			Int Reduced = Radicand;
			if (Radicand != 1)
			{
				if (!FactorSquare(Radicand, SquareCoef, Reduced))
				{
					bValid = false;
					return;
				}
				if (!MulI64(Numerator, SquareCoef, Numerator))
				{
					bValid = false;
					return;
				}
			}

			// 约分到最简。
			Int Gcd = 1;
			if (!GcdI64(Numerator, Denominator, Gcd) || Gcd == 0)
			{
				bValid = false;
				return;
			}
			Numerator /= Gcd;
			Denominator /= Gcd;
			if (Denominator <= 0)
			{
				bValid = false;
				return;
			}

			for (int32_t Index = 0; Index < Terms.size(); ++Index)
			{
				FGwsSymTerm& Existing = Terms[Index];
				if (Existing.Radicand != Reduced)
				{
					continue;
				}
				// a/b + c/d = (a·d + c·b) / (b·d)
				Int LeftPart, RightPart, SumNum, SumDen;
				if (!MulI64(Numerator, Existing.Den, LeftPart)
					|| !MulI64(Existing.Num, Denominator, RightPart)
					|| !AddI64(LeftPart, RightPart, SumNum)
					|| !MulI64(Denominator, Existing.Den, SumDen)
					|| SumDen <= 0)
				{
					bValid = false;
					return;
				}
				if (SumNum == 0)
				{
					Terms.erase(Terms.begin() + (Index));
					return;
				}
				Int ReGcd = 1;
				if (!GcdI64(SumNum, SumDen, ReGcd) || ReGcd == 0)
				{
					bValid = false;
					return;
				}
				Existing.Num = SumNum / ReGcd;
				Existing.Den = SumDen / ReGcd;
				if (Existing.Den <= 0)
				{
					bValid = false;
				}
				return;
			}

			// 新项：插到正确位置，保持升序（数量极少，插入排序足够）。
			FGwsSymTerm NewTerm;
			NewTerm.Num = Numerator;
			NewTerm.Den = Denominator;
			NewTerm.Radicand = Reduced;
			int32_t InsertAt = 0;
			while (InsertAt < Terms.size() && Terms[InsertAt].Radicand < Reduced)
			{
				++InsertAt;
			}
			Terms.insert(Terms.begin() + (InsertAt), NewTerm);
		}

		static std::string TermToString(const FGwsSymTerm& Term)
		{
			Int Magnitude = Term.Num;
			if (Magnitude < 0)
			{
				Magnitude = -Magnitude;
			}
			std::string Coefficient;
			if (Term.Den == 1)
			{
				Coefficient = (Magnitude == 1 && Term.Radicand != 1)
					? std::string()
					: std::to_string(Magnitude);
			}
			else
			{
				Coefficient = (std::to_string(Magnitude) + "/" + std::to_string(Term.Den));
			}
			if (Term.Radicand == 1)
			{
				return Coefficient.empty() ? "1" : Coefficient;
			}
			return Coefficient + "\u221A" + std::to_string(Term.Radicand);
		}

		std::vector<FGwsSymTerm> Terms;
		bool bValid = true;
	};

	/** 把 N 拆成"不含 √Radicand 的部分"与"含 √Radicand 的部分（已提出一个 √Radicand）"。 */
	inline void SplitByRadicand(const FGwsSymNumber& Number, Int Radicand,
		FGwsSymNumber& OutWithout, FGwsSymNumber& OutWith)
	{
		OutWithout = FGwsSymNumber::Integer(0);
		OutWith = FGwsSymNumber::Integer(0);
		for (const FGwsSymTerm& Term : Number.GetTerms())
		{
			if (Term.Radicand % Radicand == 0)
			{
				OutWith = OutWith + FGwsSymNumber::Fraction(Term.Num, Term.Den)
					* FGwsSymNumber::Sqrt(Term.Radicand / Radicand);
			}
			else
			{
				OutWithout = OutWithout + FGwsSymNumber::Fraction(Term.Num, Term.Den)
					* FGwsSymNumber::Sqrt(Term.Radicand);
			}
		}
	}

	/**
	 * 精确判号：-1 / 0 / 1，-2 表示判定失败（溢出或递归超限，绝不猜）。
	 *
	 * 算法（全程整数，无一滴浮点）：
	 *   取最高 Radicand R，把 N 写成 X + Y√R（X、Y 都不含 √R）。
	 *   Y = 0 → 判 X；X 与 Y 同号 → 同号即结果；
	 *   异号 → 比较 |X| 与 |Y|√R，等价于比较 X² 与 R·Y²（都是正数，平方保序），
	 *   而 X²、Y² 都不含 √R —— 维度严格下降，递归必收敛。
	 */
	inline int32_t SignOf(const FGwsSymNumber& Number, int32_t Depth)
	{
		if (!Number.IsValid())
		{
			return -2;
		}
		if (Number.IsZero())
		{
			return 0;
		}
		if (Depth > MaxRecursionDepth)
		{
			return -2;
		}
		const Int Root = Number.MaxRadicand();
		if (Root == 1)
		{
			const FGwsSymTerm& Only = Number.GetTerms()[0];
			return (Only.Num > 0) ? 1 : -1;
		}

		FGwsSymNumber Without, With;
		SplitByRadicand(Number, Root, Without, With);
		const int32_t SignWithout = SignOf(Without, Depth + 1);
		const int32_t SignWith = SignOf(With, Depth + 1);
		if (SignWithout == -2 || SignWith == -2)
		{
			return -2;
		}
		if (SignWith == 0)
		{
			return SignWithout;
		}
		if (SignWithout == 0)
		{
			return SignWith;
		}
		if (SignWithout == SignWith)
		{
			return SignWithout;
		}

		// 异号：|X| vs |Y|√R  ⇔  X² vs R·Y²
		const FGwsSymNumber SquareWithout = Without * Without;
		const FGwsSymNumber SquareWith = With * With * FGwsSymNumber::Integer(Root);
		if (!SquareWithout.IsValid() || !SquareWith.IsValid())
		{
			return -2;
		}
		const int32_t MagnitudeCompare = SignOf(SquareWithout - SquareWith, Depth + 1);
		if (MagnitudeCompare == -2)
		{
			return -2;
		}
		return (MagnitudeCompare > 0) ? SignWithout : SignWith;
	}

	/**
	 * 精确除法（有理化）。单项分母直接化；多项分母用共轭递归消去最高根号：
	 *
	 *   A / (X + Y√R) = A(X − Y√R) / (X² − R·Y²)
	 *
	 * 分母不再含 √R，维度降一，递归直到单项。
	 */
	inline FGwsSymNumber Divide(const FGwsSymNumber& Numerator, const FGwsSymNumber& Denominator, int32_t Depth)
	{
		if (!Numerator.IsValid() || !Denominator.IsValid() || Denominator.IsZero())
		{
			return FGwsSymNumber::Invalid();
		}
		if (Depth > MaxRecursionDepth)
		{
			return FGwsSymNumber::Invalid();
		}

		const std::vector<FGwsSymTerm>& DenTerms = Denominator.GetTerms();

		// 单项分母：直接有理化，不需要递归。
		if (DenTerms.size() == 1)
		{
			const FGwsSymTerm& Term = DenTerms[0];
			if (Term.Radicand == 1)
			{
				// 除以 (c/d) → 乘 (d/c)
				return Numerator * FGwsSymNumber::Fraction(Term.Den, Term.Num);
			}
			// 除以 (c/d)√r = 乘 (d·√r)/(c·r)
			Int ScaledDenominator;
			if (!MulI64(Term.Num, Term.Radicand, ScaledDenominator))
			{
				return FGwsSymNumber::Invalid();
			}
			return Numerator * FGwsSymNumber::Fraction(Term.Den, ScaledDenominator)
				* FGwsSymNumber::Sqrt(Term.Radicand);
		}

		const Int Root = Denominator.MaxRadicand();
		FGwsSymNumber DenWithout, DenWith, NumWithout, NumWith;
		SplitByRadicand(Denominator, Root, DenWithout, DenWith);
		SplitByRadicand(Numerator, Root, NumWithout, NumWith);
		if (DenWith.IsZero())
		{
			// 理论上不会发生（Root 就是最高阶），保险起见按单项继续。
			return Divide(Numerator, DenWithout, Depth + 1);
		}

		// (P + Q√R)(X − Y√R) = (PX − R·QY) + (QX − PY)√R
		const FGwsSymNumber RealPart = NumWithout * DenWithout - DenWith * NumWith * FGwsSymNumber::Integer(Root);
		const FGwsSymNumber RootPart = NumWith * DenWithout - NumWithout * DenWith;
		if (!RealPart.IsValid() || !RootPart.IsValid())
		{
			return FGwsSymNumber::Invalid();
		}

		const FGwsSymNumber NewNumerator = RealPart + RootPart * FGwsSymNumber::Sqrt(Root);
		const FGwsSymNumber NewDenominator = DenWithout * DenWithout - DenWith * DenWith * FGwsSymNumber::Integer(Root);
		if (!NewNumerator.IsValid() || !NewDenominator.IsValid())
		{
			return FGwsSymNumber::Invalid();
		}
		return Divide(NewNumerator, NewDenominator, Depth + 1);
	}

	// ---------------------------------------------------------------- 顶级函数（推荐入口）

	/** 整数：GwsSym::Integer(5) → 5 */
	inline FGwsSymNumber Integer(Int Value) { return FGwsSymNumber::Integer(Value); }

	/** 分数：GwsSym::Fraction(1, 3) → 1/3（自动约分，分母为 0 得 Invalid） */
	inline FGwsSymNumber Fraction(Int Numerator, Int Denominator)
	{
		return FGwsSymNumber::Fraction(Numerator, Denominator);
	}

	/** 根号：GwsSym::Sqrt(8) → 2√2 */
	inline FGwsSymNumber Sqrt(Int Radicand) { return FGwsSymNumber::Sqrt(Radicand); }

	/** 幂：GwsSym::Pow(GwsSym::Sqrt(2), 2) → 2 */
	inline FGwsSymNumber Pow(const FGwsSymNumber& Base, int32_t Exponent)
	{
		return FGwsSymNumber::Pow(Base, Exponent);
	}

	/** 精确比较：-1/0/1，-2 表示失败（先查 IsValid）。 */
	inline int32_t Compare(const FGwsSymNumber& Left, const FGwsSymNumber& Right)
	{
		return FGwsSymNumber::Compare(Left, Right);
	}

	/** 判号：-1/0/1，-2 表示失败。 */
	inline int32_t Sign(const FGwsSymNumber& Value) { return SignOf(Value, 0); }
}
