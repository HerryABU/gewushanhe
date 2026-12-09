# GeoGebra → C++ 移植：许可证声明

## 上游

| 项 | 值 |
|---|---|
| 项目 | GeoGebra（https://www.geogebra.org） |
| 仓库 | https://github.com/geogebra/geogebra |
| 锁定 commit | `1c32795973eaa1a774ed7063640e86f643069231`（2026-12-08，5.4.940.0） |
| 上游许可证 | **EUPL-1.2** |
| 版权 | Copyright (c) GeoGebra GmbH, Altenbergerstr. 69, 4040 Linz, Austria |

上游源码头原文（已逐字保留在每个移植文件顶部）：

> This file is licensed by GeoGebra GmbH under the EUPL 1.2 licence and
> may be used under the EUPL 1.2 in compatible projects (see Article 5
> and the Appendix of EUPL 1.2 for details).
>
> Note: The overall GeoGebra software package is free to use for
> non-commercial purposes only.

## 为什么可以并入本项目（AGPL-3.0-or-later）

1. EUPL v1.2 Appendix "Compatible Licences" 明确列出 **GNU Affero General Public License (AGPL) v.3**。
2. Joinup（欧盟委员会官方许可门户）FAQ 原文：
   "you may distribute under the AGPL a larger derivative work integrating components
   covered by the EUPL and by the AGPL"。
3. 这是 **outbound 兼容**：合并后的更大作品整体按 AGPL-3.0 分发；不是把 EUPL 代码重新授权，
   上游 EUPL 声明必须保留（本目录每个文件已保留）。
4. 因此本项目整体 `LICENSE`（AGPL-3.0-or-later）覆盖合并作品，符合 EUPL Article 5。

## 移植边界（硬性）

**已移植**：源码中的算法语义与数据结构（GeoClass 枚举、GeoElement 数据模型字段）。
**未移植、不得复制**：
- GeoGebra 安装包、界面素材、图标、语言文件、品牌/商标（受 GeoGebra 非商业许可 / CC BY-NC-SA 4.0 约束）；
- 完整 Java 类正文中的 UI/渲染/动画代码（无必要且大幅增加衍生面）；
- Giac JNI 绑定（Giac 为 GPLv3-only，项目不使用）。

**改动声明**：每个移植文件顶部标注 `Ported-from` 上游路径与 commit；
C++ 结构体对 Java 类做了值语义化精简（见各文件注释），算法语义保持一致。

## 纪律

- 本目录代码全部由 MSVC 在 UE 模块内现场编译，不链接任何 GCC 产物；
- 手性转换只经 `GwsFrame`（位置用 `LeftHandedPosition`，方向用 `LeftHandedDirection`）；
- 禁止把 GeoGebra 的素材/品牌带入 `Content/`。
