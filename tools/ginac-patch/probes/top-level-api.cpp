#include <iostream>
#include "gwssymbolicapi.h"
using namespace GwsGiNaC;
int main()
{
    int t = 0; bool ok = TrySign(Sqrt(GiNaC::ex(2)) - GiNaC::numeric(7,5), t);
    std::cout << "Sign(sqrt2-7/5) = " << t << " known=" << ok << "\n";
    bool k = false;
    int s = Sign(Pow(E(), GiNaC::ex(1)) - GiNaC::numeric(11,4), k);
    std::cout << "Sign(e-11/4)    = " << s << " known=" << k << "\n";
    std::cout << "I^I             = " << PowI(IUnit()) << "\n";
    std::cout << "sqrt(I)^2==I    = " << ((Pow(Sqrt(IUnit()),2)==IUnit())?1:0) << "\n";
    std::cout << "IsZero(sqrt8-2sqrt2) = " << IsZero(Sqrt(GiNaC::ex(8)) - 2*Sqrt(GiNaC::ex(2))) << "\n";
    std::cout << "Compare(pi,22/7)= " << Compare(Pi(), GiNaC::numeric(22,7), k) << " known=" << k << "\n";
    return 0;
}
