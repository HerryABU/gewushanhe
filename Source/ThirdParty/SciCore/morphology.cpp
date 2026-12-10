// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "morphology.h"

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
}
bool Morphology::HasRealChange(const FPartChange& P)
{
    return P.bSkeletalMeshSwapped || P.bMaterialSwapped || P.bSkeletonRemapped || P.bBoneMasked;
}
void Morphology::CountChanges(const FMorphConfig& C, int32_t& Changed, int32_t& Total)
{
    Changed = 0; Total = static_cast<int32_t>(C.Parts.size());
    for (const auto& P : C.Parts) if (HasRealChange(P)) ++Changed;
}
bool Morphology::ValidateMb(const FMorphConfig& C, std::string& Err)
{
    int32_t Changed = 0, Total = 0;
    CountChanges(C, Changed, Total);
    if (Total < 2) { Err = "MB needs at least 2 parts (partial change + partial keep)"; return false; }
    if (Changed == 0) { Err = "MB has no real asset-level change (UI text not allowed)"; return false; }
    if (Changed == Total) { Err = "MB changes all parts (should be AS)"; return false; }
    Err.clear(); return true;
}
std::string Morphology::CodeSlug(ECardCode C)
{
    switch (C) {
    case ECardCode::NI: return "NI"; case ECardCode::NO: return "NO";
    case ECardCode::AS: return "AS"; case ECardCode::MB: return "MB"; }
    return "?";
}
Morphology::ECardCode Morphology::CodeFromSlug(const std::string& S)
{
    if (S == "NI") return ECardCode::NI; if (S == "NO") return ECardCode::NO;
    if (S == "AS") return ECardCode::AS; return ECardCode::MB;
}
bool Morphology::ParseConfig(const std::string& J, FMorphConfig& Out, std::string& Err)
{
    Out = FMorphConfig();
    Out.CardId = JStr(J, "card_id");
    Out.Code = CodeFromSlug(JStr(J, "code"));
    const size_t P = J.find("\"parts\"");
    if (P == std::string::npos) { Err = "no parts"; return false; }
    size_t C = P; std::string O;
    while (NextObj(J, C, O))
    {
        FPartChange Part;
        Part.PartName = JStr(O, "part");
        Part.TargetMeshTag = JStr(O, "mesh");
        Part.TargetMaterialTag = JStr(O, "material");
        Part.TargetSkeletonTag = JStr(O, "skeleton");
        Part.BoneMaskTag = JStr(O, "bone_mask");
        Part.bSkeletalMeshSwapped = !Part.TargetMeshTag.empty();
        Part.bMaterialSwapped = !Part.TargetMaterialTag.empty();
        Part.bSkeletonRemapped = !Part.TargetSkeletonTag.empty();
        Part.bBoneMasked = !Part.BoneMaskTag.empty();
        if (!Part.PartName.empty()) Out.Parts.push_back(Part);
    }
    if (Out.CardId.empty() || Out.Parts.empty()) { Err = "invalid config"; return false; }
    Err.clear(); return true;
}
