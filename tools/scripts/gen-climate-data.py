#!/usr/bin/env python3
"""Generate climate/ocean/monsoon data assets for geo layer (req 8.A.5-8.A.8).
Sources: Koppen-Geiger classification (public), surface current schematics,
monsoon circulation (textbook). Educational/qualitative, not survey-grade.
"""
import json
from pathlib import Path
ROOT = Path(__file__).resolve().parents[2]

# Koppen-Geiger 主要带（代码, 名称, 判据简述, 典型区）
KOPPEN = [
 ("Af","热带雨林","最冷月>18°C且全年降水充沛","赤道：亚马逊/刚果/印尼"),
 ("Am","热带季风","最冷月>18°C，干季短","南亚/东南亚"),
 ("Aw","热带草原","最冷月>18°C，明显干季","非洲萨瓦纳/巴西"),
 ("BWh","热带沙漠","炎热干旱，Potential evap >> precip","撒哈拉/阿拉伯"),
 ("BWk","温带沙漠","凉爽干旱","中亚/戈壁"),
 ("BSh","热带半干旱","半干旱草原","萨赫勒"),
 ("BSk","温带半干旱","温带草原","蒙古/美国西部"),
 ("Cfa","湿润亚热带","最热月>22°C，全年湿润","中国东南/美国东南"),
 ("Cfb","温带海洋性","最热月<22°C，全年湿润","西欧/新西兰"),
 ("Csa","地中海气候","炎热干燥夏，温和多雨冬","地中海沿岸"),
 ("Csb","凉夏地中海","夏季干凉","加州/智利中部"),
 ("Dfa","湿润大陆性","寒冷冬，炎热夏","中国东北/美国中西部"),
 ("Dfc","亚寒带针叶林","寒冷冬，凉爽短夏","西伯利亚/加拿大"),
 ("ET","苔原","最热月0-10°C","北极圈沿岸"),
 ("EF","冰原","全年<0°C","南极/格陵兰"),
]
# 洋流（名称, 类型, 路径, 气候影响）
CURRENTS = [
 ("Gulf Stream","暖流","墨西哥湾→北大西洋东岸","增温增湿西欧"),
 ("Kuroshio","暖流","菲律宾→日本→北太平洋","增温增湿东亚"),
 ("Brazil Current","暖流","南美东岸向南","巴西东岸增温"),
 ("Agulhas Current","暖流","东非沿岸向南","东非增湿"),
 ("Labrador Current","寒流","格陵兰→纽芬兰","降温，渔场"),
 ("Oyashio","寒流","白令海→日本东岸","降温，海雾"),
 ("Benguela Current","寒流","非洲西南岸向北","降温干燥，纳米布沙漠"),
 ("Peru Current","寒流","南美西岸向北","降温干燥，阿塔卡马沙漠"),
 ("California Current","寒流","北美西岸向南","降温干燥"),
 ("West Wind Drift","寒流","南极绕极流","南极隔热带"),
]
# 季风（区域, 夏季风, 冬季风, 影响）
MONSOONS = [
 ("南亚","西南季风(海洋→陆地)","东北季风(陆地→海洋)","印度/孟加拉雨季-旱季"),
 ("东亚","东南季风","西北季风","中国东部夏雨冬干"),
 ("东南亚","西南季风","东北季风","中南半岛干湿季"),
 ("非洲西部","西南季风","东北哈马丹风","几内亚湾雨季"),
 ("澳大利亚北部","西北季风","东南信风","澳北夏季雨季"),
]
def write(name, obj):
    p = ROOT / "Content/geo/climate" / name
    p.parent.mkdir(parents=True, exist_ok=True)
    p.write_text(json.dumps(obj, ensure_ascii=False, indent=1), encoding="utf-8")
    print("wrote", p.relative_to(ROOT))
write("koppen-zones.json", {"source":"Koppen-Geiger (public classification)","version":"GG 1954",
    "note":"Qualitative criteria; educational.","zones":[{"code":c,"name":n,"criteria":k,"regions":r} for c,n,k,r in KOPPEN]})
write("ocean-currents.json", {"source":"Textbook surface circulation (public)","version":"2026",
    "note":"Schematic paths; qualitative.","currents":[{"name":n,"type":t,"path":p,"effect":e} for n,t,p,e in CURRENTS]})
write("monsoon-config.json", {"source":"Textbook monsoon circulation (public)","version":"2026",
    "regions":[{"region":r,"summer":s,"winter":w,"effect":e} for r,s,w,e in MONSOONS]})
