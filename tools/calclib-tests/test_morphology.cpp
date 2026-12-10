// Standalone test for SciCore/morphology.h (acceptance 5).
#include "morphology.h"
#include <iostream>
static Morphology::FPartChange Part(const std::string& Name, const std::string& Mesh)
{
    Morphology::FPartChange P; P.PartName = Name;
    P.bSkeletalMeshSwapped = !Mesh.empty(); P.TargetMeshTag = Mesh;
    return P;
}
int main(){
    Morphology::FMorphConfig C; std::string E;
    C.CardId="t"; C.Code=Morphology::ECardCode::MB;
    C.Parts.push_back(Part("head","SK1"));
    C.Parts.push_back(Part("tail",""));
    if(!Morphology::ValidateMb(C,E)){std::cerr<<"FAIL valid MB: "<<E<<"\n";return 1;}
    C.Parts[1]=Part("tail","SK2");
    if(Morphology::ValidateMb(C,E)){std::cerr<<"FAIL all-changed should reject\n";return 1;}
    C.Parts[0]=Part("head",""); C.Parts[1]=Part("tail","");
    if(Morphology::ValidateMb(C,E)){std::cerr<<"FAIL no-change should reject\n";return 1;}
    if(Morphology::CodeSlug(Morphology::ECardCode::MB)!="MB"){std::cerr<<"FAIL slug\n";return 1;}
    std::cout<<"Morphology OK: MB partial-change validation passed\n";
    return 0;
}
