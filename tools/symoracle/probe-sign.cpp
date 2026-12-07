// 第三探针：用"精确形式"构造（ex 重载），验 1) 恒等式 2) 判号/序比较
#include <iostream>
#include <ginac/ginac.h>
using namespace GiNaC;
using namespace std;

int main()
{
	const ex R2 = sqrt(ex(2));
	const ex R3 = sqrt(ex(3));
	const ex R8 = sqrt(ex(8));

	cout << "==== 1) 精确化简/回代 ====\n";
	cout << "sqrt(8)              = " << R8 << "\n";
	cout << "sqrt(2)*sqrt(2)      = " << R2 * R2 << "\n";
	cout << "sqrt(2)*sqrt(3)      = " << R2 * R3 << "\n";
	cout << "(1+sqrt2)*(1-sqrt2)  = " << (1 + R2) * (1 - R2) << "\n";
	cout << "expand 同式          = " << expand((1 + R2) * (1 - R2)) << "\n";
	cout << "(sqrt2+sqrt3)^2      = " << expand(pow(R2 + R3, 2)) << "\n";
	cout << "1/(1+sqrt2)          = " << (1 / (1 + R2)) << "\n";
	cout << "1/(sqrt2+sqrt3)      = " << (1 / (R2 + R3)) << "\n";
	cout << "normal(1/(1+sqrt2))  = " << normal(1 / (1 + R2)) << "\n";

	cout << "\n==== 2) 判号（这是本项目硬要求）====\n";
	const ex D1 = R2 - numeric(7, 5);          // +0.0142
	const ex D2 = numeric(3, 2) - R2;          // +0.0858
	const ex D3 = R3 - numeric(7, 4);          // +0.0179
	const ex D4 = numeric(5, 3) - R2;          // +0.2525
	cout << "csgn(sqrt2 - 7/5)     = " << csgn(D1) << "\n";
	cout << "csgn(3/2 - sqrt2)     = " << csgn(D2) << "\n";
	cout << "csgn(sqrt3 - 7/4)     = " << csgn(D3) << "\n";
	cout << "csgn(5/3 - sqrt2)     = " << csgn(D4) << "\n";
	cout << "csgn(1 - sqrt2)       = " << csgn(1 - R2) << "\n";

	cout << "\n-- 关系运算符能不能直接判？ --\n";
	cout << "sqrt(2) < 3/2  -> " << (R2 < numeric(3, 2) ? "true" : "false") << "\n";
	cout << "sqrt(2) > 7/5  -> " << (R2 > numeric(7, 5) ? "true" : "false") << "\n";
	return 0;
}
