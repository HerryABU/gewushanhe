/** 格物山禾 · 修正版 GiNaC 符号库的多组准确性验证。
 *  只通过顶层 API gwssymbolicapi.h 调用。
 *  每组：期望值来自手算/已知常数位，不用库自身的结果当期望。
 */
#include <iostream>
#include <iomanip>
#include <string>
#include <stdexcept>
#include <ginac/ginac.h>
#include "gwssymbolicapi.h"

using namespace GwsGiNaC;
using GiNaC::ex;
using GiNaC::numeric;
using GiNaC::symbol;

static int Passed = 0;
static int Failed = 0;

static void Check(const std::string &group, const std::string &label, bool got, bool expected)
{
	const bool ok = (got == expected);
	if (ok) ++Passed; else ++Failed;
	std::cout << (ok ? "  PASS " : "  FAIL ") << std::setw(22) << group << " | "
	          << std::setw(40) << label << " | got=" << got << " expected=" << expected << "\n";
}

static void CheckSign(const std::string &group, const std::string &label, const ex &e, int expected)
{
	int s = 0;
	const bool known = TrySign(e, s);
	if (!known) {
		++Failed;
		std::cout << "  FAIL " << std::setw(22) << group << " | "
		          << std::setw(40) << label << " | known=false (未判出)\n";
		return;
	}
	Check(group, label, s, expected);
}

static void CheckEqual(const std::string &group, const std::string &label, const ex &a, const ex &b, bool expected = true)
{
	Check(group, label, (a == b), expected);
}

static void Show(const std::string &label, const ex &e)
{
	std::cout << "  " << std::setw(30) << label << " = " << e
	          << "   [evalf: " << GiNaC::evalf(e) << "]\n";
}

