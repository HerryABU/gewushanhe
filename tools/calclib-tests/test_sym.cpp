#include "exact_math.h"
#include <iostream>
int main() {
    using namespace ExactMath;
    FSymNumber a = Fraction(1,3);
    FSymNumber sum = a + a + a;
    if (sum.ToString() != "1") { std::cerr << "FAIL 1/3*3: " << sum.ToString() << "\n"; return 1; }
    FSymNumber r2 = Sqrt(2);      // 1*sqrt(2)
    if ((r2*r2).ToString() != "2") { std::cerr << "FAIL sqrt2^2: " << (r2*r2).ToString() << "\n"; return 1; }
    if (Sign(sum) != 1) { std::cerr << "FAIL sign\n"; return 1; }
    std::cout << "ExactMath std-only OK: " << sum.ToString() << " / " << (r2*r2).ToString() << "\n";
    return 0;
}
