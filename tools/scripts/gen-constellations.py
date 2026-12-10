#!/usr/bin/env python3
"""Generate 88-constellation bright-star data (req 8.A.2.1).
Source: IAU 88 constellations; bright star J2000 RA/Dec/Vmag (Yale BSC/Hipparcos public data).
Output: Content/geo/astronomy/constellations.json
"""
import json
from pathlib import Path
ROOT = Path(__file__).resolve().parents[2]

# abbr|中文|拉丁|最亮星|RA(J2000h)|Dec(deg)|Vmag
ROWS = """
And|仙女座|Andromeda|Alpheratz|0.1398|29.0904|2.06
Ant|唧筒座|Antlia|Antlia|10.4454|-31.6683|4.25
Aps|天燕座|Apus|Apus|14.7976|-79.0451|3.83
Aqr|宝瓶座|Aquarius|Sadalsuud|21.5299|-5.5712|2.90
Aql|天鹰座|Aquila|Altair|19.8464|8.8683|0.77
Ara|天坛座|Ara|Ara|16.9957|-49.8754|2.84
Ari|白羊座|Aries|Hamal|2.1195|23.4624|2.00
Aur|御夫座|Auriga|Capella|5.2782|45.9980|0.08
Boo|牧夫座|Boetes|Arcturus|14.2610|19.1824|-0.05
Cae|雕具座|Caelum|Caelum|4.6336|-41.8372|4.74
Cam|鹿豹座|Camelopardalis|Cam|3.4935|59.8726|4.03
Cnc|巨蟹座|Cancer|Taraf|8.9753|11.8572|3.53
CVn|猎犬座|Canes Venatici|Cor Caroli|12.9332|38.3178|2.89
CMa|大犬座|Canis Major|Sirius|6.7525|-16.7161|-1.46
CMi|小犬座|Canis Minor|Procyon|7.6550|5.2250|0.34
Cap|摩羯座|Capricornus|Deneb Algedi|21.7904|-16.1274|2.85
Car|船底座|Carina|Canopus|6.3992|-52.6957|-0.72
Cas|仙后座|Cassiopeia|Schedar|0.6751|56.5373|2.24
Cen|半人马座|Centaurus|Rigil Kentaurus|14.6601|-60.8340|-0.27
Cep|仙王座|Cepheus|Alderamin|21.3097|62.5856|2.45
Cet|鲸鱼座|Cetus|Diphda|0.7267|-17.9866|2.04
Cha|堰蜓座|Chamaeleon|Cha|8.4917|-79.2715|4.07
Cir|圆规座|Circinus|Circinus|14.7174|-65.0722|3.23
Col|天鸽座|Columba|Phact|5.6485|-34.0743|2.65
Com|后发座|Coma Berenices|Com|12.7603|25.5960|4.32
CrA|南冕座|Corona Australis|CrA|18.2196|-37.1031|4.11
CrB|北冕座|Corona Borealis|Alphecca|15.5781|26.7147|2.22
Crv|乌鸦座|Corvus|Gienah|12.1682|-17.5420|2.59
Crt|巨爵座|Crater|Crt|11.4467|-18.2990|3.56
Cru|南十字座|Crux|Acrux|12.4433|-63.0991|0.77
Cyg|天鹅座|Cygnus|Deneb|20.6905|45.2803|1.25
Del|海豚座|Delphinus|Sualocin|20.6604|15.9107|3.77
Dor|箭鱼座|Dorado|Dor|4.5668|-55.0449|3.27
Dra|天龙座|Draco|Eltanin|17.9435|51.4889|2.24
Equ|小马座|Equuleus|Kitalpha|21.1212|5.5774|3.92
Eri|波江座|Eridanus|Achernar|1.6286|-57.2367|0.46
For|天炉座|Fornax|For|3.2010|-35.7687|3.87
Gem|双子座|Gemini|Pollux|7.7553|28.0262|1.14
Gru|天鹤座|Grus|Alnair|22.1372|-46.9610|1.74
Her|武仙座|Hercules|Kornephoros|16.6945|21.4896|2.77
Hor|时钟座|Horologium|Hor|3.5740|-52.2518|3.85
Hya|长蛇座|Hydra|Alphard|9.4597|-8.6586|1.98
Hyi|水蛇座|Hydrus|Hyi|0.4248|-67.6160|2.80
Ind|印第安座|Indus|Ind|20.7006|-56.9567|3.11
Lac|蝎虎座|Lacerta|Lac|22.3512|46.4582|3.76
Leo|狮子座|Leo|Regulus|10.1395|11.9672|1.35
LMi|小狮座|Leo Minor|LMi|10.5251|34.7269|3.79
Lep|天兔座|Lepus|Arneb|5.5407|-17.8225|2.58
Lib|天秤座|Libra|Zubenelgenubi|14.8478|-16.0425|2.75
Lup|豺狼座|Lupus|Lup|14.7187|-47.3882|2.30
Lyn|天猫座|Lynx|Lyn|6.9228|55.2785|3.14
Lyr|天琴座|Lyra|Vega|18.6156|38.7837|0.03
Men|山案座|Mensa|Men|6.1010|-74.7839|5.09
Mic|显微镜座|Microscopium|Mic|20.6989|-37.3674|4.67
Mon|麒麟座|Monoceros|Mon|6.5888|-7.5896|3.93
Mus|苍蝇座|Musca|Mus|12.3521|-71.6849|2.69
Nor|矩尺座|Norma|Nor|16.0303|-47.4702|4.01
Oct|南极座|Octans|Polaris Australis|21.1088|-88.9566|5.15
Oph|蛇夫座|Ophiuchus|Rasalhague|17.5822|12.5600|2.08
Ori|猎户座|Orion|Rigel|5.2423|-8.2016|0.13
Pav|孔雀座|Pavo|Peacock|18.7381|-67.0200|1.94
Peg|飞马座|Pegasus|Enif|21.7364|9.8750|2.39
Per|英仙座|Perseus|Mirfak|3.4054|49.8612|1.79
Phe|凤凰座|Phoenix|Ankaa|0.4381|-42.3060|2.39
Pic|绘架座|Pictor|Pic|5.7304|-59.8724|3.27
Psc|双鱼座|Pisces|Eta Psc|1.5302|15.3468|3.62
PsA|南鱼座|Piscis Austrinus|Fomalhaut|22.9608|-29.6222|1.16
Pup|船尾座|Puppis|Naos|8.0597|-40.0031|2.25
Pyx|罗盘座|Pyxis|Pyx|8.6529|-25.9242|3.68
Ret|网罟座|Reticulum|Ret|3.8288|-62.9881|3.36
Sge|天箭座|Sagitta|Sge|19.6707|18.4156|3.47
Sgr|人马座|Sagittarius|Kaus Australis|18.4033|-34.3846|1.85
Sco|天蝎座|Scorpius|Antares|16.4901|-26.4320|1.06
Scl|玉夫座|Sculptor|Scl|0.2385|-29.3573|4.30
Sct|盾牌座|Scutum|Sct|18.4907|-14.5712|3.85
Ser|巨蛇座|Serpens|Unukalhai|15.7372|6.4256|2.63
Sex|六分仪座|Sextans|Sex|10.1268|-8.8337|4.49
Tau|金牛座|Taurus|Aldebaran|4.5987|16.5093|0.85
Tel|望远镜座|Telescopium|Tel|18.3134|-45.9689|3.51
Tri|三角座|Triangulum|Tri|1.5641|30.8640|3.41
TrA|南三角座|Triangulum Australe|Atria|16.0895|-69.0277|1.91
Tuc|杜鹃座|Tucana|Tuc|22.7114|-60.2597|2.86
UMa|大熊座|Ursa Major|Alioth|12.9005|55.9598|1.77
UMi|小熊座|Ursa Minor|Polaris|2.5303|89.2641|1.98
Vel|船帆座|Vela|Suhail|9.2219|-43.4326|2.21
Vir|室女座|Virgo|Spica|13.4199|-11.1613|0.97
Vol|飞鱼座|Volans|Vol|8.1680|-66.3658|3.77
Vul|狐狸座|Vulpecula|Vul|19.2854|24.7366|4.44
"""

