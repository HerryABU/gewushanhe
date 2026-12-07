// GiNaC 精确形式 / 判号能力探针
// 目的：回答三个问题
//   1) 分数、根号、Pi 是否真的保持精确形式（不偷偷变浮点）
//   2) 能不能对含根号的表达式做**精确判号**（√2 vs 7/5），还是只能 evalf
//   3) 精确恒等式能否自动化简（(1+√2)(1-√2) = -1）
#include <iostream>
#include <iomanip>
#include <ginac/ginac.h>

using namespace GiNaC;
using namespace std;

static void Line(const char* Tag, const ex& E)
{
	cout << left << setw(34) << Tag << " => " << E << "\n";
}

int main()
{
	cout << "==== 1) 精确形式是否保留 ====\n";

	// 1) 精确形式保留
	const ex Third = numeric(1, 3);
	const ex Root2 = sqrt(numeric(2));
	const ex Root8 = sqrt(numeric(8));
	Line("1/3", Third);
	Line("sqrt(2)", Root2);
	Line("sqrt(8)", Root8);
	Line("1/3 + 1/6", Third + numeric(1, 6));
	Line("sqrt(2) + 1", Root2 + 1);
	Line("sqrt(2) * sqrt(3)", Root2 * sqrt(numeric(3)));
	Line("sqrt(2) * sqrt(2)", Root2 * Root2);
	Line("(1+sqrt2)*(1-sqrt2)", (1 + Root2) * (1 - Root2));
	Line("(sqrt2+sqrt3)^2", pow(Root2 + sqrt(numeric(3)), 2));
	Line("1/(1+sqrt(2))", pow(1 + Root2, -1));
	Line("1/(sqrt2+sqrt3)", pow(Root2 + sqrt(numeric(3)), -1));

	// π 与三角函数
	Line("Pi", Pi);
	Line("2*Pi", 2 * Pi);
	Line("Pi/2", Pi / 2);
	Line("sin(Pi/6)", sin(Pi / 6));
	Line("cos(Pi/3)", cos(Pi / 3));
	Line("exp(0)", exp(ex(0)));

	// 2) 判号：这是本项目真正的硬要求
	const ex Diff = Root2 - numeric(7, 5);        // √2 = 1.41421356 vs 1.4
	const ex Diff2 = numeric(3, 2) - Root2;       // 1.5 vs √2
	const ex PiDiff = numeric(22, 7) - Pi;        // 22/7 - π = 0.001264...
	Line("sign(sqrt2 - 7/5)", csgn(Diff));
	Line("sign(3/2 - sqrt2)", csgn(Diff2));
	Line("sign(22/7 - Pi)", csgn(PiDiff));
	Line("sign(1 - 2)", csgn(ex(1) - 2));

	// 3) 精确恒等比较：GiNaC 给出的相等判定是否靠 expand
	Line("(1+sqrt2)*(1-sqrt2) == -1 ?", (1 + Root2) * (1 - Root2) - (-1));
	Line("expand 后", expand((1 + Root2) * (1 - Root2)));

	// 4) 数值出口（仅在显式要求时）
	cout << "\n-- 显式 evalf 才出小数 --\n";
	Digits = 30;
	cout << "evalf(sqrt(2))  = " << evalf(Root2) << "\n";
	cout << "evalf(Pi)       = " << evalf(Pi) << "\n";
	Digits = 10;
	cout << "evalf(1/3)      = " << evalf(Third) << "\n";
	return 0;
}
