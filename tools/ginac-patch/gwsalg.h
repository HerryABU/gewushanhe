/** @file gwsalg.h
 *
 *  许可证：格物山禾新增/修改部分采用 AGPL-3.0-or-later。
 *  派生自 GiNaC 1.8.10（Copyright (C) 1999-2026 Johannes Gutenberg University
 *  Mainz, Germany，GPL-2.0-or-later）；上游声明见 NOTICE.md，请勿删除。
 *
 *  GiNaC 补丁：精确实代数数判号层（gws = 格物山禾）。
 *
 *  背景：GiNaC 的 numeric 只装 CLN 的有理数/复数有理数（cl_N = 复有理数），
 *  所以任何含根号的表达式都退化成符号式，`csgn(sqrt(2)-7/5)` 不判、
 *  `sqrt(2) < 3/2` 与 `sqrt(2) > 7/5` 同时返回 false（判不了默认 false，静默错误）。
 *
 *  本层把表达式规约到「平方根线性组合」这个环里：
 *
 *      value = Σ_i (num_i/den_i)·√rad_i        rad_i 为互不相同的无平方因子正整数
 *
 *  该环对加、乘、除封闭（√a·√b = √(ab) 再提平方因子），且每个数在该表示下**唯一**，
 *  所以相等可判；判号用「最高根号拆项 + X² 与 R·Y² 比较」递归降维，
 *  全程 cl_I 大整数，没有浮点、没有 epsilon、没有溢出上限（CLN 任意精度）。
 *
 *  判不出来（含符号、π、四次以上根、因式分解超限、递归超深）时返回 known=false，
 *  由调用方保持 GiNaC 原有行为；绝不猜一个符号。
 */

#ifndef GINAC_GWSALG_H
#define GINAC_GWSALG_H

#if __has_include(<ginac/basic.h>)
#include <ginac/basic.h>
#else
#include "basic.h"
#endif
#if __has_include(<ginac/ex.h>)
#include <ginac/ex.h>
#else
#include "ex.h"
#endif
#if __has_include(<ginac/numeric.h>)
#include <ginac/numeric.h>
#else
#include "numeric.h"
#endif
#if __has_include(<ginac/add.h>)
#include <ginac/add.h>
#else
#include "add.h"
#endif
#if __has_include(<ginac/mul.h>)
#include <ginac/mul.h>
#else
#include "mul.h"
#endif
#if __has_include(<ginac/power.h>)
#include <ginac/power.h>
#else
#include "power.h"
#endif
#if __has_include(<ginac/operators.h>)
#include <ginac/operators.h>
#else
#include "operators.h"
#endif
#if __has_include(<ginac/constant.h>)
#include <ginac/constant.h>
#else
#include "constant.h"
#endif
#if __has_include(<ginac/function.h>)
#include <ginac/function.h>
#else
#include "function.h"
#endif

#include <cln/integer.h>
#include <cln/rational.h>
#include <algorithm>
#include <vector>

namespace GiNaC {
namespace gwsalg {

typedef cln::cl_I I;

/** 一项：(num/den)·√rad */
struct Term
{
	I num;
	I den;
	I rad;

	Term() : num(0), den(1), rad(1) { }
	Term(const I &n, const I &d, const I &r) : num(n), den(d), rad(r) { }
};

/** 平方根线性组合；ok=false 表示该表达式不在本层能力范围内。 */
struct Alg
{
	std::vector<Term> terms;
	bool ok;