def main():
    stars = []
    for line in ROWS.strip().splitlines():
        ab, zh, la, star, ra, dec, mag = line.split("|")
        ra, dec, mag = float(ra), float(dec), float(mag)
        if not (0 <= ra < 24 and -90 <= dec <= 90 and -2 <= mag <= 6):
            print("FAIL invalid:", line); return 1
        stars.append({"abbr": ab, "nameZh": zh, "nameLatin": la, "brightestStar": star,
                      "raJ2000h": ra, "decJ2000deg": dec, "vMag": mag})
    abbrs = [s["abbr"] for s in stars]
    if len(stars) != 88 or len(set(abbrs)) != 88:
        print(f"FAIL count/unique: {len(stars)}/{len(set(abbrs))}"); return 1
    out = {
        "source": "IAU 88 constellations; bright stars from Yale BSC/Hipparcos (public data)",
        "version": "J2000", "coverage": "88 constellations, brightest star each",
        "note": "Educational star chart data. RA hours, Dec degrees, Vmag visual.",
        "galacticCenter": {"name": "Sgr A*", "raJ2000h": 17.7611, "decJ2000deg": -29.0081},
        "constellations": stars,
    }
    path = ROOT / "Content/geo/astronomy/constellations.json"
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(out, ensure_ascii=False, indent=1), encoding="utf-8")
    print(f"OK: {len(stars)} constellations -> {path.relative_to(ROOT)}")
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
