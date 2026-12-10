# SciCore 纯 C++ 计算库：函数声明与功能

> 这是**纯非 UE 计算库**的权威 API 索引。所有代码在 `Source/ThirdParty/SciCore/`。
>
> **硬约束（用户 2026-12-10）**：CAS、物理/化学/地理引擎、GGB 移植相关计算代码
> **不 `#include` 任何 UE 头文件、不链接 UE 库、完全独立 UE**。
> 全部头文件只依赖标准库（`<string>/<vector>/<map>/<cmath>/<cstdint>`），
> 用 `g++ -std=c++17 -fsyntax-only` 可独立编译（无需 UE include path）。
> 门禁：`python tools/scripts/check-std-calclibs.py`（当前 30/30 通过）。

## 0. 总览：库 → 命名空间 → 功能

| 头文件 | 命名空间 | 领域 / 功能 |
|---|---|---|
| `exact_math.h` | `ExactMath` | 精确符号数学（CAS 核心）：整数有理数 + 根式，全程整数运算 |
| `mechanics.h` | `Mechanics` | 力学：单摆、自由落体、匀加速、动能 |
| `acoustics.h` | `Acoustics` | 声学：声速、驻波/基频、多普勒、声强级 |
| `optics.h` | `Optics` | 几何光学：折射、全反射、薄透镜、色散、双缝、偏振 |
| `electromagnetics.h` | `Electromagnetics` | 电磁学：库仑力、电场、电势 |
| `induction.h` | `Induction` | 电磁感应：法拉第、磁通、动生电动势、霍尔 |
| `thermodynamics.h` | `Thermodynamics` | 热学：传导/对流/辐射、相变、热膨胀、卡诺 |
| `relativity.h` | `Relativity` | 相对论：洛伦兹因子、尺缩钟慢、质能、红移、引力透镜 |
| `chemistry.h` | `Chemistry` | 化学：方程配平、反应焓、自发性判据 |
| `atomic_spectra.h` | `AtomicSpectra` | 原子光谱：里德伯公式、能级、电子排布 |
| `orbital.h` | `Orbital` | 量子化学：径向波函数、球谐、节点、杂化角 |
| `spectroscopy.h` | `Spectroscopy` | 光谱可视化：波长→RGB、谱线库、屏幕映射 |
| `circuits.h` | `Circuits` | 电路：RC 充电、欧姆定律 |
| `astro.h` | `Astro` | 天文精度：恒星时、大气折射、视直径、岁差、节气 |
| `ephemeris.h` | `Ephemeris` | 行星星历：VSOP87B 截断级数、会合/冲 |
| `calendar.h` | `Calendar` | 中国农历：合朔、闰月、72 候 |
| `constellations.h` | `Constellations` | 88 星座亮星表查询、银心方向 |
| `terrain.h` | `Terrain` | WGS84 曲率/地平线、DEM 采样/坡度/起伏、大地↔局部 ENU |
| `climate_data.h` | `ClimateData` | 柯本带推断、洋流/季风数据查询 |
| `morphology.h` | `Morphology` | 动物形态差异：MB 部分变更的资产级校验 |
| `encyclopedia.h` | `Encyclopedia` | 动物科普：真实分布/柯本带/实验联动 |
| `geo_query.h` | `GeoQuery` | 地理查询：太阳/月亮/气候/温度/风/洋流/潮汐/地形阴影 |
| `particles.h` | `Particles` | 粒子调度：四类表现型、部位覆盖校验、Scalability |
| `doors.h` | `Doors` | 门核心：注册校验、通行判定 |
| `worlds.h` | `Worlds` | 世界注册表：查找、校验 |
| `routing.h` | `Routing` | 世界路由：开世界判定 |
| `time.h` | `Time` | 时间系统：儒略日锚点、推进、暂停 |
| `zones.h` | `Zones` | 区域加载：邻接拓扑预加载 |
| `types.h` | `Types` | 数据协议：枚举↔slug 转换 |
| `core_types.h` | `mathx` | 基础类型：`Vec3`、`Color`、`Clamp` |
| `geo_types.h` / `lab_types.h` | 全局 | 纯数据协议结构体（无函数） |

