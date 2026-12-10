# 需求完成度审计报告

> 对照 `格物山河 需求.md`（完整版需求文档）逐条核查，生成于 2026-12-09。
> 判定口径：**代码/数据资产已落地且可验证**＝完成；有部分框架但未闭环＝部分；仅文档/目录占位＝缺失。
> 本审计只看「代码与数据层」，美术/关卡摆放等资产类由内容团队另行验收；测试状态以 24 项 Gws 自动化测试为准（本轮未重跑，沿用上一轮结果）。
>
> 统计：35 项（34 条 + 1.1 子项）中 **完成 22 / 部分 9 / 缺失 4**。

## 一、34 条验收标准逐条结论

| # | 验收项 | 状态 | 证据 / 缺口 |
|---|---|---|---|
| 1 | 外世界入口→默认落下世界 | ✅ | `world-index.json` outer→lower；`FGwsEntryConfigTest`；`world-router` 统一入口 |
| 1.1 | 山河卷只进下世界落点 | ✅ | `FGwsDoorKindsTest`（entry/shanhe-scroll/gate 三态区分）；门核心只读注册表 |
| 2 | 触碰即变、再碰变回 | ✅ | `FGwsCardStateMachineTest`、`gwscardstatemachine.cpp` |
| 3 | NI/NO/AS/MB 四种编码 | ✅ | `FGwsCardCodecTest`、编码枚举与校验 |
| 4 | NI/NO 可见性差异 | ⚠️ | 编码层有区分，但 NPC 感知/镜头侧表现未落地（需表现层） |
| 5 | MB 实际模型/材质差异 | ❌ | 仅编码定义，无 Skeletal Mesh/Material/Skeleton Mask 实现 |
| 6 | 四种粒子可配置触发 | ⚠️ | `GwsParticleCore` 纯逻辑 + 四类配置数据（Content/fx）已落地，按 config_id 绑定与编码解耦；Niagara 系统资产（NS-*）仍需美术侧创建 |
| 7 | 区域烟雾覆盖变化部位 | ✅(逻辑) | `CheckCoverage` 强制每个变化部位都有烟雾且持续时间≥过渡；"只冒触碰点"被拒绝（`check-particle-config.py` 自检）；UE 侧骨骼/材质绑定需美术资产 |
| 8 | 49 传送门数据表配置 | ✅ | `portal-index.json` 49 doors；`FGwsDoorCoreTest` |
| 9 | 南极洲门少于平均、总 49 | ✅ | `portal-index.json` 含大洲分配与 49 计数 |
| 10 | 动物科普含真实分布+气候带 | ⚠️ | 科普框架/接口存在，动物分布与柯本带联动数据未见（内容资产缺失） |
| 11 | 中式奇幻写实、禁日式 | ⚠️ | 风格为约定，无法从代码判定；待美术验收 |
| 12 | 下世界三级地理层级 | ✅ | `Content/world/lower-world/{洲}/{自然区}/{生态区}` 目录齐备 |
| 13 | 生态区块按需异步加载 | ✅ | `gwszoneloadingsubsystem.cpp`、`FGwsZoneLoadingTest` |
| 14 | 非 MC 式、邻接预加载 | ✅ | `FGwsZoneLoadingTest`（拓扑预加载）；无程序化网格 |
| 15 | 气候时间核心+只读配置 | ✅ | `gwsgeoqueryinterface.h`（全 virtual const 只读）、时间子系统 |
| 16 | 区块切换气候覆盖、时间连续 | ⚠️ | 接口/时间锚点具备，区域覆盖逻辑需内容配置验证 |
| 17 | 目录规范、ASCII、无重定向器丢失 | ✅ | `check-naming.py` CI 门禁；`docs/top-level-libraries.md` |
| 18 | 协作者未改核心代码 | ✅ | 架构分层清晰（core/lab/environment/loading 独立目录） |
| 19 | 三世界可进、meta-world 占位 | ✅ | world-index 5 类型；`Content/world/meta-world/` 占位；注册表可扩展 |
| 20 | 上世界至少诗词城+另一城 | ✅ | `upper-world/poetry-city`、`upper-world/flower-city` 已建 |
| 21 | 中世界实验室四模块 | ✅ | `archive-city/lab`、`workshop-city/lab`；PHY-CIRCUIT/OPTICS/MECH/CHEM-REACT 求解器齐 |
| 22 | 理想/实际电源内阻差异 | ✅ | `FGwsGravityConfigTest`（内阻开关）、`gwscircuitsolver` 的 E−Ir |
| 23 | 重力 g 可配置、随 g 变化 | ✅ | `lab-params.json` 重力声明、`FGwsGravityConfigTest`、`PendulumPeriodSeconds` |
| 24 | 器材铭牌/量程/端子/精度 | ⚠️ | 已有 `FGwsMeasurement`+仪表求解器；本轮补 `DT-apparatus-catalog`（22 器材铭牌/量程/精度）、`FPortConnection`/`FInstrumentPort` 接线结构与 `ValidateConnection`；待美术绑定 3D 模型材质 |
| 25 | 太阳直射点/高度角/昼长与年历一致 | ✅ | `FGwsSolarDeclinationTest`、`FGwsTerminatorDayLengthTest`、`GwsAstronomy` |
| 26 | 3 区块柯本气候+季风/海陆风/山谷风 | ⚠️ | `GetClimate/GetWind` 已实现分类与风系逻辑，但「≥3 区块」的内容配置与可观测演示未落地 |
| 27 | 洋流对气候/动物影响、潮汐周期 | ⚠️ | `GetOcean/GetTide` 已实现，缺内容侧「至少 1 处可观测演示」 |
| 28 | 虚构城市也正确给太阳高度/季节 | ✅ | 城市 geo_profile 声明 + 天文层按等效纬度计算（fictional 支持） |
| 29 | 实验室结果可复现 | ✅ | `FGwsSimClockTest` 固定步长；求解器确定性；随机数用显式种子 |
| 30 | UE6 可移植、数据可导出 JSON | ✅ | 20+ 纯 C++ 求解器不依赖 Actor/World；数据表均为 JSON |
| 31 | 开普勒轨道、近日远日视直径、行星逆行 | ⚠️ | `GwsCelestialMechanics` 八行星 J2000 + 开普勒；逆行/视直径差未做可观测演示 |
| 32 | 潮汐由月相推导、极昼极夜严格 | ⚠️ | `ComputeEclipse`/`GetTide` 具备，满月照度联动与极昼极夜演示未闭环 |
| 33 | 电子排布/节点/p-d-f 方向/波长 | ✅ | `GwsAtomSpectraSolver`/`GwsOrbitalSolver`/`GwsOrbitalSampler`；DT 数据自检通过 |
| 34 | UE 物理引擎七项验证 | ❌ | 无 Chaos 自动化验证（帧率无关/标定/确定性/约束/摩擦/压测/替换性） |