	Alg() : ok(true) { }
};

/** 因式分解上限：rad ≤ 10^9 时用 31623 以内的素数试除即可完全判定无平方因子。 */
inline const I &MaxRadicand()
{
	static const I Limit = 1000000000;
	return Limit;
}

/** 递归深度上限，防止人为构造的嵌套把栈吃穿。 */
inline const int MaxDepth = 24;

// ---------------------------------------------------------------- 工具

inline void Strip(Term &t)
{
	if (t.num == 0) {
		t.num = 0;
		t.den = 1;
		t.rad = 1;
		return;
	}
	if (t.den < 0) {
		t.num = -t.num;
		t.den = -t.den;
	}
	I g = cln::gcd(cln::abs(t.num), t.den);
	if (g != 1) {
		t.num = cln::exquo(t.num, g);
		t.den = cln::exquo(t.den, g);
	}
}

inline bool RadLess(const Term &a, const Term &b)
{
	return cln::compare(a.rad, b.rad) < 0;
}

/** 排序 + 合并同 rad + 丢零项。 */
inline void Normalize(Alg &a)
{
	if (!a.ok)
		return;
	std::vector<Term> &v = a.terms;
	for (size_t i = 0; i < v.size(); ++i)
		Strip(v[i]);

	std::sort(v.begin(), v.end(), RadLess);

	std::vector<Term> out;
	for (size_t i = 0; i < v.size(); ++i) {
		if (v[i].num == 0)
			continue;
		if (!out.empty() && out.back().rad == v[i].rad) {
			// (n1/d1 + n2/d2)·√R
			I den = out.back().den * v[i].den;
			I num = out.back().num * v[i].den + v[i].num * out.back().den;
			Term t(num, den, out.back().rad);
			Strip(t);
			if (t.num == 0)
				out.pop_back();
			else
				out.back() = t;
		} else {
			out.push_back(v[i]);
		}
	}
	v.swap(out);
}

/** n = k²·s，s 无平方因子（n>0）。超出范围或分解失败返回 false。 */
inline bool Squarefree(const I &n, I &k, I &s)
{
	if (n <= 0 || n > MaxRadicand())
		return false;

	// 小素数试除：n ≤ 10^9 ⇒ 任何平方因子 p² 必有 p ≤ 31623。
	static std::vector<I> Primes;
	if (Primes.empty()) {
		const int N = 31623;
		std::vector<char> iscomp(N + 1, 0);
		for (int i = 2; i <= N; ++i) {
			if (!iscomp[i]) {
				Primes.push_back(I(i));
				for (long long j = 1LL * i * i; j <= N; j += i)
					iscomp[(size_t)j] = 1;
			}
		}
	}

	k = 1;
	s = 1;
	I rest = n;
	for (size_t i = 0; i < Primes.size(); ++i) {
		const I &p = Primes[i];
		if (p * p > rest)
			break;
		if (cln::mod(rest, p) != 0)
			continue;
		int e = 0;
		while (cln::mod(rest, p) == 0) {
			rest = cln::exquo(rest, p);
			++e;
		}
		// 指数的一半进 k，奇数余下的一个进 s
		for (int j = 0; j < e / 2; ++j)
			k = k * p;
		if (e % 2)
			s = s * p;
	}
	s = s * rest;	// 剩下的部分已无平方因子（rest 的因子都 > 31623，平方必超界）
	return true;
}

/** 常用常量 1/2，避免每次调用都分配 cl_RA。 */
inline const numeric &Half()
{
	static const numeric h(1, 2);
	return h;
}

/** 构造 √rad 的 power 对象并**显式置 evaluated 标志**。
 *  必须置标志：否则 ex::construct_from_basic 会再调一次 power::eval，
 *  我们的 rule 又回到这里 —— 实测会无限递归爆栈（SIGSEGV 在 cln::xmalloc）。 */
inline ex SqrtPower(const I &rad)
{
	power &p = dynallocate<power>(numeric(cln::cl_N(rad)), Half());
	p.setflag(status_flags::evaluated | status_flags::expanded);
	return ex(p);
}

inline ex MakeEx(const Term &t)
{
	cln::cl_RA q = cln::cl_RA(t.num);
	q = q / t.den;
	ex v = numeric(cln::cl_N(q));
	if (t.rad == 1)
		return v;
	if (t.num == 1 && t.den == 1)
		return SqrtPower(t.rad);	// 纯 √s，不再包 mul
	// 走正常的乘法求值：SqrtPower 已置 evaluated
	return v * SqrtPower(t.rad);
}

inline ex MakeEx(const Alg &a)
{
	if (!a.ok)
		return ex();
	if (a.terms.empty())
		return ex(0);
	ex sum = MakeEx(a.terms[0]);
	for (size_t i = 1; i < a.terms.size(); ++i)
		sum = sum + MakeEx(a.terms[i]);
	return sum;
}

// ---------------------------------------------------------------- 四则

inline Alg Add(const Alg &a, const Alg &b)
{
	Alg r;
	if (!a.ok || !b.ok) {
		r.ok = false;
		return r;
	}
	r.terms = a.terms;
	r.terms.insert(r.terms.end(), b.terms.begin(), b.terms.end());
	Normalize(r);
	return r;
}

inline Alg Neg(const Alg &a)
{
	Alg r = a;
	for (size_t i = 0; i < r.terms.size(); ++i)
		r.terms[i].num = -r.terms[i].num;
	return r;
}

inline Alg Sub(const Alg &a, const Alg &b)
{
	return Add(a, Neg(b));
}

inline Alg Mul(const Alg &a, const Alg &b)
{
	Alg r;
	if (!a.ok || !b.ok) {
		r.ok = false;
		return r;
	}
	for (size_t i = 0; i < a.terms.size(); ++i) {
		for (size_t j = 0; j < b.terms.size(); ++j) {
			const Term &x = a.terms[i];
			const Term &y = b.terms[j];
			I k = 1, s = 1;
			if (!Squarefree(x.rad * y.rad, k, s)) {
				r.ok = false;
				return r;
			}
			Term t(x.num * y.num * k, x.den * y.den, s);
			r.terms.push_back(t);
		}
	}
	Normalize(r);
	return r;
}

/** 单项求逆：1/((n/d)√R) = (d/(nR))·√R */
inline bool InvTerm(const Term &t, Term &out)
{
	if (t.num == 0)
		return false;
	// 1/((n/d)√R) = (d/n)·(1/√R) = (d/(nR))·√R
	out = Term(t.den, t.num * t.rad, t.rad);
	Strip(out);
	return true;
}

inline Alg Inv(const Alg &a, int depth = 0);

/** 有理系数：把 Alg 化成单个有理数（不是有理数则失败）。 */
inline bool AsRational(const Alg &a, cln::cl_RA &out)
{
	if (!a.ok)
		return false;
	if (a.terms.empty()) {
		out = cln::cl_RA(0);
		return true;
	}
	if (a.terms.size() == 1 && a.terms[0].rad == 1) {
		out = cln::cl_RA(a.terms[0].num) / a.terms[0].den;
		return true;
	}
	return false;
}

/** X + Y·√R：按最高 rad 拆出 X（其余项）与 Y（该 rad 的有理系数）。 */
inline void SplitHighest(const Alg &a, I &R, Alg &X, cln::cl_RA &Y)
{
	R = a.terms.back().rad;
	cln::cl_RA y = cln::cl_RA(a.terms.back().num) / a.terms.back().den;
	Y = y;
	X.ok = true;
	X.terms.assign(a.terms.begin(), a.terms.end() - 1);
	Normalize(X);
}

inline Alg Inv(const Alg &a, int depth)
{
	Alg r;
	if (!a.ok) {
		r.ok = false;
		return r;
	}
	if (a.terms.empty()) {	// 1/0
		r.ok = false;
		return r;
	}
	if (depth > MaxDepth) {
		r.ok = false;
		return r;
	}
	if (a.terms.size() == 1) {
		Term t;
		if (!InvTerm(a.terms[0], t)) {
			r.ok = false;
			return r;
		}
		r.terms.push_back(t);
		return r;
	}

	// 多项式分母：按最高根号 R 拆成 X + Y√R，乘共轭 X - Y√R，
	// 分母变为 X² - R·Y²（不含 √R），递归降维。
	I R;
	Alg X;
	cln::cl_RA Y;
	SplitHighest(a, R, X, Y);

	Alg conj;
	conj.ok = true;
	conj.terms = X.terms;
	Term yTerm(-cln::numerator(Y), cln::denominator(Y), R);
	conj.terms.push_back(yTerm);
	Normalize(conj);

	Alg XX = Mul(X, X);
	Alg YY;
	YY.ok = true;
	{
		Term t(cln::numerator(Y) * cln::numerator(Y),
		       cln::denominator(Y) * cln::denominator(Y), 1);
		YY.terms.push_back(t);
		Normalize(YY);
	}
	// R·Y²（有理数）
	Alg ratR;
	ratR.ok = true;
	ratR.terms.push_back(Term(R, 1, 1));
	Alg RYY = Mul(YY, ratR);

	Alg denom = Sub(XX, RYY);
	Alg invDenom = Inv(denom, depth + 1);
	if (!invDenom.ok) {
		r.ok = false;
		return r;
	}
	return Mul(conj, invDenom);
}

inline Alg Div(const Alg &a, const Alg &b, int depth = 0)
{
	Alg r;
	if (!a.ok || !b.ok) {
		r.ok = false;
		return r;
	}
	Alg inv = Inv(b, depth);
	if (!inv.ok) {
		r.ok = false;
		return r;
	}
	return Mul(a, inv);
}

// ---------------------------------------------------------------- 判号

/** 返回 -1/0/+1；known=false 表示判不出来（绝不算错，只是不知道）。 */
inline int Sign(const Alg &a, bool &known, int depth = 0)
{
	known = false;
	if (!a.ok)
		return 0;
	if (a.terms.empty()) {
		known = true;
		return 0;
	}
	if (depth > MaxDepth)
		return 0;

	// 单项：(n/d)·√R，d>0、R>0 ⇒ 符号即 n 的符号
	if (a.terms.size() == 1) {
		known = true;
		return (a.terms[0].num > 0) ? 1 : ((a.terms[0].num < 0) ? -1 : 0);
	}

	I R;
	Alg X;
	cln::cl_RA Y;
	SplitHighest(a, R, X, Y);

	// a = X + Y√R，R>0 ⇒ √R>0
	bool kx = false, ky = false;
	const int sx = Sign(X, kx, depth + 1);
	const int sy = (Y > 0) ? 1 : ((Y < 0) ? -1 : 0);
	ky = true;

	if (sy == 0) {	// 不可能：最高项系数为 0 已被 Normalize 丢掉
		known = kx;
		return sx;
	}
	if (kx && sx == sy) {	// 同号相加，符号确定
		known = true;
		return sx;
	}
	if (X.terms.empty()) {	// a = Y√R
		known = ky;
		return sy;
	}

	// 异号：比较 X² 与 R·Y²（两边都非负，比较等价于比较 |X| 与 |Y|√R）
	Alg XX = Mul(X, X);
	Alg YY;
	{
		cln::cl_RA y2 = Y * Y;
		Alg yy;
		yy.ok = true;
		yy.terms.push_back(Term(cln::numerator(y2), cln::denominator(y2), 1));
		Normalize(yy);
		Alg ratR;
		ratR.ok = true;
		ratR.terms.push_back(Term(R, 1, 1));
		YY = Mul(yy, ratR);
	}
	bool kc = false;
	const int c = Sign(Sub(XX, YY), kc, depth + 1);
	if (!kc) {
		known = false;
		return 0;
	}
	if (c == 0) {
		known = true;
		return 0;
	}
	// |X| > |Y|√R ⇒ 符号同 X；否则同 Y
	known = true;
	return (c > 0) ? sx : sy;
}

// ---------------------------------------------------------------- ex 转换

inline bool ToAlg(const ex &e, Alg &out, int depth = 0);

inline bool NumericToAlg(const numeric &n, Alg &out)
{
	if (!n.is_real() || !n.is_rational())
		return false;
	const cln::cl_RA r = cln::the<cln::cl_RA>(n.to_cl_N());
	out.ok = true;
	out.terms.push_back(Term(cln::numerator(r), cln::denominator(r), 1));
	Normalize(out);
	return true;
}

/** √(p/q) 精确化为 (k/q)√s，p>0。 */
inline bool RationalSqrt(const numeric &n, Alg &out)
{
	if (!n.is_real() || !n.is_rational() || !n.is_positive())
		return false;
	const cln::cl_RA r = cln::the<cln::cl_RA>(n.to_cl_N());
	const I p = cln::numerator(r);
	const I q = cln::denominator(r);
	I k = 1, s = 1;
	if (!Squarefree(p * q, k, s))	// √(p/q) = √(pq)/q
		return false;
	out.ok = true;
	out.terms.push_back(Term(k, q, s));
	Normalize(out);
	return true;
}

inline bool ToAlg(const ex &e, Alg &out, int depth)
{
	out.ok = false;
	if (depth > MaxDepth)
		return false;

	if (is_exactly_a<numeric>(e))
		return NumericToAlg(ex_to<numeric>(e), out);

	if (is_exactly_a<add>(e)) {
		Alg acc;
		acc.ok = true;
		for (size_t i = 0; i < e.nops(); ++i) {
			Alg t;
			if (!ToAlg(e.op(i), t, depth + 1))
				return false;
			acc = Add(acc, t);
			if (!acc.ok)
				return false;
		}
		out = acc;
		return true;
	}

	if (is_exactly_a<mul>(e)) {
		Alg acc;
		acc.ok = true;
		acc.terms.push_back(Term(1, 1, 1));
		for (size_t i = 0; i < e.nops(); ++i) {
			Alg t;
			if (!ToAlg(e.op(i), t, depth + 1))
				return false;
			acc = Mul(acc, t);
			if (!acc.ok)
				return false;
		}
		out = acc;
		return true;
	}

	if (is_exactly_a<power>(e)) {
		const ex &basis = e.op(0);
		const ex &expon = e.op(1);
		if (!is_exactly_a<numeric>(expon))
			return false;
		const numeric ne = ex_to<numeric>(expon);

		// 开方要求底数是有理数；整数次幂则允许任意代数数底数
		if (ne.is_equal(Half())) {
			if (!is_exactly_a<numeric>(basis))
				return false;
			return RationalSqrt(ex_to<numeric>(basis), out);
		}

		if (!ne.is_integer())
			return false;

		// 整数次幂：|e| 次连乘 / 求逆
		const cln::cl_I ei = cln::numerator(cln::the<cln::cl_RA>(ne.to_cl_N()));
		// 幂指数过大直接放弃（不是能力范围，是防呆）
		if (cln::abs(ei) > 4096)
			return false;
		const int eiSmall = ne.to_int();
		const long long absExp = (eiSmall < 0) ? -eiSmall : eiSmall;
		Alg base;
		if (!ToAlg(basis, base, depth + 1))
			return false;
		Alg acc;
		acc.ok = true;
		acc.terms.push_back(Term(1, 1, 1));
		for (long long i = 0; i < absExp; ++i) {
			acc = Mul(acc, base);
			if (!acc.ok)
				return false;
		}
		if (ei < 0)
			acc = Inv(acc, depth + 1);
		if (!acc.ok)
			return false;
		out = acc;
		return true;
	}

	return false;
}

// ---------------------------------------------------------------- 严格有理区间（非二次根式 / π）

/** 整数幂：a^n（n 为非负机器整数）。 */
inline I IPow(const I &a, unsigned n)
{
	I r = 1;
	I b = a;
	while (n) {
		if (n & 1)
			r = r * b;
		b = b * b;
		n >>= 1;
	}
	return r;
}

/** 整数 n 次根的下取整：max m : m^n ≤ x（x ≥ 0）。二分，纯整数。 */
inline cln::cl_RA IPowR(const cln::cl_RA &a, unsigned n)
{
	cln::cl_RA r = 1;
	cln::cl_RA b = a;
	while (n) {
		if (n & 1)
			r = r * b;
		b = b * b;
		n >>= 1;
	}
	return r;
}

inline I INthRoot(const I &x, unsigned n)
{
	if (x <= 0 || n == 0)
		return 0;
	if (n == 1)
		return x;
	I hi = 1;
	while (IPow(hi, n) <= x)
		hi = hi * 2;
	I lo = hi >> 1;
	if (lo < 1)
		lo = 1;
	while (hi - lo > 1) {
		const I mid = (hi + lo) >> 1;
		if (IPow(mid, n) <= x)
			lo = mid;
		else
			hi = mid;
	}
	return lo;
}

struct Interval
{
	cln::cl_RA lo;
	cln::cl_RA hi;
	Interval() : lo(0), hi(0) { }
	Interval(const cln::cl_RA &l, const cln::cl_RA &h) : lo(l), hi(h) { }
};

inline I ScaleOf(int bits)
{
	I S = 1;
	for (int i = 0; i < bits; ++i)
		S = S * 2;
	return S;
}

/** x^(1/n) 的严格有理上下界，宽度 ≤ 2^-bits。
 *  取 S=2^bits、N=floor(p·S^n/q)、r=⌊N^(1/n)⌋，
 *  则 (r/S)^n ≤ x 且 x ≤ ((r+1)/S)^n —— 不依赖浮点误差估计。 */
inline void NthRootBounds(const cln::cl_RA &x, unsigned n, int bits,
                          cln::cl_RA &lo, cln::cl_RA &hi)
{
	const I S = ScaleOf(bits);
	const I p = cln::numerator(x);
	const I q = cln::denominator(x);
	const I N = cln::floor1(cln::cl_RA(p * IPow(S, n)), cln::cl_RA(q));
	const I r = INthRoot(N, n);
	lo = cln::cl_RA(r) / S;
	hi = cln::cl_RA(r + 1) / S;
}

/** Machin: π = 16·atan(1/5) − 4·atan(1/239)，交错级数余项由下一项严格界定。 */
inline Interval MachinPi(int bits)
{
	const cln::cl_RA eps = cln::cl_RA(1) / ScaleOf(bits);

	auto atanInv = [&eps](unsigned m, cln::cl_RA &sum, cln::cl_RA &err) {
		sum = 0;
		err = 0;
		const cln::cl_RA base(m);
		for (unsigned k = 0; ; ++k) {
			const cln::cl_RA denom = cln::cl_RA(2 * k + 1) * IPowR(base, 2 * k + 1);
			const cln::cl_RA term = cln::cl_RA(1) / denom;
			sum += (k % 2 == 0) ? term : -term;
			if (term < eps) {
				err = term;	// 交错级数：|余项| ≤ 下一项
				return;
			}
		}
	};

	cln::cl_RA s5, e5, s239, e239;
	atanInv(5, s5, e5);
	atanInv(239, s239, e239);
	return Interval(16 * (s5 - e5) - 4 * (s239 + e239),
	                16 * (s5 + e5) - 4 * (s239 - e239));
}

/** exp(x) 的严格有理上下界：先折半到 |y|≤1，再用正项/交错级数带余项界，最后平方回去。
 *  exp 单调递增，因此 exp([a,b]) = [exp(a)_lo, exp(b)_hi]。 */
inline void ExpRationalBounds(const cln::cl_RA &x, int bits,
                              cln::cl_RA &lo, cln::cl_RA &hi)
{
	cln::cl_RA y = x;
	int halvings = 0;
	while (cln::abs(y) > 1) {
		y = y / 2;
		++halvings;
	}
	const cln::cl_RA eps = cln::cl_RA(1) / ScaleOf(bits + 16);
	cln::cl_RA sum = 1, term = 1, err = 0;
	unsigned k = 0;
	for (; k < 100000; ++k) {
		term = term * y / cln::cl_RA(k + 1);
		sum = sum + term;
		if (cln::abs(term) < eps) {
			const cln::cl_RA next = term * y / cln::cl_RA(k + 2);
			if (y >= 0)
				err = next / (1 - y / cln::cl_RA(k + 3));
			else
				err = cln::abs(next);
			break;
		}
	}
	lo = sum - err;
	hi = sum + err;
	for (int i = 0; i < halvings; ++i) {
		lo = lo * lo;
		hi = hi * hi;
	}
}

/** 严格区间求值；不支持的节点返回 false（绝不返回「大概」的界）。 */
inline bool EvalInterval(const ex &e, int bits, Interval &out)
{
	if (is_exactly_a<numeric>(e)) {
		const numeric &n = ex_to<numeric>(e);
		if (!n.is_real() || !n.is_rational())
			return false;
		const cln::cl_RA r = cln::the<cln::cl_RA>(n.to_cl_N());
		out = Interval(r, r);
		return true;
	}
	if (is_exactly_a<constant>(e) && e.is_equal(Pi)) {
		out = MachinPi(bits);
		return true;
	}
	if (is_exactly_a<add>(e)) {
		Interval acc;
		for (size_t i = 0; i < e.nops(); ++i) {
			Interval t;
			if (!EvalInterval(e.op(i), bits, t))
				return false;
			acc = Interval(acc.lo + t.lo, acc.hi + t.hi);
		}
		out = acc;
		return true;
	}
	if (is_exactly_a<function>(e)) {
		const function &f = ex_to<function>(e);
		if (f.get_name() == "exp" && e.nops() == 1) {
			Interval a;
			if (!EvalInterval(e.op(0), bits, a))
				return false;
			cln::cl_RA alo, ahi, blo, bhi;
			ExpRationalBounds(a.lo, bits, alo, ahi);
			ExpRationalBounds(a.hi, bits, blo, bhi);
			out = Interval(alo, bhi);	// exp 单调递增
			return true;
		}
		return false;
	}
	if (is_exactly_a<mul>(e)) {
		Interval acc(cln::cl_RA(1), cln::cl_RA(1));
		for (size_t i = 0; i < e.nops(); ++i) {
			Interval t;
			if (!EvalInterval(e.op(i), bits, t))
				return false;
			const cln::cl_RA a = acc.lo * t.lo, b = acc.lo * t.hi;
			const cln::cl_RA c = acc.hi * t.lo, d = acc.hi * t.hi;
			cln::cl_RA mn = a, mx = a;
			mn = std::min(mn, std::min(b, std::min(c, d)));
			mx = std::max(mx, std::max(b, std::max(c, d)));
			acc = Interval(mn, mx);
		}
		out = acc;
		return true;
	}
	if (is_exactly_a<power>(e)) {
		const ex &base = e.op(0);
		const ex &expon = e.op(1);
		if (!is_exactly_a<numeric>(expon))
			return false;
		const numeric ne = ex_to<numeric>(expon);
		if (!ne.is_real() || !ne.is_rational())
			return false;
		const cln::cl_RA er = cln::the<cln::cl_RA>(ne.to_cl_N());
		const I p = cln::numerator(er);
		const I q = cln::denominator(er);
		if (q <= 0 || p == 0)
			return false;
		const int qInt = numeric(cln::cl_N(q)).to_int();

		Interval b;
		if (!EvalInterval(base, bits, b))
			return false;
		if (b.lo <= 0)	// 只在正底数上做，避开分支切割
			return false;

		cln::cl_RA rootLo, rootHi;
		NthRootBounds(b.lo, (unsigned)qInt, bits, rootLo, rootHi);
		cln::cl_RA hiExtra, loExtra;
		NthRootBounds(b.hi, (unsigned)qInt, bits, loExtra, hiExtra);

		if (p > 0) {
			const int pInt = numeric(cln::cl_N(p)).to_int();
			out = Interval(IPowR(rootLo, (unsigned)pInt), IPowR(hiExtra, (unsigned)pInt));
		} else {
			const int pInt = numeric(cln::cl_N(-p)).to_int();
			// p<0 时单调递减：lo = 1/hi^p, hi = 1/lo^p
			out = Interval(cln::cl_RA(1) / IPowR(hiExtra, (unsigned)pInt),
			               cln::cl_RA(1) / IPowR(rootLo, (unsigned)pInt));
		}
		return true;
	}
	return false;
}

/** 非二次根式/π 的判号：逐位加密，区间离开 0 即给出确定符号。 */
inline int SignByInterval(const ex &e, bool &known)
{
	known = false;
	static const int Bits[] = {64, 128, 256, 512, 1024};
	for (unsigned i = 0; i < sizeof(Bits) / sizeof(Bits[0]); ++i) {
		Interval v;
		if (!EvalInterval(e, Bits[i], v))
			return 0;
		if (v.lo > 0) { known = true; return 1; }
		if (v.hi < 0) { known = true; return -1; }
		if (v.lo == 0 && v.hi == 0) { known = true; return 0; }
	}
	return 0;
}

// ---------------------------------------------------------------- 对外

/** 精确判号：known=true 时可放心使用返回值。
 *  先走代数数（分数/根式的精确环），失败再走严格有理区间
 *  （任意有理次幂、π）。两条路都不用浮点、不用 epsilon。 */
inline int Sign(const ex &e, bool &known)
{
	known = false;
	Alg a;
	if (ToAlg(e, a)) {
		const int s = Sign(a, known);
		if (known)
			return s;
	}
	return SignByInterval(e, known);
}

inline int Compare(const ex &a, const ex &b, bool &known)
{
	known = false;
	return Sign(a - b, known);
}

/** 底数已是「正、整数、无平方因子」⇒ √(base) 已最简，
 *  power::eval 必须直接 hold()，否则 mul::eval 的 pow() 重组会无限递归。 */
inline bool SqrtCanonical(const numeric &n)
{
	if (!n.is_real() || !n.is_rational() || !n.is_positive() || !n.is_integer())
		return false;
	const cln::cl_RA r = cln::the<cln::cl_RA>(n.to_cl_N());
	const I p = cln::numerator(r);
	const I q = cln::denominator(r);
	I k = 1, s = 1;
	if (!Squarefree(p * q, k, s))
		return false;
	return (k == 1 && s == p);
}

/** 精确开方：(p/q)^(1/2) = (k/q)√s；不可表示时返回 false 并保持原样。 */
inline bool SqrtExact(const numeric &n, ex &out)
{
	Alg a;
	if (!RationalSqrt(n, a))
		return false;
	out = MakeEx(a);
	return true;
}

} // namespace gwsalg
} // namespace GiNaC

#endif // GINAC_GWSALG_H