---

## 1. CAS / 精确符号数学（`exact_math.h`, namespace `ExactMath`）

**严禁 float/double 模仿符号数学**：√2 不是 1.41421356，1/3 不是 0.33333333。
内部加减乘除、比较、判号全部整数运算；唯一浮点出口 `Approximate()` **仅供绘制/日志，不参与判定**。

```cpp
using Int = int64_t;
Int IntMax(), IntMin();                          // 安全上下界
bool AbsI64(Int V, Int& Out);                    // 安全绝对值（防 INT64_MIN 溢出）
bool AddI64(Int A, Int B, Int& Out);             // 安全加法
bool MulI64(Int A, Int B, Int& Out);             // 安全乘法
bool GcdI64(Int A, Int B, Int& Out);             // 最大公约数
bool FactorSquare(Int Radicand, Int& OutCoef, Int& OutRadicand); // 提平方因子 √8→2√2

class FSymNumber {
  static FSymNumber Invalid(), Integer(Int), Fraction(Int Num, Int Den), Sqrt(Int Radicand);
  static FSymNumber Pow(const FSymNumber& Base, int32_t Exponent);
  bool IsValid() const, IsZero() const, IsRational() const;
  int32_t NumTerms() const; Int MaxRadicand() const;
  double Approximate() const;                   // 唯一浮点出口（只用于绘制/日志）
  std::string ToString() const;                 // 如 "1/3 + √2 - 2√5"
  // 运算符 + - * / == != 全部精确
};
int32_t Sign(const FSymNumber&);                // -1/0/+1，整数判定
int32_t Compare(const FSymNumber&, const FSymNumber&);

---

## 2. 物理引擎

### 2.1 力学 `mechanics.h` / `Mechanics`
```cpp
double PendulumPeriodSeconds(double LengthM, double GravityMps2);       // T=2π√(L/g)
double FreeFallDistanceM(double TimeSeconds, double GravityMps2);       // s=½gt²
double FinalVelocity(double V0Mps, double A, double TimeSeconds);       // v=v0+at
double KineticEnergyJ(double MassKg, double VelocityMps);               // E=½mv²
```

### 2.2 声学 `acoustics.h` / `Acoustics`
```cpp
double SpeedOfSoundAirMps(double TemperatureCelsius);                   // 空气声速 ≈331+0.6T
double StandingWaveFrequencyHz(int32_t Harmonic, double LengthM, double SpeedMps, bool BothEndsSame);
double FundamentalFrequencyHz(double LengthM, double SpeedMps, bool BothEndsSame);
double DopplerFrequencyHz(double Fs, double SoundSpeed, double ObserverTowardSource, double SourceTowardObserver);
double SoundIntensityLevelDb(double IntensityWpm2);                     // 10log10(I/I0)
double SoundPressureLevelDb(double PressurePascal);                     // 20log10(P/P0)
double BeatFrequencyHz(double F1, double F2);                           // |f1-f2|
std::string SolverVersion();
```

### 2.3 光学 `optics.h` / `Optics`
```cpp
double VacuumLightSpeedMps();                                           // 299792458
double SpeedInMediumMps(double RefractiveIndex);                        // c/n
double RefractionAngleDeg(double IncidentDeg, double N1, double N2);    // 斯涅尔定律
double CriticalAngleDeg(double N1, double N2);                          // 全反射临界角
double ThinLensImageDistanceM(double FocalLengthM, double ObjectDistanceM);
double ThinLensMagnification(double FocalLengthM, double ObjectDistanceM);
double CauchyRefractiveIndex(double A, double B, double WavelengthMicron); // 色散
double DoubleSlitFringeSpacing(double LambdaM, double ScreenDistM, double SlitSepM);
double DoubleSlitBrightFringePosition(int32_t Order, double LambdaM, double ScreenDistM, double SlitSepM);
double MalusIntensity(double IncidentIntensity, double AngleDeg);       // I=I0cos²θ
double LightTravelTimeSeconds(double DistanceM, double RefractiveIndex); // 1/c 延迟
std::string SolverVersion();
```

### 2.4 电磁 `electromagnetics.h` / `Electromagnetics`，感应 `induction.h` / `Induction`
```cpp
// Induction（部分）
double FaradayEmfVolt(double FluxStartWb, double FluxEndWb, double DeltaSec, int32_t Turns);
double MagneticFluxWeber(double FieldT, double AreaM2, double AngleDeg);
double MotionalEmfVolt(double FieldT, double LengthM, double SpeedMps);
double HallVoltageVolt(double CurrentA, double FieldT, double CarrierDensity, double ChargeC, double ThicknessM);
double WaveLengthM(double FrequencyHz);
```

### 2.5 热学 `thermodynamics.h` / `Thermodynamics`
```cpp
double ConductionPowerWatt(double K, double Area, double HotK, double ColdK, double LengthM);
double ConvectionPowerWatt(double H, double Area, double SurfaceK, double AmbientK);
double ConvectionNextTemperatureK(...);                                 // 半隐式固定步
double BlackbodyEmittanceWpm2(double Emissivity, double TemperatureK);  // σT⁴
double RadiationExchangeWatt(double E, double Area, double T1, double T2);
double LatentHeatJoule(double MassKg, double SpecificLatentHeat);
double TimeToPhaseChangeSeconds(double MassKg, double L, double PowerWatt);
double LinearExpansionM(double L, double AlphaPerK, double DeltaK);
double CarnotEfficiency(double HotK, double ColdK);
bool   IsEfficiencyPhysical(double E, double HotK, double ColdK);
```

### 2.6 相对论 `relativity.h` / `Relativity`
```cpp
double LightSpeedMps(); double Beta(double SpeedMps); double LorentzFactor(double SpeedMps);
double DilatedTimeSeconds(double ProperSeconds, double SpeedMps);        // 钟慢
double ContractedLengthM(double ProperLengthM, double SpeedMps);         // 尺缩
double LorentzTransformTimeSeconds(double LabT, double PosM, double SpeedMps);
double MassEnergyJoule(double MassKg);                                   // E=mc²
double RelativisticDopplerFactor(double RecessionSpeedMps);
double GravitationalRedshift(double MassKg, double RadiusM);
double GravitationalLensingAngleRad(double MassKg, double ImpactParameterM);
```

### 2.7 电路 `circuits.h` / `Circuits`
RC 充电/放电解析式、欧姆定律、功率计算（详见 `circuits.h`）。

---

## 3. 化学引擎

### 3.1 化学 `chemistry.h` / `Chemistry`
```cpp
FBalanceResult Balance(const FReactionTemplate& Reaction);             // 方程配平（线性代数）
double ReactionEnthalpy(const FReactionTemplate& Reaction);            // 生成焓求和
bool   WillProceed(const FReactionTemplate&, double TemperatureK);      // 自发性（ΔG）
std::string DescribeObservation(const FReactionTemplate&);             // 现象描述（数据驱动）
std::vector<FReactionTemplate> BuiltinReactions();
```

### 3.2 原子光谱 `atomic_spectra.h` / `AtomicSpectra`
```cpp
double RydbergConstantPerMeter(int32_t Z);                              // R∞·Z²
double WavelengthNanometer(int32_t Z, int32_t NLow, int32_t NHigh);     // 里德伯公式
double BohrEnergyEv(int32_t Z, int32_t N);                              // -13.6Z²/n²
double TransitionEnergyEv(int32_t Z, int32_t NLow, int32_t NHigh);
std::string LineFamilyName(int32_t NLow);                               // Lyman/Balmer/...
std::vector<std::string> AufbauOrder();                                 // 构造原理顺序
std::string ElectronConfiguration(int32_t Z);                           // 电子排布式
int32_t SubshellCapacity(int32_t L);                                    // 2(2l+1)
int32_t SubshellLFromLetter(const std::string& Letter);
```

### 3.3 量子/轨道 `orbital.h` / `Orbital`
```cpp
int32_t RadialNodes(int32_t N, int32_t L);                              // n-l-1
int32_t AngularNodes(int32_t L);                                        // l
int32_t TotalNodes(int32_t N);                                          // n-1
std::string ShapeId(int32_t L);                                         // s/p/d/f
double RealSphericalHarmonic(int32_t L, int32_t M, double ThetaRad, double PhiRad);
double HydrogenRadialWavefunction(int32_t N, int32_t L, double ROverA0);
double HybridAngleDeg(const std::string& HybridName);                   // sp/sp²/sp³
double ElectronDensity(int32_t N, int32_t L, int32_t M, double R, double Theta, double Phi); // |ψ|²
```

### 3.4 光谱可视化 `spectroscopy.h` / `Spectroscopy`
```cpp
bool IsVisible(double WavelengthNm);                                    // 380-780nm
std::string BandName(double WavelengthNm);
Color WavelengthToRgb(double WavelengthNm);                             // 可见光近似 RGB
std::vector<FElementFingerprint> FingerprintLibrary();                   // 元素特征谱线
double HydrogenTransitionNm(int32_t NLow, int32_t NHigh);
double ScreenYForWavelength(double Nm, double TopPx, double BottomPx);
double SpectrumXForWavelength(double Nm, double LMin, double LMax, double X0, double X1);
```

---

## 4. 地理 / 天文引擎

### 4.1 天文精度 `astro.h` / `Astro`（对照天文年历，12 项自检通过）
```cpp
double GMSTDeg(double JulianDay);                          // IAU1982 格林尼治平恒星时
double GASTDeg(double JulianDay);                          // 真恒星时（含章动）
double RefractionArcmin(double TrueAltitudeDeg);           // Saemundsson 大气折射
double ApparentAltitudeDeg(double TrueAltitudeDeg);        // 视地平高度
double SolarAngularDiameterArcsec(double JulianDay);       // 太阳视直径（近日1951″/远日1887″）
double SolarIrradianceRatio(double JulianDay);             // 1/d²（近远日差 6.9%）
double SolarEclipticLongitudeDeg(double JulianDay);        // 太阳视黄经
double PrecessionLongitudeDeg(double JulianDay);           // IAU1976 总岁差 50.29″/年
double GeocentricLongitudeRateDegPerDay(const FPlanetOrbit&, double JD); // 逆行判据
bool   IsRetrograde(const FPlanetOrbit&, double JD);        // 地心视运动导数<0
std::string SolarTermName(int32_t Index);                  // 24 节气名
double SolarTermJulianDay(int32_t Year, int32_t TermIndex); // 节气儒略日（二分，<0.01日）
double TropicalYearDays(); double J2000JulianDay();
```

### 4.2 行星星历 `ephemeris.h` / `Ephemeris`
```cpp
double EvaluateSeries(const FVsopSeries&, double T);       // Σ Tⁿ·A·cos(B+C·T)
FHelioPosition Heliocentric(const FPlanetVsop&, double JD); // 日心黄经/黄纬/距
double GeocentricLongitudeDeg(const FPlanetVsop& Planet, const FPlanetVsop& Earth, double JD);
double SynodicPeriodDays(double PlanetSemiMajorAu);         // 会合周期
bool   IsAtOpposition(const FPlanetVsop&, const FPlanetVsop& Earth, double JD, double TolDeg=1);
bool   ParseVsopCsv(const std::string&, std::map<std::string,FPlanetVsop>&, std::string& Err);
```
数据：`Content/geo/astronomy/planets/VSOP87-truncated.csv`（真实 IMCCE VSOP87B 截断，每变量每 T 幂取最大 6 项，J2000 误差 <0.05°，17 项自检通过）。

### 4.3 农历 72 候 `calendar.h` / `Calendar`
```cpp
double NextNewMoon(double AfterJulianDay);                 // 合朔（Meeus 摄动项）
FLunarDate JulianDayToLunar(double JD);                    // 公历→农历
int32_t LeapMonthOfYear(int32_t LunarYear);                // 无中气置闰
int32_t PentadIndex(double JD);                            // 0..71
std::string PentadName(int32_t Index);                     // 七十二候名
std::vector<FPentad> MakePentads(int32_t Year);
```

### 4.4 星座 `constellations.h` / `Constellations`
```cpp
ESkyRegion SkyRegionOf(double DecDeg);
bool FindByAbbr(const std::vector<FBrightStar>&, const std::string& Abbr, FBrightStar& Out);
bool FindByChineseName(...);
std::vector<FBrightStar> FilterByRegion(..., ESkyRegion);
std::vector<FBrightStar> BrightestFirst(..., double MaxVmag);
void GalacticCenter(double& OutRaH, double& OutDecDeg);    // Sgr A*
bool ParseJson(const std::string&, std::vector<FBrightStar>&, std::string& Err);
```
数据：`Content/geo/astronomy/constellations.json`（IAU 88 星座 + J2000 亮星，88 项）。

### 4.5 地理查询 `geo_query.h` / `GeoQuery`
```cpp
FSunState GetSun(double JD, double Lat, double Lon, double AltitudeM);
FMoonState GetMoon(double JD, double Lat, double Lon);
double GetSolarElevation(...), GetSolarAzimuth(...);
FKoppenClass GetClimate(double Lat, double Lon);           // 柯本气候带
FTemperatureState GetTemperature(double Lat, double Lon, double JD);
FWindState GetWind(...); FOceanState GetOcean(...); FTideState GetTide(...);
FLightProbeState GetTerrainShadow(const Vec3& LightDir, const FTerrainProbe&);
```

---

## 5. 游戏逻辑核心（纯 std）

| 库 | 函数 | 功能 |
|---|---|---|
| `particles.h` / `Particles` | `CheckCoverage`, `CanTrigger`, `ScalabilityCap`, `KindTag`, `ParseConfig` | 四类粒子、部位覆盖校验（禁止只冒触碰点）、同屏上限 |
| `doors.h` / `Doors` | `Register`, `TryGet`, `CanTraverse`, `GetPortalCount` | 门注册校验、通行判定 |
| `worlds.h` / `Worlds` | `TryGetWorld`, `Validate` | 世界查找、校验 |
| `routing.h` / `Routing` | `OpenWorld` | 山河卷只进下世界、meta 禁入 |
| `time.h` / `Time` | `SetTimeAnchor`, `Advance`, `SetPaused` | 儒略日锚点、固定步推进 |
| `zones.h` / `Zones` | `RegisterZone`, `RequestPreload`, `CancelPreload`, `GetNeighbors` | 邻接拓扑预加载 |
| `types.h` / `Types` | `ToSlug`, `ParseWorldType/DoorKind/CardCode/GeoProfile` | 枚举↔slug |

---

## 6. 验证方式（可复现）

```bash
# 1. 零 UE 依赖门禁 + 26 个头独立编译
python tools/scripts/check-std-calclibs.py

