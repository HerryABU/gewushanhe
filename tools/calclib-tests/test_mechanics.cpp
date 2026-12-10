#include "mechanics.h"
#include "exact_math.h"
#include <iostream>
#include <cmath>
int main() {
    double T = Mechanics::PendulumPeriodSeconds(1.0, 9.80665);
    if (std::abs(T - 2.00607) > 0.001) { std::cerr << "FAIL pendulum " << T << "\n"; return 1; }
    double S = Mechanics::FreeFallDistanceM(2.0, 9.80665);
    if (std::abs(S - 19.6133) > 0.001) { std::cerr << "FAIL freefall " << S << "\n"; return 1; }
    std::cout << "Mechanics std-only OK: T=" << T << " S=" << S << "\n";
    return 0;
}