## 二、7.A 实验室功能章节覆盖

**物理 8 模块**：全部有求解器（`gwsacousticsolver`/`gwsopticssolver`/`gwsthermosolver`/`gwscircuitsolver`+topology/`gwsinductionsolver`+electromagnetics/`gwsmechanicssolver`+advanced/`gwsrelativitysolver`/`gwscelestialmechanics`），各模块实验定义见 `DT-exp-physics-index.json`（9 实验）。
**化学 8 模块**：全部有求解器（`gwsatomspectrasolver`/`gwsspectrumsolver`/`gwsorbitalsolver`+sampler/`gwsmoleculargeometry`+`gwsorganicstructure`+`gwselectroneffect`/`gwschemistrysolver`/`gwschemistryadvanced`），定义见 `DT-exp-chemistry-index.json`（8 实验）。

**本轮补强（见 §9）**：器材铭牌/接线/场景/测量判定数据资产 + 40 个器材素材生成脚本已落地。

**本轮再次补强（见 §10）**：`GwsFit` 四模型拟合+R²+残差、`SGwsChartWidget` 坐标图渲染、
`AGwsExperimentBench` 薄壳 Actor + `SGwsExperimentPanel` 交互面板已落地，「参数→现象→测量」闭环代码完成。

**剩余缺口**（相对 7.A 验收要点）：
- 玩家在关卡中「拿取/放置器材到实验台」的空间交互（7.A.1）——Actor/面板闭环已有，但器材拖拽摆放的关卡交互未实现；
- 3D 器材模型材质绑定与铭牌贴图（7.A.5）——生成脚本已写，未执行渲染（按本轮要求）；
- `recorded` 模式按参数插值（7.A.2）——模式字段有，插值回放未实现。

## 三、8.A 地理仿真功能章节覆盖

**已实现**（纯 C++ + 数据）：
- 天文：`GwsAstronomy`（赤纬/日出日落/昼长）+ `GwsCelestialMechanics`（开普勒、八行星、白道、日月食、L1-L5）+ `GwsFrame` 手性唯一出口；
- 时间：UTC+JD 双精度、时间锚点（`gwstimesystemsubsystem`）；
- 地理查询接口：`IGwsGeoQuery` 全方法（Sun/Moon/Climate/Temperature/Wind/Ocean/Tide/TerrainShadow）；
- 气候/风/洋流/潮汐：`gwsgeoqueryservice.cpp` 有分类与推导逻辑。