# 2. 各领域数值自检
python tools/scripts/check-astro-precision.py       # 12/12
python tools/scripts/check-calendar.py              # 6/6
python tools/scripts/check-ephemeris.py             # 17/17
python tools/scripts/check-particle-config.py
python tools/scripts/check-decoupling.py

# 3. 独立 C++ 测试（不链接 UE）
g++ -std=c++17 -I Source/ThirdParty/SciCore tools/calclib-tests/test_sym.cpp -o /tmp/t && /tmp/t
g++ -std=c++17 -I Source/ThirdParty/SciCore tools/calclib-tests/test_mechanics.cpp -o /tmp/t && /tmp/t
g++ -std=c++17 -I Source/ThirdParty/SciCore tools/calclib-tests/test_constellations.cpp \
    Source/ThirdParty/SciCore/constellations.cpp -o /tmp/t && /tmp/t Content/geo/astronomy/constellations.json
```

## 7. 边界

- 本库**只含计算/判定逻辑**，不含 Actor/Widget/Subsystem/反射宏，不链接 UE 库；
- UE 侧旧库（`Source/gewushanhe/public/{core,lab,ggbport,environment}`）仍用 UE 类型，
  保留给既有调用点；新计算逻辑直接用本库（include `Source/ThirdParty/SciCore/*.h`）；
- 数据资产在 `Content/geo/...`、`Content/fx/`，均为公开数据/原创配置，标注来源与版本。


---

## 8. 补充库（地形/气候/形态/科普）

### 8.1 地形 `terrain.h` / `Terrain`（需求 8.A.4，WGS84）
```cpp
double RadiusAtLatitudeM(double LatDeg), HorizonDistanceM(double ObserverAltM, double LatDeg);
double CurvatureDropM(double DistanceM, double LatDeg);
Vec3 GeodeticToEcef(double LatDeg, double LonDeg, double AltM);          // 右手系 ECEF
Vec3 ToLocalEnu(double Lat, double Lon, double Alt, double OriginLat, double OriginLon, double OriginAlt);
bool SampleElevation(const FDemGrid&, double Lon, double Lat, double& OutAltM); // 双线性
double SlopeDegrees(const FDemGrid&, int32_t X, int32_t Y);
double LocalReliefM(const FDemGrid&, int32_t Cx, int32_t Cy, int32_t RadiusCells);
bool ParseDemCsv(const std::string&, FDemGrid&, std::string& Err);
```

### 8.2 气候数据 `climate_data.h` / `ClimateData`（需求 8.A.5-8.A.8）
```cpp
std::string GuessKoppenCode(double Lat, double MeanTempC, double RainMm);
bool FindZone(..., const std::string& Code, FKoppenZone& Out);
std::vector<FOceanCurrent> CurrentsByType(..., const std::string& Type);
bool FindMonsoon(..., const std::string& Region, FMonsoon& Out);
bool ParseKoppen/ParseCurrents/ParseMonsoons(...);
```
数据：`Content/geo/climate/{koppen-zones,ocean-currents,monsoon-config}.json`（15 带/10 洋流/5 季风，公开分类数据）。

### 8.3 形态差异 `morphology.h` / `Morphology`（验收5）
```cpp
bool HasRealChange(const FPartChange& Part);   // 必须有 SM/Material/Skeleton/BoneMask 实体变更
void CountChanges(const FMorphConfig&, int32_t& OutChanged, int32_t& OutTotal);
bool ValidateMb(const FMorphConfig&, std::string& Err); // MB 部分变部分留，禁止 UI 伪装
std::string CodeSlug(ECardCode); ECardCode CodeFromSlug(const std::string&);
```
数据：`Content/main/card/morphology-config.json`（3 张示例卡：MB/AS/NO）。

### 8.4 动物科普 `encyclopedia.h` / `Encyclopedia`（验收10）
```cpp
bool FindEntry(..., const std::string& Id, FEntry& Out);
std::vector<FEntry> ByKoppen(..., const std::string& Zone);
std::vector<FEntry> ByExperiment(..., const std::string& ExperimentId);
bool ValidateEntry(const FEntry&, std::string& Err);   // 必须已审核+有分布+柯本带
bool ParseJson(...);
```
数据：`Content/main/card/encyclopedia.json`（5 条已审核，真实分布+柯本带+实验联动）。
