// 第二探针：√2 到底被存成"符号"还是"浮点数"？
#include <iostream>
#include <ginac/ginac.h>
using namespace GiNaC;
using namespace std;

static void Probe(const char* Tag, const ex& E)
{
	cout << Tag << "\n    print = " << E
		<< "   | is power : " << (is_a<power>(E) ? "yes" : "no")
		<< "   | is numeric: " << (is_a<numeric>(E) ? "yes" : "no")
		<< "\n";
}

int main()
{
	cout << "Digits = " << Digits << "\n\n";

	// 三种"根号"构造方式，看哪一种真能留下符号形式
	Probe("A) sqrt(numeric(2))", sqrt(numeric(2)));
	Probe("B) pow(ex(2), numeric(1,2))", pow(ex(2), numeric(1, 2)));
	Probe("C) sqrt(ex(2))", sqrt(ex(2)));
	Probe("D) sqrt(ex(symbol x))", sqrt(ex(symbol("x"))));
	Probe("E) pow(ex(2), ex(numeric(1,2)))", pow(ex(2), ex(numeric(1, 2))));

	cout << "\n-- 改 Digits 看 sqrt(2) 是否跟着变（跟着变=它是浮点存储） --\n";
	Digits = 20; cout << "Digits=20: sqrt(2) = " << sqrt(numeric(2)) << "\n";
	Digits = 50; cout << "Digits=50: sqrt(2) = " << sqrt(numeric(2)) << "\n";
	Digits = 20;

	cout << "\n-- 回代验证：sqrt2*sqrt2 == 2 ？ --\n";
	const ex R2 = pow(ex(2), numeric(1, 2));
	cout << "R2*R2        = " << R2 * R2 << "\n";
	cout << "R2*R2 - 2    = " << R2 * R2 - 2 << "\n";
	cout << "is zero?     = " << ((R2 * R2 - 2).is_zero() ? "true" : "false") << "\n";

	cout << "\n-- csgn 对 22/7 - Pi（0.00126 的差） --\n";
	cout << "csgn(22/7-Pi) = " << csgn(numeric(22, 7) - Pi) << "\n";
	cout << "evalf(22/7-Pi) = " << evalf(numeric(22, 7) - Pi) << "\n";
	return 0;
}
