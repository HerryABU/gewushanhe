#include <iostream>
#include <stdexcept>
#include <ginac/ginac.h>
using namespace GiNaC;
using namespace std;
int main()
{
    ex r2 = sqrt(ex(2)), r3 = sqrt(ex(3)), r8 = sqrt(ex(8));
    cout << "sqrt(8)                    = " << r8 << "\n";
    cout << "sqrt(8)-2*sqrt(2)          = " << (r8-2*r2) << "\n";
    cout << "sqrt(8)==2*sqrt(2)         = " << ((r8==2*r2)?1:0) << "\n";
    cout << "sqrt(ex(1)/2)              = " << sqrt(ex(1)/2) << "\n";
    cout << "sqrt(2)*sqrt(3)            = " << r2*r3 << "\n";
    cout << "csgn(sqrt2-7/5)            = " << csgn(r2-numeric(7,5)) << "\n";
    cout << "csgn(sqrt2-3/2)            = " << csgn(r2-numeric(3,2)) << "\n";
    cout << "csgn(1+sqrt2+sqrt3)        = " << csgn(1+r2+r3) << "\n";
    cout << "csgn(22/7-Pi)              = " << csgn(numeric(22,7)-Pi) << "\n";
    cout << "sqrt2 < 3/2                = " << ((r2<numeric(3,2))?1:0) << "\n";
    cout << "sqrt2 > 7/5                = " << ((r2>numeric(7,5))?1:0) << "\n";
    cout << "sqrt2 == 7/5               = " << ((r2==numeric(7,5))?1:0) << "\n";
    cout << "(sqrt2+sqrt3)^2 == 5+2sqrt6 = " << (((r2+r3)*(r2+r3)==5+2*sqrt(ex(6)))?1:0) << "\n";
    cout << "(1/(1+sqrt2))*(1+sqrt2)==1 = " << (((1/(1+r2))*(1+r2)==1)?1:0) << "\n";
    cout << "1/(1+sqrt2)                = " << 1/(1+r2) << "\n";
    try { cout << "sqrt(numeric(1/2))         = " << sqrt(numeric(1,2)) << "\n"; }
    catch (const std::exception &e) { cout << "sqrt(numeric(1/2))         = THROW: " << e.what() << "\n"; }
    return 0;
}
