#include <iostream>
#include <ginac/ginac.h>
using namespace GiNaC;
using namespace std;
int main()
{
    cout << "8^(1/3)      = " << pow(ex(8), numeric(1,3)) << "\n";
    cout << "2^(1/3)      = " << pow(ex(2), numeric(1,3)) << "\n";
    cout << "4^(3/2)      = " << pow(ex(4), numeric(3,2)) << "\n";
    cout << "2^(3/2)      = " << pow(ex(2), numeric(3,2)) << "\n";
    cout << "2^(2/3)      = " << pow(ex(2), numeric(2,3)) << "\n";
    cout << "(1/8)^(1/3)  = " << pow(ex(1)/8, numeric(1,3)) << "\n";
    cout << "27^(2/3)     = " << pow(ex(27), numeric(2,3)) << "\n";
    cout << "csgn(2^(1/3)-5/4) = " << csgn(pow(ex(2),numeric(1,3))-numeric(5,4)) << "\n";
    cout << "2^(1/3)<5/4  = " << ((pow(ex(2),numeric(1,3))<numeric(5,4))?1:0) << "\n";
    cout << "8^(1/3)==2   = " << ((pow(ex(8),numeric(1,3))==2)?1:0) << "\n";
    return 0;
}
