// Standalone test for SciCore/climate_data.h.
#include "climate_data.h"
#include <fstream>
#include <sstream>
#include <iostream>
static std::string Read(const char* P){std::ifstream F(P);std::ostringstream S;S<<F.rdbuf();return S.str();}
int main(){
    std::string E;
    std::vector<ClimateData::FKoppenZone> Z;
    if(!ClimateData::ParseKoppen(Read("Content/geo/climate/koppen-zones.json"),Z,E)||Z.size()<10){std::cerr<<"FAIL koppen\n";return 1;}
    ClimateData::FKoppenZone K;
    if(!ClimateData::FindZone(Z,"Cfa",K)||K.Name.find("湿润")==std::string::npos){std::cerr<<"FAIL Cfa\n";return 1;}
    std::vector<ClimateData::FOceanCurrent> C;
    if(!ClimateData::ParseCurrents(Read("Content/geo/climate/ocean-currents.json"),C,E)||C.size()<8){std::cerr<<"FAIL currents\n";return 1;}
    if(ClimateData::CurrentsByType(C,"暖流").size()<3){std::cerr<<"FAIL warm currents\n";return 1;}
    std::vector<ClimateData::FMonsoon> M;
    if(!ClimateData::ParseMonsoons(Read("Content/geo/climate/monsoon-config.json"),M,E)||M.size()<4){std::cerr<<"FAIL monsoon\n";return 1;}
    ClimateData::FMonsoon S;
    if(!ClimateData::FindMonsoon(M,"南亚",S)||S.Summer.find("西南")==std::string::npos){std::cerr<<"FAIL south asia\n";return 1;}
    if(ClimateData::GuessKoppenCode(0,27,2500)!="Af"){std::cerr<<"FAIL guess Af\n";return 1;}
    std::cout<<"ClimateData OK: "<<Z.size()<<" zones, "<<C.size()<<" currents, "<<M.size()<<" monsoons\n";
    return 0;
}
