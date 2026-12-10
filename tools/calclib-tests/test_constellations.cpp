// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later
// Standalone test for SciCore/constellations.h (no UE).
#include "constellations.h"
#include <fstream>
#include <sstream>
#include <iostream>

int main(int argc, char** argv)
{
    if (argc < 2) { std::cerr << "usage: test_constellations <json>\n"; return 2; }
    std::ifstream F(argv[1]);
    if (!F) { std::cerr << "cannot open json\n"; return 2; }
    std::ostringstream SS; SS << F.rdbuf();
    std::string Err;
    std::vector<Constellations::FBrightStar> Stars;
    if (!Constellations::ParseJson(SS.str(), Stars, Err)) { std::cerr << "parse: " << Err << "\n"; return 1; }
    if (Stars.size() != 88) { std::cerr << "expected 88, got " << Stars.size() << "\n"; return 1; }
    Constellations::FBrightStar S;
    if (!Constellations::FindByAbbr(Stars, "Ori", S) || S.StarName != "Rigel")
    { std::cerr << "FAIL Orion\n"; return 1; }
    if (!Constellations::FindByChineseName(Stars, "大熊座", S) || S.Abbr != "UMa")
    { std::cerr << "FAIL Ursa\n"; return 1; }
    auto Bright = Constellations::BrightestFirst(Stars, 1.0);
    if (Bright.empty() || Bright[0].StarName != "Sirius")
    { std::cerr << "FAIL brightest\n"; return 1; }
    double Ra=0, Dec=0; Constellations::GalacticCenter(Ra, Dec);
    if (Ra < 17.7 || Ra > 17.8 || Dec > -28.9 || Dec < -29.1)
    { std::cerr << "FAIL galactic center\n"; return 1; }
    std::cout << "Constellations OK: " << Stars.size() << " stars, brightest=" << Bright[0].StarName << "\n";
    return 0;
}
