#include <iostream>
#include <ginac/ginac.h>
using namespace GiNaC;
using namespace std;
int main()
{
    ex c2 = pow(ex(2), numeric(1,3));
    ex c4 = pow(ex(4), numeric(1,3));
    cout << "csgn(2^(1/3)-5/4)        = " << csgn(c2-numeric(5,4)) << "\n";
    cout << "csgn(2^(1/3)-126/100)    = " << csgn(c2-numeric(126,100)) << "\n";
    cout << "2^(1/3) < 126/100        = " << ((c2<numeric(126,100))?1:0) << "\n";
    cout << "Pi^2 < 10                = " << ((Pi*Pi<10)?1:0) << "\n";
    cout << "csgn(Pi^2-10)            = " << csgn(Pi*Pi-10) << "\n";
    cout << "csgn(355/113-Pi)         = " << csgn(numeric(355,113)-Pi) << "\n";
    cout << "csgn(Pi-sqrt2)           = " << csgn(Pi-sqrt(ex(2))) << "\n";
    cout << "csgn((1+sqrt2)^(1/3)-4/3)= " << csgn(pow(1+sqrt(ex(2)), numeric(1,3))-numeric(4,3)) << "\n";
    cout << "csgn(2^(1/3)*4^(1/3)-2)  = " << csgn(c2*c4-2) << "\n";
    cout << "csgn(2^(1/2)*3^(1/2)-sqrt6)= " << csgn(sqrt(ex(2))*sqrt(ex(3))-sqrt(ex(6))) << "\n";
    return 0;
}
