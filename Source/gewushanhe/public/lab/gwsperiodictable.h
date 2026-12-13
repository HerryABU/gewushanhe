// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later
// Generated from Content/lab/chem-data/periodic-table-full.json
// Source: mendeleev.com periodic-table-en.json (Pauling EN / Pyykko-Atsumi 2009 covalent radius / Clementi radius)
// VdW radius from Wikipedia atomic properties; null where authoritative value unavailable.
#pragma once
#include "CoreMinimal.h"

namespace GwsPeriodicTable
{
	struct FElement
	{
		int32 Z;
		const TCHAR* Symbol;
		const TCHAR* NameZh;
		const TCHAR* NameEn;
		int32 Period;
		int32 Group;
		double Electronegativity;
		double CovalentRadiusA;
		double VdwRadiusA;
		int32 ValenceElectrons;
		const TCHAR* ElectronConfiguration;
	};

	inline const FElement* All()
	{
		static const FElement Table[] = {
			{1, TEXT("H"), TEXT("氢"), TEXT("Hydrogen"), 1, 1, 2.2, 0.32, 1.2, 1, TEXT("1s1")},
			{2, TEXT("He"), TEXT("氦"), TEXT("Helium"), 1, 18, 0.0, 0.46, 1.4, 8, TEXT("1s2")},
			{3, TEXT("Li"), TEXT("锂"), TEXT("Lithium"), 2, 1, 0.98, 1.33, 1.82, 1, TEXT("[He]2s1")},
			{4, TEXT("Be"), TEXT("铍"), TEXT("Beryllium"), 2, 2, 1.57, 1.02, 1.53, 2, TEXT("[He]2s2")},
			{5, TEXT("B"), TEXT("硼"), TEXT("Boron"), 2, 13, 2.04, 0.85, 1.92, 3, TEXT("[He]2s2, 2p1")},
			{6, TEXT("C"), TEXT("碳"), TEXT("Carbon"), 2, 14, 2.55, 0.75, 1.7, 4, TEXT("[He]2s2, 2p2")},
			{7, TEXT("N"), TEXT("氮"), TEXT("Nitrogen"), 2, 15, 3.04, 0.71, 1.55, 5, TEXT("[He]2s2, 2p3")},
			{8, TEXT("O"), TEXT("氧"), TEXT("Oxygen"), 2, 16, 3.44, 0.63, 1.52, 6, TEXT("[He]2s2, 2p4")},
			{9, TEXT("F"), TEXT("氟"), TEXT("Fluorine"), 2, 17, 3.98, 0.64, 1.47, 7, TEXT("[He]2s2, 2p5")},
			{10, TEXT("Ne"), TEXT("氖"), TEXT("Neon"), 2, 18, 0.0, 0.67, 1.54, 8, TEXT("[He]2s2, 2p6")},
			{11, TEXT("Na"), TEXT("钠"), TEXT("Sodium"), 3, 1, 0.93, 1.55, 2.27, 1, TEXT("[Ne]3s1")},
			{12, TEXT("Mg"), TEXT("镁"), TEXT("Magnesium"), 3, 2, 1.31, 1.39, 1.73, 2, TEXT("[Ne]3s2")},
			{13, TEXT("Al"), TEXT("铝"), TEXT("Aluminium"), 3, 13, 1.61, 1.26, 1.84, 3, TEXT("[Ne]3s2, 3p1")},
			{14, TEXT("Si"), TEXT("硅"), TEXT("Silicon"), 3, 14, 1.9, 1.16, 2.1, 4, TEXT("[Ne]3s2, 3p2")},
			{15, TEXT("P"), TEXT("磷"), TEXT("Phosphorus"), 3, 15, 2.19, 1.11, 1.8, 5, TEXT("[Ne]3s2, 3p3")},
			{16, TEXT("S"), TEXT("硫"), TEXT("Sulfur"), 3, 16, 2.58, 1.03, 1.8, 6, TEXT("[Ne]3s2, 3p4")},
			{17, TEXT("Cl"), TEXT("氯"), TEXT("Chlorine"), 3, 17, 3.16, 0.99, 1.75, 7, TEXT("[Ne]3s2, 3p5")},
			{18, TEXT("Ar"), TEXT("氩"), TEXT("Argon"), 3, 18, 0.0, 0.96, 1.88, 8, TEXT("[Ne]3s2, 3p6")},
			{19, TEXT("K"), TEXT("钾"), TEXT("Potassium"), 4, 1, 0.82, 1.96, 0.0, 1, TEXT("[Ar]4s1")},
			{20, TEXT("Ca"), TEXT("钙"), TEXT("Calcium"), 4, 2, 1.0, 1.71, 0.0, 2, TEXT("[Ar]4s2")},
			{21, TEXT("Sc"), TEXT("钪"), TEXT("Scandium"), 4, 3, 1.36, 1.48, 0.0, 3, TEXT("[Ar]4s2, 3d1")},
			{22, TEXT("Ti"), TEXT("钛"), TEXT("Titanium"), 4, 4, 1.54, 1.36, 0.0, 4, TEXT("[Ar]4s2, 3d2")},
			{23, TEXT("V"), TEXT("钒"), TEXT("Vanadium"), 4, 5, 1.63, 1.34, 0.0, 5, TEXT("[Ar]4s2, 3d3")},
			{24, TEXT("Cr"), TEXT("铬"), TEXT("Chromium"), 4, 6, 1.66, 1.22, 0.0, 6, TEXT("[Ar]4s1, 3d5")},
			{25, TEXT("Mn"), TEXT("锰"), TEXT("Manganese"), 4, 7, 1.55, 1.19, 0.0, 7, TEXT("[Ar]4s2, 3d5")},
			{26, TEXT("Fe"), TEXT("铁"), TEXT("Iron"), 4, 8, 1.83, 1.16, 0.0, 8, TEXT("[Ar]4s2, 3d6")},
			{27, TEXT("Co"), TEXT("钴"), TEXT("Cobalt"), 4, 9, 1.88, 1.11, 0.0, 9, TEXT("[Ar]4s2, 3d7")},
			{28, TEXT("Ni"), TEXT("镍"), TEXT("Nickel"), 4, 10, 1.91, 1.1, 0.0, 10, TEXT("[Ar]4s2, 3d8")},
			{29, TEXT("Cu"), TEXT("铜"), TEXT("Copper"), 4, 11, 1.9, 1.12, 0.0, 1, TEXT("[Ar]4s1, 3d10")},
			{30, TEXT("Zn"), TEXT("锌"), TEXT("Zinc"), 4, 12, 1.65, 1.18, 0.0, 2, TEXT("[Ar]4s2, 3d10")},
			{31, TEXT("Ga"), TEXT("镓"), TEXT("Gallium"), 4, 13, 1.81, 1.24, 0.0, 3, TEXT("[Ar]4s2, 3d10, 4p1")},
			{32, TEXT("Ge"), TEXT("锗"), TEXT("Germanium"), 4, 14, 2.01, 1.21, 2.11, 4, TEXT("[Ar]4s2, 3d10, 4p2")},
			{33, TEXT("As"), TEXT("砷"), TEXT("Arsenic"), 4, 15, 2.18, 1.21, 1.85, 5, TEXT("[Ar]4s2, 3d10, 4p3")},
			{34, TEXT("Se"), TEXT("硒"), TEXT("Selenium"), 4, 16, 2.55, 1.16, 1.9, 6, TEXT("[Ar]4s2, 3d10, 4p4")},
			{35, TEXT("Br"), TEXT("溴"), TEXT("Bromine"), 4, 17, 2.96, 1.14, 1.85, 7, TEXT("[Ar]4s2, 3d10, 4p5")},
			{36, TEXT("Kr"), TEXT("氪"), TEXT("Krypton"), 4, 18, 3.0, 1.17, 2.02, 8, TEXT("[Ar]4s2, 3d10, 4p6")},
			{37, TEXT("Rb"), TEXT("铷"), TEXT("Rubidium"), 5, 1, 0.82, 2.1, 0.0, 1, TEXT("[Kr]5s1")},
			{38, TEXT("Sr"), TEXT("锶"), TEXT("Strontium"), 5, 2, 0.95, 1.85, 0.0, 2, TEXT("[Kr]5s2")},
			{39, TEXT("Y"), TEXT("钇"), TEXT("Yttrium"), 5, 3, 1.22, 1.63, 0.0, 3, TEXT("[Kr]5s2, 4d1")},
			{40, TEXT("Zr"), TEXT("锆"), TEXT("Zirconium"), 5, 4, 1.33, 1.54, 0.0, 4, TEXT("[Kr]5s2, 4d2")},
			{41, TEXT("Nb"), TEXT("铌"), TEXT("Niobium"), 5, 5, 1.6, 1.47, 0.0, 5, TEXT("[Kr]5s1, 4d4")},
			{42, TEXT("Mo"), TEXT("钼"), TEXT("Molybdenum"), 5, 6, 2.16, 1.38, 0.0, 6, TEXT("[Kr]5s1, 4d5")},
			{43, TEXT("Tc"), TEXT("锝"), TEXT("Technetium"), 5, 7, 1.9, 1.28, 0.0, 7, TEXT("[Kr]5s2, 4d5")},
			{44, TEXT("Ru"), TEXT("钌"), TEXT("Ruthenium"), 5, 8, 2.2, 1.25, 0.0, 8, TEXT("[Kr]5s1, 4d7")},
			{45, TEXT("Rh"), TEXT("铑"), TEXT("Rhodium"), 5, 9, 2.28, 1.25, 0.0, 9, TEXT("[Kr]5s1, 4d8")},
			{46, TEXT("Pd"), TEXT("钯"), TEXT("Palladium"), 5, 10, 2.2, 1.2, 0.0, 10, TEXT("[Kr]4d10")},
			{47, TEXT("Ag"), TEXT("银"), TEXT("Silver"), 5, 11, 1.93, 1.28, 0.0, 1, TEXT("[Kr]5s1, 4d10")},
			{48, TEXT("Cd"), TEXT("镉"), TEXT("Cadmium"), 5, 12, 1.69, 1.36, 0.0, 2, TEXT("[Kr]5s2, 4d10")},
			{49, TEXT("In"), TEXT("铟"), TEXT("Indium"), 5, 13, 1.78, 1.42, 0.0, 3, TEXT("[Kr]5s2, 4d10, 5p1")},
			{50, TEXT("Sn"), TEXT("锡"), TEXT("Tin"), 5, 14, 1.96, 1.4, 0.0, 4, TEXT("[Kr]5s2, 4d10, 5p2")},
			{51, TEXT("Sb"), TEXT("锑"), TEXT("Antimony"), 5, 15, 2.05, 1.4, 0.0, 5, TEXT("[Kr]5s2, 4d10, 5p3")},
			{52, TEXT("Te"), TEXT("碲"), TEXT("Tellurium"), 5, 16, 2.1, 1.36, 0.0, 6, TEXT("[Kr]5s2, 4d10, 5p4")},
			{53, TEXT("I"), TEXT("碘"), TEXT("Iodine"), 5, 17, 2.66, 1.33, 1.98, 7, TEXT("[Kr]5s2, 4d10, 5p5")},
			{54, TEXT("Xe"), TEXT("氙"), TEXT("Xenon"), 5, 18, 2.6, 1.31, 2.16, 8, TEXT("[Kr]5s2, 4d10, 5p6")},
			{55, TEXT("Cs"), TEXT("铯"), TEXT("Caesium"), 6, 1, 0.79, 2.32, 0.0, 1, TEXT("[Xe]6s1")},
			{56, TEXT("Ba"), TEXT("钡"), TEXT("Barium"), 6, 2, 0.89, 1.96, 0.0, 2, TEXT("[Xe]6s2")},
			{57, TEXT("La"), TEXT("镧"), TEXT("Lanthanum"), 6, 3, 1.1, 1.8, 0.0, 3, TEXT("[Xe]6s2, 5d1")},
			{58, TEXT("Ce"), TEXT("铈"), TEXT("Cerium"), 6, 3, 1.12, 1.63, 0.0, 3, TEXT("[Xe]6s2, 4f1, 5d1")},
			{59, TEXT("Pr"), TEXT("镨"), TEXT("Praseodymium"), 6, 3, 1.13, 1.76, 0.0, 3, TEXT("[Xe]6s2, 4f3")},
			{60, TEXT("Nd"), TEXT("钕"), TEXT("Neodymium"), 6, 3, 1.14, 1.74, 0.0, 3, TEXT("[Xe]6s2, 4f4")},
			{61, TEXT("Pm"), TEXT("钷"), TEXT("Promethium"), 6, 3, 0.0, 1.73, 0.0, 3, TEXT("[Xe]6s2, 4f5")},
			{62, TEXT("Sm"), TEXT("钐"), TEXT("Samarium"), 6, 3, 1.17, 1.72, 0.0, 3, TEXT("[Xe]6s2, 4f6")},
			{63, TEXT("Eu"), TEXT("铕"), TEXT("Europium"), 6, 3, 0.0, 1.68, 0.0, 3, TEXT("[Xe]6s2, 4f7")},
			{64, TEXT("Gd"), TEXT("钆"), TEXT("Gadolinium"), 6, 3, 1.2, 1.69, 0.0, 3, TEXT("[Xe]6s2, 4f7, 5d1")},
			{65, TEXT("Tb"), TEXT("铽"), TEXT("Terbium"), 6, 3, 0.0, 1.68, 0.0, 3, TEXT("[Xe]6s2, 4f9")},
			{66, TEXT("Dy"), TEXT("镝"), TEXT("Dysprosium"), 6, 3, 1.22, 1.67, 0.0, 3, TEXT("[Xe]6s2, 4f10")},
			{67, TEXT("Ho"), TEXT("钬"), TEXT("Holmium"), 6, 3, 1.23, 1.66, 0.0, 3, TEXT("[Xe]6s2, 4f11")},
			{68, TEXT("Er"), TEXT("铒"), TEXT("Erbium"), 6, 3, 1.24, 1.65, 0.0, 3, TEXT("[Xe]6s2, 4f12")},
			{69, TEXT("Tm"), TEXT("铥"), TEXT("Thulium"), 6, 3, 1.25, 1.64, 0.0, 3, TEXT("[Xe]6s2, 4f13")},
			{70, TEXT("Yb"), TEXT("镱"), TEXT("Ytterbium"), 6, 3, 0.0, 1.7, 0.0, 3, TEXT("[Xe]6s2, 4f14")},
			{71, TEXT("Lu"), TEXT("镥"), TEXT("Lutetium"), 6, 3, 1.27, 1.62, 0.0, 3, TEXT("[Xe]6s2, 4f14, 5d1")},
			{72, TEXT("Hf"), TEXT("铪"), TEXT("Hafnium"), 6, 4, 1.3, 1.52, 0.0, 4, TEXT("[Xe]6s2, 4f14, 5d2")},
			{73, TEXT("Ta"), TEXT("钽"), TEXT("Tantalum"), 6, 5, 1.5, 1.46, 0.0, 5, TEXT("[Xe]6s2, 4f14, 5d3")},
			{74, TEXT("W"), TEXT("钨"), TEXT("Tungsten"), 6, 6, 2.36, 1.37, 0.0, 6, TEXT("[Xe]6s2, 4f14, 5d4")},
			{75, TEXT("Re"), TEXT("铼"), TEXT("Rhenium"), 6, 7, 1.9, 1.31, 0.0, 7, TEXT("[Xe]6s2, 4f14, 5d5")},
			{76, TEXT("Os"), TEXT("锇"), TEXT("Osmium"), 6, 8, 2.2, 1.29, 0.0, 8, TEXT("[Xe]6s2, 4f14, 5d6")},
			{77, TEXT("Ir"), TEXT("铱"), TEXT("Iridium"), 6, 9, 2.2, 1.22, 0.0, 9, TEXT("[Xe]6s2, 4f14, 5d7")},
			{78, TEXT("Pt"), TEXT("铂"), TEXT("Platinum"), 6, 10, 2.28, 1.23, 0.0, 10, TEXT("[Xe]6s1, 4f14, 5d9")},
			{79, TEXT("Au"), TEXT("金"), TEXT("Gold"), 6, 11, 2.54, 1.24, 0.0, 1, TEXT("[Xe]6s1, 4f14, 5d10")},
			{80, TEXT("Hg"), TEXT("汞"), TEXT("Mercury"), 6, 12, 2.0, 1.33, 0.0, 2, TEXT("[Xe]6s2, 4f14, 5d10")},
			{81, TEXT("Tl"), TEXT("铊"), TEXT("Thallium"), 6, 13, 1.62, 1.44, 0.0, 3, TEXT("[Xe]6s2, 4f14, 5d10, 6p1")},
			{82, TEXT("Pb"), TEXT("铅"), TEXT("Lead"), 6, 14, 1.87, 1.44, 0.0, 4, TEXT("[Xe]6s2, 4f14, 5d10, 6p2")},
			{83, TEXT("Bi"), TEXT("铋"), TEXT("Bismuth"), 6, 15, 2.02, 1.51, 0.0, 5, TEXT("[Xe]6s2, 4f14, 5d10, 6p3")},
			{84, TEXT("Po"), TEXT("钋"), TEXT("Polonium"), 6, 16, 2.0, 1.45, 0.0, 6, TEXT("[Xe]6s2, 4f14, 5d10, 6p4")},
			{85, TEXT("At"), TEXT("砹"), TEXT("Astatine"), 6, 17, 2.2, 1.47, 0.0, 7, TEXT("[Xe]6s2, 4f14, 5d10, 6p5")},
			{86, TEXT("Rn"), TEXT("氡"), TEXT("Radon"), 6, 18, 0.0, 1.42, 2.2, 8, TEXT("[Xe]6s2, 4f14, 5d10, 6p6")},
			{87, TEXT("Fr"), TEXT("钫"), TEXT("Francium"), 7, 1, 0.7, 2.23, 0.0, 1, TEXT("[Rn]7s1")},
			{88, TEXT("Ra"), TEXT("镭"), TEXT("Radium"), 7, 2, 0.9, 2.01, 0.0, 2, TEXT("[Rn]7s2")},
			{89, TEXT("Ac"), TEXT("锕"), TEXT("Actinium"), 7, 3, 1.1, 1.86, 0.0, 3, TEXT("[Rn]7s2, 6d1")},
			{90, TEXT("Th"), TEXT("钍"), TEXT("Thorium"), 7, 3, 1.3, 1.75, 0.0, 3, TEXT("[Rn]7s2, 6d2")},
			{91, TEXT("Pa"), TEXT("镤"), TEXT("Protactinium"), 7, 3, 1.5, 1.69, 0.0, 3, TEXT("[Rn]7s2, 5f2, 6d1")},
			{92, TEXT("U"), TEXT("铀"), TEXT("Uranium"), 7, 3, 1.38, 1.7, 0.0, 3, TEXT("[Rn]7s2, 5f3, 6d1")},
			{93, TEXT("Np"), TEXT("镎"), TEXT("Neptunium"), 7, 3, 1.36, 1.71, 0.0, 3, TEXT("[Rn]7s2, 5f4, 6d1")},
			{94, TEXT("Pu"), TEXT("钚"), TEXT("Plutonium"), 7, 3, 1.28, 1.72, 0.0, 3, TEXT("[Rn]7s2, 5f6")},
			{95, TEXT("Am"), TEXT("镅"), TEXT("Americium"), 7, 3, 1.13, 1.66, 0.0, 3, TEXT("[Rn]7s2, 5f7")},
			{96, TEXT("Cm"), TEXT("锔"), TEXT("Curium"), 7, 3, 1.28, 1.66, 0.0, 3, TEXT("[Rn]7s2, 5f7, 6d1")},
			{97, TEXT("Bk"), TEXT("锫"), TEXT("Berkelium"), 7, 3, 1.3, 1.68, 0.0, 3, TEXT("[Rn]7s2, 5f9")},
			{98, TEXT("Cf"), TEXT("锎"), TEXT("Californium"), 7, 3, 1.3, 1.68, 0.0, 3, TEXT("[Rn]7s2, 5f10")},
			{99, TEXT("Es"), TEXT("锿"), TEXT("Einsteinium"), 7, 3, 1.3, 1.65, 0.0, 3, TEXT("[Rn]7s2, 5f11")},
			{100, TEXT("Fm"), TEXT("镄"), TEXT("Fermium"), 7, 3, 1.3, 1.67, 0.0, 3, TEXT("[Rn]7s2, 5f12")},
			{101, TEXT("Md"), TEXT("钔"), TEXT("Mendelevium"), 7, 3, 1.3, 1.73, 0.0, 3, TEXT("[Rn]7s2, 5f13")},
			{102, TEXT("No"), TEXT("锘"), TEXT("Nobelium"), 7, 3, 1.3, 1.76, 0.0, 3, TEXT("[Rn]7s2, 5f14")},
			{103, TEXT("Lr"), TEXT("铹"), TEXT("Lawrencium"), 7, 3, 1.3, 1.61, 0.0, 3, TEXT("[Rn]7s2, 5f14, 7p1")},
			{104, TEXT("Rf"), TEXT("𬬻"), TEXT("Rutherfordium"), 7, 4, 0.0, 1.57, 0.0, 4, TEXT("[Rn]7s2, 5f14, 6d2")},
			{105, TEXT("Db"), TEXT("𬭊"), TEXT("Dubnium"), 7, 5, 0.0, 1.49, 0.0, 5, TEXT("[Rn]7s2, 5f14, 6d3")},
			{106, TEXT("Sg"), TEXT("𬭳"), TEXT("Seaborgium"), 7, 6, 0.0, 1.43, 0.0, 6, TEXT("[Rn]7s2, 5f14, 6d4")},
			{107, TEXT("Bh"), TEXT("𬭛"), TEXT("Bohrium"), 7, 7, 0.0, 1.41, 0.0, 7, TEXT("[Rn]7s2, 5f14, 6d5")},
			{108, TEXT("Hs"), TEXT("𬭶"), TEXT("Hassium"), 7, 8, 0.0, 1.34, 0.0, 8, TEXT("[Rn]7s2, 5f14, 6d6")},
			{109, TEXT("Mt"), TEXT("鿏"), TEXT("Meitnerium"), 7, 9, 0.0, 1.29, 0.0, 9, TEXT("[Rn]7s2, 5f14, 6d7")},
			{110, TEXT("Ds"), TEXT("𫟼"), TEXT("Darmstadtium"), 7, 10, 0.0, 1.28, 0.0, 10, TEXT("[Rn]7s2, 5f14, 6d8")},
			{111, TEXT("Rg"), TEXT("𬬭"), TEXT("Roentgenium"), 7, 11, 0.0, 1.21, 0.0, 1, TEXT("[Rn]7s2, 5f14, 6d9")},
			{112, TEXT("Cn"), TEXT("鿔"), TEXT("Copernicium"), 7, 12, 0.0, 1.22, 0.0, 2, TEXT("[Rn]7s2, 5f14, 6d10")},
			{113, TEXT("Nh"), TEXT("鿭"), TEXT("Nihonium"), 7, 13, 0.0, 1.36, 0.0, 3, TEXT("[Rn]7s2, 5f14, 6d10, 7p1")},
			{114, TEXT("Fl"), TEXT("𫓧"), TEXT("Flerovium"), 7, 14, 0.0, 1.43, 0.0, 4, TEXT("[Rn]7s2, 5f14, 6d10, 7p2")},
			{115, TEXT("Mc"), TEXT("镆"), TEXT("Moscovium"), 7, 15, 0.0, 1.62, 0.0, 5, TEXT("[Rn]7s2, 5f14, 6d10, 7p3")},
			{116, TEXT("Lv"), TEXT("𫟷"), TEXT("Livermorium"), 7, 16, 0.0, 1.75, 0.0, 6, TEXT("[Rn]7s2, 5f14, 6d10, 7p4")},
			{117, TEXT("Ts"), TEXT("鿬"), TEXT("Tennessine"), 7, 17, 0.0, 1.65, 0.0, 7, TEXT("[Rn]7s2, 5f14, 6d10, 7p5")},
			{118, TEXT("Og"), TEXT("鿫"), TEXT("Oganesson"), 7, 18, 0.0, 1.57, 0.0, 8, TEXT("[Rn]7s2, 5f14, 6d10, 7p6")},
		};
		return Table;
	}
	constexpr int32 Count = 118;
	inline const FElement* Find(int32 Z) { return (Z>=1&&Z<=Count)? &All()[Z-1] : nullptr; }
	inline const FElement* Find(const FString& Symbol)
	{
		for (int32 i=0;i<Count;++i) if (All()[i].Symbol==Symbol) return &All()[i];
		return nullptr;
	}
}
