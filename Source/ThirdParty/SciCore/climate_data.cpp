// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "climate_data.h"
#include <sstream>

namespace
{
    std::string JStr(const std::string& T, const char* Key)
    {
        const std::string N = std::string("\"") + Key + "\"";
        size_t P = T.find(N); if (P == std::string::npos) return "";
        P = T.find('"', T.find(':', P + N.size())); if (P == std::string::npos) return "";
        const size_t Q = T.find('"', P + 1); if (Q == std::string::npos) return "";
        return T.substr(P + 1, Q - P - 1);
    }
    bool NextObj(const std::string& T, size_t& C, std::string& Out)
    {
        const size_t S = T.find('{', C); if (S == std::string::npos) return false;
        int D = 0;
        for (size_t i = S; i < T.size(); ++i)
        {
            if (T[i] == '{') ++D;
            else if (T[i] == '}' && --D == 0) { C = i + 1; Out = T.substr(S, i - S + 1); return true; }
        }
        return false;
    }
    template<typename F>
    bool ParseArray(const std::string& J, const char* Key, F Fill)
    {
        const size_t P = J.find(std::string("\"") + Key + "\"");
        if (P == std::string::npos) return false;
        size_t C = P; std::string O; int N = 0;
        while (NextObj(J, C, O)) { Fill(O); ++N; }
        return N > 0;
    }
}

std::string ClimateData::GuessKoppenCode(double Lat, double T, double Rain)
{
    const double AbsLat = std::abs(Lat);
    if (T < 0.0) return Rain < 250 ? "EF" : "ET";
    if (T < 10.0) return AbsLat > 55 ? "Dfc" : "ET";
    if (T >= 18.0)
    {
        if (Rain < 250) return "BWh";
        if (Rain < 500) return AbsLat < 30 ? "BSh" : "BSk";
        if (Rain < 1000) return "Aw";
        if (Rain < 2000) return "Am";
        return "Af";
    }
    if (Rain < 400) return AbsLat > 40 ? "BWk" : "BSk";
    if (T >= 22.0) return "Cfa";
    return AbsLat > 45 ? "Dfa" : "Cfb";
}

bool ClimateData::FindZone(const std::vector<FKoppenZone>& Z, const std::string& Code, FKoppenZone& Out)
{
    for (const auto& V : Z) if (V.Code == Code) { Out = V; return true; }
    return false;
}

std::vector<ClimateData::FOceanCurrent> ClimateData::CurrentsByType(
    const std::vector<FOceanCurrent>& C, const std::string& Type)
{
    std::vector<FOceanCurrent> Out;
    for (const auto& V : C) if (V.Type == Type) Out.push_back(V);
    return Out;
}

bool ClimateData::FindMonsoon(const std::vector<FMonsoon>& M, const std::string& Region, FMonsoon& Out)
{
    for (const auto& V : M)
        if (!V.Region.empty() && Region.find(V.Region) != std::string::npos) { Out = V; return true; }
    return false;
}

bool ClimateData::ParseKoppen(const std::string& J, std::vector<FKoppenZone>& Out, std::string& Err)
{
    Out.clear();
    if (!ParseArray(J, "zones", [&](const std::string& O) {
        FKoppenZone Z; Z.Code=JStr(O,"code"); Z.Name=JStr(O,"name");
        Z.Criteria=JStr(O,"criteria"); Z.Regions=JStr(O,"regions");
        if (!Z.Code.empty()) Out.push_back(Z);
    })) { Err = "no zones"; return false; }
    Err.clear(); return true;
}

bool ClimateData::ParseCurrents(const std::string& J, std::vector<FOceanCurrent>& Out, std::string& Err)
{
    Out.clear();
    if (!ParseArray(J, "currents", [&](const std::string& O) {
        FOceanCurrent C; C.Name=JStr(O,"name"); C.Type=JStr(O,"type");
        C.Path=JStr(O,"path"); C.Effect=JStr(O,"effect");
        if (!C.Name.empty()) Out.push_back(C);
    })) { Err = "no currents"; return false; }
    Err.clear(); return true;
}

bool ClimateData::ParseMonsoons(const std::string& J, std::vector<FMonsoon>& Out, std::string& Err)
{
    Out.clear();
    if (!ParseArray(J, "regions", [&](const std::string& O) {
        FMonsoon M; M.Region=JStr(O,"region"); M.Summer=JStr(O,"summer");
        M.Winter=JStr(O,"winter"); M.Effect=JStr(O,"effect");
        if (!M.Region.empty()) Out.push_back(M);
    })) { Err = "no monsoons"; return false; }
    Err.clear(); return true;
}
