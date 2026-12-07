# 素材来源与版本控制约定

> 后期所有推送遵守此约定：**脚本入库，生成物不入库，下载素材记地址**。

---

## 1. 生成素材：只推 `.py`，不推模型

本项目大部分场景素材由 `tools/scripts/*.py` 用 UE Geometry Scripting / PythonScriptPlugin 程序化生成。这些 `.uasset` / `.umap` 是**派生产物**：

- **入库**：生成脚本 `tools/scripts/gen-*.py`、`fill-*.py`、`import-*.py`
- **不入库**：脚本生成的 `Content/models/**` StaticMesh、材质、关卡资产

理由：

1. 生成脚本是真相源，资产可由脚本在任何机器上重建
2. 二进制资产让仓库膨胀（本项目单个 `.ucas` 就 230 MB）
3. 避免"改了脚本却忘了重新生成资产"导致的不一致

当前受此约束的生成脚本：

| 脚本 | 生成物 |
|---|---|
| `gen-lab-instruments.py` | 物理/化学器材 StaticMesh（斜面、极板、试管、烧杯、导管等） |
| `gen-lab-model.py` | 电阻箱 PoC（已被上面脚本覆盖） |
| `fill-special-levels.py` | 天文三关卡场景 + 共享材质 + 行星材质 |
| `fill-world-levels.py` | 各入口关卡的草地、天空、传送门、标识 |
| `create-daynight-material.py` | 昼夜 shader 材质 |
| `configure-entry-maps.py` / `create-entry-maps.py` | 入口关卡资产 |

**重建流程**：clone 仓库后，按顺序用 `UnrealEditor-Cmd -run=pythonscript -script=<py>` 跑上述脚本，即可重建全部场景。

## 2. 下载素材：在 `.py` 里记录来源地址

外部下载的素材（贴图、音频、模型）不直接把二进制推入仓库，而是：

1. 下载地址（URL）写在对应导入脚本的**注释头部**
2. 记录原始作者/许可证
3. 脚本负责从 `SourceAssets/` 读取并导入 UE

示例（`import-planet-textures.py` 现状）：

```python
"""Import public planet textures ...

Source textures come from the three.js example texture set (NASA public-domain
imagery): earth_atmos_2048.jpg and moon_1024.jpg, stored under SourceAssets.
"""
# (source file, destination texture asset, destination material asset)
JOBS = (
    ("earth_atmos_2048.jpg", "T-earth-albedo", "M-astro-earth-textured"),
    ("moon_1024.jpg", "T-moon-albedo", "M-astro-moon-textured"),
)
```

**改进要求**：把上面的来源说明补全为可点击的完整 URL，例如：

```
# Source: https://threejs.org/examples/textures/planets/earth_atmos_2048.jpg
# Source: https://threejs.org/examples/textures/planets/moon_1024.jpg
# License: NASA public domain
```

这样任何人都能按脚本重建素材，无需仓库携带二进制。

## 3. 这一轮的实际操作

本次新增的物理/化学器材全部由 `gen-lab-instruments.py` 生成：

- 提交：`tools/scripts/gen-lab-instruments.py`（脚本）
- 不提交：`Content/models/lab/instruments/SM-*.uasset`（生成物）

`.gitignore` 已加入对 `Content/models/lab/instruments/` 的排除规则。下载的行星贴图地址记录在 `import-planet-textures.py` 头部。
