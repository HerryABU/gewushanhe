// Standalone test for SciCore/encyclopedia.h (acceptance 10).
#include "encyclopedia.h"
#include <fstream>
#include <sstream>
#include <iostream>
int main(){
    std::ifstream F("Content/main/card/encyclopedia.json");
    if(!F){std::cerr<<"no json\n";return 2;}
    std::ostringstream S;S<<F.rdbuf(); std::string E;
    std::vector<Encyclopedia::FEntry> Es;
    if(!Encyclopedia::ParseJson(S.str(),Es,E)||Es.size()<5){std::cerr<<"FAIL parse: "<<E<<"\n";return 1;}
    for(const auto& X:Es) if(!Encyclopedia::ValidateEntry(X,E)){std::cerr<<"FAIL validate "<<X.Id<<": "<<E<<"\n";return 1;}
    Encyclopedia::FEntry P;
    if(!Encyclopedia::FindEntry(Es,"penguin-emperor",P)||P.Distribution.find("南极")==std::string::npos){std::cerr<<"FAIL penguin\n";return 1;}
    if(Encyclopedia::ByKoppen(Es,"EF").empty()){std::cerr<<"FAIL koppen link\n";return 1;}
    if(Encyclopedia::ByExperiment(Es,"PHY-THERMO").size()<2){std::cerr<<"FAIL experiment link\n";return 1;}
    std::cout<<"Encyclopedia OK: "<<Es.size()<<" reviewed entries with geo/experiment links\n";
    return 0;
}