int main()
{
	const ex r2 = Sqrt(ex(2)), r3 = Sqrt(ex(3)), r5 = Sqrt(ex(5));
	const ex c2 = Pow(ex(2), numeric(1,3));	// ∛2
	const ex c4 = Pow(ex(4), numeric(1,3));	// ∛4
	const ex pi = Pi(), ee = E();

	std::cout << "=== A. 根式规范化与恒等式 ===\n";
	CheckEqual("A 恒等式", "sqrt(8) == 2*sqrt(2)", Sqrt(ex(8)), 2*r2);
	CheckEqual("A 恒等式", "sqrt(12) == 2*sqrt(3)", Sqrt(ex(12)), 2*r3);
	CheckEqual("A 恒等式", "sqrt(2)*sqrt(3) == sqrt(6)", r2*r3, Sqrt(ex(6)));
	CheckEqual("A 恒等式", "2^(3/2) == 2*sqrt(2)", Pow(ex(2), numeric(3,2)), 2*r2);
	CheckEqual("A 恒等式", "8^(1/3) == 2", Pow(ex(8), numeric(1,3)), ex(2));
	CheckEqual("A 恒等式", "27^(2/3) == 9", Pow(ex(27), numeric(2,3)), ex(9));
	CheckEqual("A 恒等式", "cbrt(2)*cbrt(4) == 2", c2*c4, ex(2));
	CheckEqual("A 恒等式", "(sqrt2+sqrt3)^2 == 5+2sqrt6", (r2+r3)*(r2+r3), 5+2*Sqrt(ex(6)));
	CheckEqual("A 恒等式", "(sqrt2-1)(sqrt2+1) == 1", (r2-1)*(r2+1), ex(1));
	CheckEqual("A 恒等式", "(1+sqrt2)(1-sqrt2) == -1", (1+r2)*(1-r2), ex(-1));
	CheckEqual("A 恒等式", "(1/(1+sqrt2))(1+sqrt2) == 1", (1/(1+r2))*(1+r2), ex(1));
	CheckEqual("A 恒等式", "(1/3)*3 == 1", (numeric(1,3))*3, ex(1));

	std::cout << "=== B. 根式/n 次根的精确判号（期望来自已知小数位） ===\n";
	CheckSign("B 判号", "sqrt2 - 7/5  (>0)", r2 - numeric(7,5),  1);
	CheckSign("B 判号", "sqrt2 - 3/2  (<0)", r2 - numeric(3,2), -1);
	CheckSign("B 判号", "sqrt3 - 17/10 (>0)", r3 - numeric(17,10), 1);
	CheckSign("B 判号", "sqrt5 - 9/4   (<0)", r5 - numeric(9,4), -1);
	CheckSign("B 判号", "cbrt2 - 5/4  (>0)", c2 - numeric(5,4),  1);
	CheckSign("B 判号", "cbrt2 - 126/100 (<0)", c2 - numeric(126,100), -1);
	CheckSign("B 判号", "sqrt2+sqrt3 - 31/10 (>0)", r2+r3-numeric(31,10), 1);
	CheckSign("B 判号", "(1+sqrt2)^(1/3) - 4/3 (>0)", Pow(1+r2, numeric(1,3))-numeric(4,3), 1);
	CheckSign("B 判号", "sqrt(1/2) - 7/10 (>0)", Sqrt(numeric(1,2))-numeric(7,10), 1);

	std::cout << "=== C. π/e 与组合的精确判号 ===\n";
	CheckSign("C 常数", "pi - 3.14          (>0)", pi - numeric(314,100), 1);
	CheckSign("C 常数", "22/7 - pi          (>0)", numeric(22,7) - pi, 1);
	CheckSign("C 常数", "pi - 355/113       (<0)", pi - numeric(355,113), -1);
	CheckSign("C 常数", "pi^2 - 10          (<0)", pi*pi - 10, -1);
	CheckSign("C 常数", "e - 11/4           (<0)", ee - numeric(11,4), -1);
	CheckSign("C 常数", "e - 8/3            (>0)", ee - numeric(8,3), 1);
	CheckSign("C 常数", "e^2 - 8            (<0)", ee*ee - 8, -1);
	CheckSign("C 常数", "pi + e - 6         (<0)", pi + ee - 6, -1);
	CheckSign("C 常数", "pi - sqrt2         (>0)", pi - r2, 1);

	std::cout << "=== D. 高精度常数位（区间加密到 128/256 bit；必须用 p/q 字符串，小数字符串会变 cl_F） ===\n";
	// π = 3.14159265358979323846264338327950288419716939937510...
	CheckSign("D 高精度", "pi - 3.1415926535897932384626433832795 (>0)",
	          pi - numeric("31415926535897932384626433832795/10000000000000000000000000000000"), 1);
	CheckSign("D 高精度", "pi - 3.1415926535897932384626433832796 (<0)",
	          pi - numeric("31415926535897932384626433832796/10000000000000000000000000000000"), -1);
	// e = 2.71828182845904523536028747135266249775724709369995...
	CheckSign("D 高精度", "e - 2.718281828459045235360287471352 (>0)",
	          ee - numeric("2718281828459045235360287471352/1000000000000000000000000000000"), 1);
	CheckSign("D 高精度", "e - 2.718281828459045235360287471353 (<0)",
	          ee - numeric("2718281828459045235360287471353/1000000000000000000000000000000"), -1);

	std::cout << "=== E. i 与复数幂 ===\n";
	CheckEqual("E 复数", "i^2 == -1", Pow(IUnit(), 2), ex(-1));
	CheckEqual("E 复数", "i^4 == 1", Pow(IUnit(), 4), ex(1));
	CheckEqual("E 复数", "(1+i)^2 == 2i", Pow(1+IUnit(), 2), 2*IUnit());
	CheckEqual("E 复数", "(1+i)/(1-i) == i", (1+IUnit())/(1-IUnit()), IUnit());
	CheckEqual("E 复数", "exp(i*pi)+1 == 0", GiNaC::exp(IUnit()*pi)+1, ex(0));
	CheckEqual("E 复数", "i^i == exp(-pi/2)", PowI(IUnit()), GiNaC::exp(-pi/2));
	CheckEqual("E 复数", "sqrt(i)^2 == i", Pow(Sqrt(IUnit()), 2), IUnit());
	CheckSign("E 复数", "i^i - 1/5 (>0)", PowI(IUnit()) - numeric(1,5), 1);
	CheckSign("E 复数", "i^i - 1/4 (<0)", PowI(IUnit()) - numeric(1,4), -1);

	std::cout << "=== F. 失败要响：符号/严格模式 ===\n";
	{
		symbol x("x");
		int s = 0;
		const bool known = TrySign(x - 1, s);
		Check("F 失败语义", "symbol x: known=false", known, false);
	}
	EnableStrict(true);
	bool threwSqrt = false, threwPow = false;
	try { (void)GiNaC::sqrt(numeric(1,2)); } catch (const std::exception &) { threwSqrt = true; }
	try { (void)GiNaC::pow(GiNaC::I, GiNaC::I); } catch (const std::exception &) { threwPow = true; }
	Check("F 失败语义", "strict sqrt(numeric) throws", threwSqrt, true);
	Check("F 失败语义", "strict pow(I,I) throws", threwPow, true);
	CheckEqual("F 失败语义", "顶层 PowI 仍精确", PowI(IUnit()), GiNaC::exp(-pi/2));
	EnableStrict(false);

	std::cout << "=== G. 输出形式（精确式 + evalf） ===\n";
	Show("sqrt(8)", Sqrt(ex(8)));
	Show("sqrt(1/2)", Sqrt(numeric(1,2)));
	Show("cbrt(2)", c2);
	Show("(sqrt2+sqrt3)^2-5", (r2+r3)*(r2+r3)-5);
	Show("pi", pi);
	Show("e", ee);
	Show("i^i", PowI(IUnit()));
	Show("22/7 - pi", numeric(22,7) - pi);

	std::cout << "\n总计: PASS=" << Passed << " FAIL=" << Failed << "\n";
	return Failed == 0 ? 0 : 1;
}