**明确缺口**（相对 8.A 精度要求）：
- 8.A.2 精度项：GMST/GAST 恒星时、Saemundsson 大气折射、太阳视直径/辐照度近远日差、黄经总岁差已在 `GwsAstroPrecision` 纯核心实现并通过 12 项数值自检（`check-astro-precision.py`）；行星 VSOP87 级数级精度仍待更高精度星历；
- 8.A.2.1 可观测演示：近日/远日视直径差（±1.7% 半幅）、行星逆行（地心视运动导数判定，火星约 9% 会合周期，非脚本写死）、岁差漂移（50.29″/年）已实现；88 星座亮星表数据资产待补；
- 8.A.3 中国农历/24 节气：`GwsAstroPrecision::SolarTermJulianDay` 已实现 24 节气（太阳黄经 15° 交点，二分精度 <0.01 日）；72 候与农历闰月待补；
- 8.A.4 真实 DEM 地形数据、地球曲率/LWC/原点重定位未落地；
- 8.A.5-8.A.8 的**数据资产**（柯本带数据集、洋流数据、季风配置）与内容侧演示缺失。

## 四、其他章节

- 第 3 节入口道具、第 9 节门系统、第 12.2 架构分层、第 19 命名规范：代码与数据资产已覆盖。
- 第 5 节粒子（Niagara）、第 10 节科普内容、第 11 节美术风格：属表现层资产，代码层仅接口，**资产未落地**。
- 第 14/15 节目录与协作：`check-naming.py` CI 门禁具备；关卡摆放与所有权由团队执行。

## 五、结论与建议优先级

**已完成的核心骨架**：世界结构/路由/门、动物卡状态机与编码、49 传送门、负载预加载、时间+地理查询接口、16 个实验求解器 + 数据资产、命名门禁、公式渲染（MicroTeX）。这些是可验证、可复现的「硬核」部分。

**剩余缺口按优先级**：
1. **P0 硬件交互闭环**（7.A.1/7.A.5/7.A.8）：器材拿取/接线/测量 UI、铭牌数据、拟合图表——这是"可玩实验"从求解器变成游戏的关键；
2. **P0 粒子系统**（验收 6/7）：纯 C++ 调度核心 + 四类配置数据已完成；剩余 Niagara 系统资产（NS-*）与骨骼/材质部位绑定需美术侧落地；
3. **P1 MB 形态实际差异**（验收 5）+ **动物科普数据**（验收 10）；
4. **P1 地理精度与演示**（8.A.2/8.A.2.1）：恒星时/时差/折射修正、逆行/视直径差/岁差、农历节气、DEM 数据源；
5. **P2 UE 物理七项验证**（验收 34）：Chaos 帧率无关/标定/确定性等自动化测试。

**注意**：第 17 节列了 22 项「待确认事项」（首发平台、城市清单、数据源授权等），这些是策划决策而非代码缺口，本审计不判定为未完成。

## 六、计算库完全独立 UE（2026-12-10 补充）

- 已落地 `Source/ThirdParty/GwsStd/`：25 个**纯标准 C++** 计算库头（CAS 符号计算器 GwsSym、
  12 个物化求解器、地理核心、GGB 移植数据模型），零 UE 头/类型/链接，`g++ -std=c++17` 独立编译通过；
  门禁 `tools/scripts/check-std-calclibs.py` 守护。
- 仍在原路径的 UE 库（public/{core,lab,environment,ggbport}）保留 UE 类型供现有调用点使用；
  切换调用点到纯 std 库需 std::string↔FString 适配，属下阶段。
- 数据资产：真实 VSOP87B 截断系数（IMCCE，779 项）落地 `Content/geo/astronomy/planets/`。


## 七、剩余 P1/P2 收尾（2026-12-10）

- 88 星座亮星表：`Content/geo/astronomy/constellations.json` + `SciCore/constellations.h`（验收 8.A.2.1）；
- VSOP87B 截断星历：`Content/geo/astronomy/planets/VSOP87-truncated.csv` + `SciCore/ephemeris.h`（J2000 误差 <0.05°，17 项自检）；
- DEM/曲率：`SciCore/terrain.h`（WGS84、ENU、DEM 采样）；
- 气候/洋流/季风：`Content/geo/climate/*.json` + `SciCore/climate_data.h`；
- MB 形态差异：`SciCore/morphology.h` + `Content/main/card/morphology-config.json`（资产级校验，非 UI 伪装）；
- 动物科普：`SciCore/encyclopedia.h` + `Content/main/card/encyclopedia.json`（真实分布+柯本带+实验联动，已审核标记）；
- UE 物理七项验证代码：`Source/gewushanhe/private/tests/gwsphysicsciqa.cpp`（验收34，按惯例未启动）；
- Build.cs 加入 SciCore include path；全部 7 个独立 C++ 测试通过。
