# 平台兼容性与运行时依赖

> 实测结论，基于 UE 5.8.4 + MSVC 14.52 工具链 + Inno Setup 6 安装包。

---

## 1. Windows 10 / 11：完全支持

安装包当前的最低系统要求：

```
MinVersion=10.0.17763    ; Windows 10 1809
ArchitecturesAllowed=x64os
```

这对应 Windows 10 1809（build 17763）及更高版本，Windows 11 全部涵盖。实测在 Win10/11 上：

- 静默安装退出码 0，主程序、5 个 pak、AGPL 许可证、卸载器齐全
- 安装版直接打开天文关卡，`actors=96 path=25 dir=8 sunpath=1`
- 静默卸载 `Removed all? Yes`

## 2. Windows 7：**不支持，且无法通过设置绕过**

实测结论与原因：

| 限制 | 说明 |
|---|---|
| 引擎层 | UE 5.8 自身要求 Win10 1809+，这是 Epic 官方支持基线 |
| 渲染层 | 项目配置为 `DefaultGraphicsRHI_DX12` + `PCD3D_SM6`（Shader Model 6），DX12/SM6 在 Win7 上不存在 |
| 运行库 | MSVC 14.50 VC++ Redistributable 不支持 Win7 |
| D3D | Win7 最高 D3D11 / SM5，无法运行 SM6 shader |

**结论**：把 `MinVersion` 改成 6.1 只会让安装器允许装，但运行必然失败（缺 DX12/SM6）。这不是打包配置问题，是引擎与渲染管线的硬限制。

如果确实需要覆盖 Win7，只有两条路，都不是简单配置能解决的：

1. 降级到 UE 4.27（支持 Win7 + DX11），并切换 RHI 到 `PCD3D_SM5`，重做全部 shader 与材质兼容性
2. 用专门的 Win7 兼容层方案（非官方，风险高）

**建议**：维持 Win10 1809+，不为 Win7 做特殊分支。

## 3. Linux：当前环境**无法打包**

实测命令：

```powershell
RunUAT.bat BuildCookRun -platform=Linux -skipbuild -cook -MapsToCook=/Game/geo/astronomy/sun-earth/L-sun-earth -stage -pak -archive
```

失败日志（明确原因）：

```
LogTargetPlatformManager: Failed to SetupSDK for platform 'Linux'
LogTargetPlatformManager: Error: Invalid target platform specified (Linux).
Available = { Windows, WindowsEditor, WindowsServer, WindowsClient }
BUILD FAILED (ExitCode=25)
```

**根因**：引擎装了 `UnrealEditor-LinuxTargetPlatform.dll`，但缺 Linux 交叉编译 SDK（cross-compile toolchain）。配置里虽有 `[/Script/LinuxTargetPlatform.LinuxTargetSettings]`（`SF_VULKAN_SM6`），但 SDK 未安装，UE 根本不认 Linux 平台。

**要发 Linux 包需要**：

1. 安装 UE 的 Linux Cross-Compile SDK（Epic 官方提供，需按引擎版本匹配，通常放在 `Engine/Build/BatchFiles/Linux` 或通过 Setup 脚本拉取）
2. 项目需启用 Vulkan SM5/SM6（配置里已有 `SF_VULKAN_SM6`，方向正确）
3. 重新 `BuildCookRun -platform=Linux`，产物为 tar.gz（不是 .exe）

这一步目前没做，因为缺 SDK 且需要额外下载安装。**当前只能出 Windows 包。**

## 4. 运行时依赖：VC++ Redistributable 已嵌入

UE 5.8 由 MSVC 14.50 工具链构建，目标机必须装对应版本的 VC++ 2022 Redistributable (x64)。安装包已处理：

- 随包携带 `vc-redist.x64.exe`（14.50.35719.0，17.7 MB）到 `{app}\redist\`
- `PrepareToInstall` 阶段检测注册表：遍历卸载注册表，找 `Visual C++ 2022 X64` 且 minor version ≥ 30（VS2022 工具链）
- 未装则静默安装（`/install /quiet /norestart`），退出码 0 / 3010（需重启）/ 1638（已装更高版本）都视为成功
- 检测逻辑不硬编码 GUID（微软每版 GUID 不同），按 DisplayName 遍历

实测：本机已装 14.52.37029，安装器正确识别并跳过重复安装，退出码 0。

**结果**：安装包从 325 MB 增至 **341.7 MB**，换来的是干净 Windows 上无需手动装运行库即可启动。

## 5. 可分发产物清单

| 产物 | 路径 | 说明 |
|---|---|---|
| 安装向导单一 exe | `Saved/Packages/installer/RealmOfObservation-0.1.0-x64.exe` | 341.7 MB，含 VC redist |
| 绿色版目录 | `Saved/Packages/Windows/` | 解压即玩，约 1 GB（含 356 MB PDB，可删） |
| 安装器脚本 | `tools/installer/build-installer.iss` | 可复现构建 |
| 中文语言包 | `tools/installer/chinese-simplified.isl` | 本地派生，无外部依赖 |
| VC redist | `tools/installer/vc-redist-x64.exe` | 18 MB，随源码分发以便重建安装包 |

重建命令：

```powershell
& "C:\Users\QBZ95\AppData\Local\Programs\Inno Setup 6\ISCC.exe" "tools\installer\build-installer.iss"
```
