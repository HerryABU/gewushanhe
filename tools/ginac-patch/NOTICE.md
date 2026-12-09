# 许可证声明 / NOTICE

## 本仓库的补丁代码

`tools/ginac-patch/` 中的格物山禾新增与修改代码（`gwsalg.h`、`gwssymbolicapi.h`、
各 `*.patch`、探针）采用 **AGPL-3.0-or-later**，与项目根目录 `LICENSE` 一致。

## 上游依赖

| 组件 | 版本 | 上游许可证 | 依据 |
|---|---|---|---|
| GiNaC | 1.8.10 | **GPL-2.0-or-later** | 源码头部原文：“either version 2 of the License, or (at your option) any later version”；`COPYING` 为 GPLv2 |
| CLN | 1.3.7 | **GPL-2.0-or-later** | FSF 软件目录标注 “GPLv2orlater”；Guix 包标注 `GPL 2+`；`COPYING` 为 GPLv2 |
| GMP | 6.x | **LGPL-3.0-or-later** | 随 MSYS2 `ucrt64` 提供的系统开发库，动态/静态链接均满足 LGPL |

## 为什么可以升级到 AGPL-3.0

1. GiNaC 与 CLN 都明确授予 “GPL v2 **或更高版本**”，因此可选择 **GPL-3.0**。
2. GPLv3 §13 允许把 GPLv3 代码与 AGPLv3 代码合并为单一作品并传播；
   AGPLv3 §13 对网络交互提出额外要求，整个合并作品按 **AGPL-3.0** 提供。
3. 因此本补丁作为 GiNaC 的派生作品，连同本项目其余部分一并以 **AGPL-3.0-or-later** 提供。

## 保留上游声明

以下版权声明原样保留，不因补丁而失效：

```
GiNaC Copyright (C) 1999-2026 Johannes Gutenberg University Mainz, Germany
CLN   Copyright (c) Bruno Haible 1988-2024
      Copyright (c) Richard Kreckel 2000-2024
      Copyright (c) Alexei Sheplyakov 2008-2010
```

上游许可证全文：`Saved/symeval/pristine/ginac-1.8.10/COPYING`（GiNaC，构建中间产物，不入版本库）、
`https://www.ginac.de/` 与 `https://www.ginac.de/CLN/`（CLN）。
本项目分发时应随附 GPLv2、GPLv3、AGPLv3、LGPLv3 的许可证文本。

## 边界提醒

本补丁库目前**只作离线对照/独立进程**，没有链接进 UE 模块（MSVC 与 GCC 的 C++ ABI
不相容，CLN 的 MSVC 移植链未解）。许可兼容性结论仅针对「若分发该补丁库或其派生作品」，
不代表它已经进入游戏发行包。
