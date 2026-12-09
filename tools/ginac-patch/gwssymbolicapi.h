/** @file gwssymbolicapi.h
 *
 *  格物山禾 — 修正版 GiNaC 符号数学库的**顶层 API**。
 *
 *  其他源文件只 include 本头文件，不要用 gwsalg.h（内部实现），
 *  也不要直接调用 GiNaC 的 sqrt(numeric)/pow(numeric,numeric)——那两个重载会静默给浮点。
 *
 *  许可证声明：
 *    本文件及 gwsalg.h 中的格物山禾新增/修改代码采用 AGPL-3.0-or-later。
 *    其派生自 GiNaC 1.8.10（Copyright (C) 1999-2026 Johannes Gutenberg University
 *    Mainz, Germany），上游为 GPL-2.0-or-later；CLN 1.3.7 同为 GPL-2.0-or-later；
 *    GMP 为 LGPL-3.0-or-later。GPL-2.0-or-later 可选择 GPL-3.0，再依
 *    GPLv3 §13 / AGPLv3 §13 与 AGPL-3.0 合并为单一作品。
 *    上游版权与许可证原文保留在 tools/ginac-patch/NOTICE.md。
 */

#ifndef GWS_GINAC_SYMBOLIC_API_H
#define GWS_GINAC_SYMBOLIC_API_H

#include <ginac/ginac.h>
#include "gwsalg.h"

namespace GwsGiNaC {

using GiNaC::ex;

/** 符号常量：π、虚数单位、e（e 保持 exp(1) 形式，不展开成小数）。 */
inline ex Pi()   { return GiNaC::Pi; }
inline ex IUnit(){ return GiNaC::I; }
inline ex E()    { return GiNaC::exp(ex(1)); }

/** 精确判号。known=false 表示判不出来（绝不会猜），此时不要使用返回值。 */
inline int Sign(const ex &e, bool &known)
{
	return GiNaC::gwsalg::Sign(e, known);
}

inline bool TrySign(const ex &e, int &outSign)
{
	bool known = false;
	outSign = Sign(e, known);
	return known;
}

inline int Compare(const ex &a, const ex &b, bool &known)
{
	return GiNaC::gwsalg::Compare(a, b, known);
}

inline bool IsZero(const ex &e)
{
	bool known = false;
	return Sign(e, known) == 0 && known;
}
inline bool IsPositive(const ex &e)
{
	bool known = false;
	return Sign(e, known) > 0 && known;
}
inline bool IsNegative(const ex &e)
{
	bool known = false;
	return Sign(e, known) < 0 && known;
}

/** 精确开方：√(p/q) = (k/q)√s；无法有理根式表示时保持 power 符号形式。 */
inline ex Sqrt(const ex &x)
{
	if (GiNaC::is_exactly_a<GiNaC::numeric>(x)) {
		ex out;
		if (GiNaC::gwsalg::SqrtExact(GiNaC::ex_to<GiNaC::numeric>(x), out))
			return out;
	}
	return GiNaC::sqrt(x);	// ex 路径，由 power::eval 的精确规则处理
}

/** 符号幂：强制走 power::eval 的精确路径，避开 numeric::power 的静默浮点。 */
inline ex Pow(const ex &basis, const ex &exponent)
{
	return GiNaC::pow(basis, exponent);
}

/** 虚数单位的幂：I^I、sqrt(I) 等，调用方不必自己 ex() 转换。 */
inline ex PowI(const ex &exponent)
{
	return Pow(IUnit(), exponent);
}

/** 严格模式：sqrt(numeric)/pow(numeric,numeric) 遇到会静默浮点化的输入直接抛错。
 *  默认关闭以兼容 GiNaC 内部数值例程；格物山禾进程启动时调用 EnableStrict(true)。 */
inline void EnableStrict(bool on)
{
	GiNaC::gws_set_strict_sqrt(on);
	GiNaC::gws_set_strict_pow(on);
}

} // namespace GwsGiNaC

#endif // GWS_GINAC_SYMBOLIC_API_H
