// Standalone test for SciCore/terrain.h (no UE).
#include "terrain.h"
#include <iostream>
int main() {
    double d = Terrain::HorizonDistanceM(10.0, 0.0);
    if (d < 11000 || d > 12000) { std::cerr << "FAIL horizon " << d << "\n"; return 1; }
    double drop = Terrain::CurvatureDropM(10000.0, 0.0);
    if (drop < 7.0 || drop > 9.0) { std::cerr << "FAIL curvature " << drop << "\n"; return 1; }
    Vec3 p = Terrain::GeodeticToEcef(0,0,0);
    if (std::abs(p.X - 6378137.0) > 1.0 || std::abs(p.Z) > 1e-6)
    { std::cerr << "FAIL ECEF " << p.X << "," << p.Z << "\n"; return 1; }
    Vec3 enu = Terrain::ToLocalEnu(0.001,0.001,0, 0,0,0);
    if (enu.X < 100 || enu.Y < 100 || std::abs(enu.Z) > 50)
    { std::cerr << "FAIL ENU " << enu.X << "," << enu.Y << "," << enu.Z << "\n"; return 1; }
    std::cout << "Terrain OK: horizon=" << (int)d << "m drop=" << (int)drop
              << "m ENU=(" << (int)enu.X << "," << (int)enu.Y << ")\n";
    return 0;
}
