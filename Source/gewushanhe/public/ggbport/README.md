# GGB Java → C++ 移植（进行中）

> 本目录（`Source/gewushanhe/public|private/ggbport/`）承载从 GeoGebra 上游 Java 源码移植到 C++ 的代码。
> 放在主模块源码树内，由 UBT/MSVC 现场编译，`GEWUSHANHE_API` 宏直接可用（不建独立模块）。
> 状态：**源码拉取中，尚未写入移植代码**。本文件先固化许可证边界与移植纪律，避免后续踩坑。

## 1. 许可证边界（已核实官方来源）

| 项 | 结论 | 依据 |
|---|---|---|
| GeoGebra 源码许可证 | **EUPL-1.2** | geogebra.org/license |
| EUPL → AGPL 兼容性 | **outbound 兼容** | EUPL v1.2 Appendix 列出 AGPLv3；Joinup FAQ："you may distribute under the AGPL a larger derivative work integrating components covered by the EUPL and by the AGPL" |
| 可移植部分 | **源码**（代码结构、算法、数据模型） | EUPL 授予使用/修改/分发权，无商业限制 |
| 不可移植部分 | 安装包、界面素材、语言文件、品牌/商标 | GeoGebra 非商业许可 / CC BY-NC-SA 4.0 |
| 本项目整体 | AGPL-3.0-or-later | 合并后的更大作品按 AGPL 分发（outbound 兼容允许） |

**移植纪律（硬性）**：
1. 每个移植文件保留上游 EUPL 版权头 + 本项目的 AGPL SPDX，并标注来源路径与上游 commit；
2. 不复制任何 `.png`/`.svg`/语言文件/品牌资源；只搬代码逻辑；
3. 结构允许变（Java 类 → C++ struct/namespace），但算法语义必须可对照；
4. 不引入 Giac（GPLv3-only，15 万行 + 多依赖）；CAS 需求由 GwsSym + 补丁版 GiNaC 覆盖。

## 2. MSVC / GCC 红线（重申）

- 本目录代码**全部由 MSVC 在 UE 模块内现场编译**，不链接任何 `.a`/`.so`/`.dll`（尤其不能混 GCC 产物）；
- 逐个文件核对 UE5 API：`FMath::Log10`/`IsInf` 不存在（用 `LogX`/`!IsFinite`）、TMap 无花括号初始化、PI 是 float 宏；
- 匿名 namespace 辅助函数加 `GwsGgb*` 前缀，避免 unity blob 合并重名；
- 坐标右手系，手性转换只经 `GwsFrame::LeftHandedPosition`（位置）/ `LeftHandedDirection`（方向）。

## 3. 分阶段路线

| 阶段 | 内容 | 验收 |
|---|---|---|
| P0 | 源码取证：拉取上游、确认 license 头、锁定 commit | 本目录有可对照的上游源码快照 |
| P1 | 数据模型：GeoElement → C++ struct（点/线/圆）、Construction 容器 | 与 GGB XML 元素一一对应 |
| P2 | 表达式解析：GParser 词法/语法 → C++（复用 GwsExpressionTranslator 的确定性要求） | 解析 GGB 表达式字符串可求值 |
| P3 | 依赖图与动态行为：并入 GwsDynamicGeometry 的 DAG | 动点/滑动条联动可对照 |
| P4 | 格式兼容：.ggb = ZIP + geogebra.xml → 载入 C++ 构造 | 能打开示例 ggb 并重建对象 |

当前进度：
- **P0 完成（取证）**：通过 GitHub API 取回上游许可证头原文、`Construction.java`、
  `GeoElement.java`、`GeoClass.java`、`GParser.java`、`FunctionParser.java`，锁定 commit `1c327959`。
  完整仓库克隆在代理下 RPC 中断（2.1GB），但 API 逐文件取证足够支撑 P1-P4。
- **P1 完成**：GeoClass 枚举、GeoElement 数据模型、FGgbConstruction 容器（label 索引 + 依赖边注册）。
- **P2 完成**：GGB 表达式解析子集（四则/幂/一元/括号/函数/变量符号表，递归下降），
  `GgbExpression.h/.cpp`；语义自检 8/9 通过（第 9 项 FAIL 是 Python `^` 为异或所致，C++ 右结合正确）。
- **P3 待定**：GwsDynamicGeometry 的 DAG 与本移植的衔接（两者并存，评估合并时机）。
- **P4 部分完成**：`GgbXmlReader` 解析 geogebra.xml 的 element/coords/command（纯字符串、无第三方库）；
  **ZIP 解压未实现**——调用方需先用 UE 内置压缩能力解出 geogebra.xml 再传入（见下）。

### ZIP 解压接入说明（P4 剩余）
`.ggb` 是标准 ZIP。UE5 提供 `FCompression::UncompressMemory(COMPRESS_ZLIB, ...)`（`Misc/Compression.h`），
但需自行定位 central directory 取 `geogebra.xml` 条目；本移植不引第三方 ZIP 库，
留作调用方用引擎能力或编辑器侧预处理。当前 `ParseGeogebraXml` 接受**已解压的 XML 文本**。

每个移植文件保留 EUPL 头 + AGPL SPDX + 来源标注（XML reader 只兼容公开格式、无 GGB 代码）。

许可证声明见 `NOTICE.md`。

## 4. 与 GwsDynamicGeometry 的关系

`Source/gewushanhe/public/geo/gwsdynamicgeometry.h` 是纯自研教学子集；本目录是**严格意义上的移植**，
两者并存：前者交付快、可复现；后者用于对齐 GGB 语义与格式兼容。移植代码成熟后再评估是否合并。
