#include <iostream>
#include <ginac/ginac.h>
using namespace GiNaC;
using namespace std;
int main()
{
    cout << "pow(ex(I),ex(I))            = " << pow(ex(I),ex(I)) << "\n";
    cout << "I^I == exp(-Pi/2)   = " << ((pow(ex(I),ex(I))==exp(-Pi/2))?1:0) << "\n";
    cout << "sqrt(I)             = " << pow(ex(I),numeric(1,2)) << "\n";
    cout << "sqrt(I)^2 == I      = " << ((pow(pow(ex(I),numeric(1,2)),2)==I)?1:0) << "\n";
    cout << "csgn(exp(1)-11/4)   = " << csgn(exp(ex(1))-numeric(11,4)) << "\n";
    cout << "exp(1) < 11/4       = " << ((exp(ex(1))<numeric(11,4))?1:0) << "\n";
    cout << "exp(1) > 8/3        = " << ((exp(ex(1))>numeric(8,3))?1:0) << "\n";
    cout << "csgn(I^I-1/5)       = " << csgn(pow(ex(I),ex(I))-numeric(1,5)) << "\n";
    cout << "csgn(I^I-1/4)       = " << csgn(pow(ex(I),ex(I))-numeric(1,4)) << "\n";
    cout << "csgn(exp(-Pi/2))    = " << csgn(exp(-Pi/2)) << "\n";
    cout << "exp(I*Pi)+1 == 0    = " << ((exp(I*Pi)+1==0)?1:0) << "\n";
    return 0;
}
