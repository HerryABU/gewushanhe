// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "encyclopedia.h"
#include <algorithm>

namespace
{
    std::string JStr(const std::string& T, const char* K)
    {
        const std::string N = std::string("\"") + K + "\"";
        size_t P = T.find(N); if (P == std::string::npos) return "";
        P = T.find('"', T.find(':', P + N.size())); if (P == std::string::npos) return "";
        const size_t Q = T.find('"', P + 1); if (Q == std::string::npos) return "";
        return T.substr(P + 1, Q - P - 1);
    }
    bool NextObj(const std::string& T, size_t& C, std::string& O)
    {
        const size_t S = T.find('{', C); if (S == std::string::npos) return false;
        int D = 0;
        for (size_t i = S; i < T.size(); ++i)
        {
            if (T[i] == '{') ++D;
            else if (T[i] == '}' && --D == 0) { C = i + 1; O = T.substr(S, i - S + 1); return true; }
        }
        return false;
    }
    std::vector<std::string> JStrArray(const std::string& T, const char* Key)
    {
        std::vector<std::string> Out;
        const size_t P = T.find(std::string("\"") + Key + "\"");
        if (P == std::string::npos) return Out;
        const size_t B = T.find('[', P); if (B == std::string::npos) return Out;
        const size_t E = T.find(']', B); if (E == std::string::npos) return Out;
        std::string S = T.substr(B + 1, E - B - 1);
        size_t C = 0;
        while (true)
        {
            const size_t Q = S.find('"', C); if (Q == std::string::npos) break;
            const size_t R = S.find('"', Q + 1); if (R == std::string::npos) break;
            Out.push_back(S.substr(Q + 1, R - Q - 1)); C = R + 1;
        }
        return Out;
    }
}
bool Encyclopedia::FindEntry(const std::vector<FEntry>& Es, const std::string& Id, FEntry& Out)
{
    for (const auto& E : Es) if (E.Id == Id) { Out = E; return true; }
    return false;
}
std::vector<Encyclopedia::FEntry> Encyclopedia::ByKoppen(const std::vector<FEntry>& Es, const std::string& Zone)
{
    std::vector<FEntry> Out;
    for (const auto& E : Es)
        if (std::find(E.KoppenZones.begin(), E.KoppenZones.end(), Zone) != E.KoppenZones.end()) Out.push_back(E);
    return Out;
}
std::vector<Encyclopedia::FEntry> Encyclopedia::ByExperiment(const std::vector<FEntry>& Es, const std::string& Id)
{
    std::vector<FEntry> Out;
    for (const auto& E : Es)
        if (std::find(E.ExperimentRefs.begin(), E.ExperimentRefs.end(), Id) != E.ExperimentRefs.end()) Out.push_back(E);
    return Out;
}
bool Encyclopedia::ValidateEntry(const FEntry& E, std::string& Err)
{
    if (E.Id.empty() || E.NameZh.empty()) { Err = "id/name required"; return false; }
    if (E.Distribution.empty()) { Err = "distribution required"; return false; }
    if (E.KoppenZones.empty()) { Err = "koppen zones required"; return false; }
    if (!E.bReviewed) { Err = "entry not reviewed"; return false; }
    Err.clear(); return true;
}
bool Encyclopedia::ParseJson(const std::string& J, std::vector<FEntry>& Out, std::string& Err)
{
    Out.clear();
    const size_t P = J.find("\"entries\"");
    if (P == std::string::npos) { Err = "no entries"; return false; }
    size_t C = P; std::string O;
    while (NextObj(J, C, O))
    {
        FEntry E;
        E.Id = JStr(O, "id"); E.NameZh = JStr(O, "nameZh"); E.LatinName = JStr(O, "latinName");
        E.Distribution = JStr(O, "distribution"); E.Fact = JStr(O, "fact");
        E.KoppenZones = JStrArray(O, "koppenZones");
        E.ExperimentRefs = JStrArray(O, "experimentRefs");
        {
            const size_t RP = O.find("\"reviewed\"");
            E.bReviewed = false;
            if (RP != std::string::npos) {
                const size_t Colon = O.find(':', RP);
                const size_t TP = O.find("true", Colon);
                const size_t FP = O.find("false", Colon);
                E.bReviewed = (TP != std::string::npos && (FP == std::string::npos || TP < FP));
            }
        }
        if (!E.Id.empty()) Out.push_back(E);
    }
    if (Out.empty()) { Err = "no valid entries"; return false; }
    Err.clear(); return true;
}
