#!/usr/bin/env python3
"""Generate the developer entry page from the project's JSON data sources.

The page is a single self-contained HTML file with no external dependencies.
All world / portal / code facts are read from disk so the overview cannot drift
away from the actual registry data.
"""
from __future__ import annotations

import html
import json
from collections import Counter
from datetime import datetime
from pathlib import Path
from string import Template

ROOT = Path(__file__).resolve().parents[2]
CONTENT = ROOT / "Content"
OUT = ROOT / "docs" / "index.html"

WORLD_INDEX = CONTENT / "world" / "world-registry" / "world-index.json"
WORLD_MAP = CONTENT / "world" / "world-registry" / "world-map-entry.json"
PORTAL_INDEX = CONTENT / "world" / "lower-world" / "index" / "portal-index.json"

WORLD_LABELS = {
    "outer-world": ("外世界", "现实世界外壳，仅站点，不参与地理仿真"),
    "lower-world": ("下世界", "核心探索：动物卡、49 传送门、真实地球锚定"),
    "middle-world": ("中世界", "城市 + 物理/化学实验室，中转与知识玩法"),
    "upper-world": ("上世界", "按城划分的意象城市，城际门互通"),
    "meta-world": ("超世界", "预留槽位，本期不实现"),
}

GATE_FAMILY = [
    ("entry", "外世界入口", "项目唯一对外入口 → 内世界（默认落下世界）", "外世界"),
    ("shanhe-scroll", "山河卷", "下世界入口道具：落点定位/回访，不跨世界", "下世界"),
    ("gate", "世界门", "下 ↔ 中 ↔ 上（预留超世界）", "任意世界"),
    ("city-gate", "城际门", "同一世界内城市互通", "中/上世界"),
    ("portal", "传送门", "下世界生态区块之间，共 49 个", "下世界"),
    ("anchor", "叙事锚点", "剧情回溯点，不是传送", "任意世界"),
]

IMPLEMENTED = [
    "世界注册表与世界映射 JSON，五世界注册位（超世界 disabled）",
    "49 个传送门索引：亚 8 / 欧 8 / 非 7 / 北美 8 / 南美 7 / 大洋 7 / 南极 4",
    "世界数据目录树：world / models / logics / lab / geo / main",
    "动物卡 NI/NO/AS/MB 编解码与触碰状态机",
    "世界路由器（禁止山河卷通向非下世界、禁止进入超世界）",
    "门核心、UTC+儒略日时间系统、地理仿真只读接口",
    "天文实现：开普勒方程、太阳赤纬/时差/折射、柯本气候、季风、潮汐",
    "实验室确定性求解器：固定步长时钟、电路、力学、仪表量化",
    "邻接区段预加载、命名 CI 门禁、14 项 Automation 测试",
    "7 个入口关卡：外世界、下世界落点、中世界工造城/物理/化学/藏书城、上世界诗词城",
    "数据驱动入口页 entry-pages.json：通用 Slate 卡片页 + 世界导航，全部走世界路由器",
    "中世界入口页填充：工造城旧城、物理实验室、化学实验室、城际门藏书城",
    "7 个入口关卡可见场景骨架：地面/平台/世界门/文字标牌/定向光/天光，编辑器视口不再黑屏",
    "Python 程序化建模 PoC：Geometry Scripting 生成 SM-resistor-box.uasset",
    "共用地球贴图与黄赤交角：NASA 反照率贴图、金色黄道面/青色赤道面、23.44 度地轴",
    "地球表面经纬网：赤道、南北回归线(±23.44)、南北极圈(±66.56)、45 度间隔经线",
    "太阳系八条同心圆轨道环（黄道面内），替代旧版径向辐条",
    "日-地交互演示：Slate 滑块调纬度/日期/时刻，实时读出赤纬、正午高度角、方位、升落与直射点",
    "轨道相机：左键旋转、右键平移、滚轮缩放，配套动态太阳球与三条实时射线",
    "日-地公转直射点演示：月份滑块/播放/四节气快捷键，太阳地球持续公转自转，直射点在回归线间移动",
    "俯视 / 侧视 / 追踪地球 / 地面观察四视角：追踪模式每帧硬锁定地球向阳面，地面模式演示太阳东升西落 + 标杆影子 + 高度角/方位角实时读数",
    "速度滑块 -3~+3 支持正向/反向/暂停，节气大字按钮与中文读数，直射点为单个小红点 + 细光线随地球同步移动",
    "真实光照模型：太阳为自发光球体 + Additive 光晕 + 太阳中心 PointLight，地球用普通受光贴图，迎阳面由真实光照亮、背阳面自然变暗；固定曝光避免暗背景把画面拉爆过曝",
    "黄赤交角用两个小矩形示意（金色黄道面 / 青色赤道面），挂在地球上随之公转但不随自转，取代此前绕太阳的大圆环",
    "回归周期曲线实时绘制；地面观察舞台默认隐藏、仅在该视角显示，公转区无静态额外天体；编辑器视口可用 preview-revolution-editor.py 预览动画（直射点赤纬与运行时同一算法）",
]

PENDING = [
    "入口页美术化：把 Slate 卡片页替换为 UMG 设计器资产与中式奇幻视觉",
    "外世界三个站点（书房 / 藏书阁 / 博物馆）的实体内容",
    "关卡美术深化：把占位几何替换为地形、城市、实验室器材与粒子",
    "动物行为、科普词条与本地化 String Table",
    "49 个传送门在数据表中的外观变体与解锁条件",
    "物理/化学四个模块的可玩实验内容",
]

CSS = """
:root {
  --ink: #121821;
  --ink-soft: #1b2430;
  --paper: #efe6d2;
  --paper-dim: #c9bda3;
  --cinnabar: #c4483b;
  --gold: #c9a15a;
  --line: rgba(201, 161, 90, 0.28);
}
* { box-sizing: border-box; }
body {
  margin: 0;
  background: radial-gradient(circle at 18% 0%, #243046 0%, var(--ink) 52%) fixed;
  color: var(--paper);
  font-family: "Noto Sans CJK SC", "Microsoft YaHei", system-ui, sans-serif;
  line-height: 1.7;
}
.wrap { max-width: 1120px; margin: 0 auto; padding: 48px 28px 80px; }
header { border-bottom: 1px solid var(--line); padding-bottom: 30px; margin-bottom: 34px; }
.eyebrow { color: var(--gold); letter-spacing: .28em; font-size: 12px; text-transform: uppercase; }
h1 { font-size: 42px; margin: 10px 0 4px; font-weight: 600; letter-spacing: .12em; }
h1 small { font-size: 15px; color: var(--paper-dim); font-weight: 400; letter-spacing: .06em; margin-left: 14px; }
.lede { color: var(--paper-dim); max-width: 760px; margin: 14px 0 0; }
.note {
  border-left: 3px solid var(--cinnabar);
  background: rgba(196, 72, 59, .10);
  padding: 14px 18px;
  margin-top: 22px;
  border-radius: 0 6px 6px 0;
}
.note strong { color: #f0a99f; }
h2 { font-size: 21px; margin: 46px 0 16px; font-weight: 600; letter-spacing: .08em; }
h2::before { content: "◆ "; color: var(--cinnabar); font-size: 12px; vertical-align: 2px; }
.grid { display: grid; gap: 14px; }
.worlds { grid-template-columns: repeat(auto-fit, minmax(205px, 1fr)); }
.card {
  background: var(--ink-soft);
  border: 1px solid var(--line);
  border-radius: 8px;
  padding: 16px 18px;
}
.card.disabled { opacity: .55; border-style: dashed; }
.card h3 { margin: 0 0 2px; font-size: 17px; font-weight: 600; }
.card .slug { color: var(--gold); font-size: 12px; font-family: ui-monospace, Consolas, monospace; }
.card p { margin: 10px 0 0; color: var(--paper-dim); font-size: 13px; }
.badge {
  display: inline-block; margin-top: 12px; padding: 2px 9px;
  font-size: 11px; border-radius: 20px;
  border: 1px solid var(--line); color: var(--paper-dim);
}
.badge.on { color: #9fd3a8; border-color: rgba(159, 211, 168, .35); }
table { width: 100%; border-collapse: collapse; font-size: 14px; }
th, td { text-align: left; padding: 11px 12px; border-bottom: 1px solid var(--line); vertical-align: top; }
th { color: var(--gold); font-weight: 500; font-size: 12px; letter-spacing: .06em; }
code { font-family: ui-monospace, Consolas, monospace; color: #e2c98f; font-size: 13px; }
.bar-row { display: grid; grid-template-columns: 120px 1fr 34px; gap: 12px; align-items: center; margin: 8px 0; font-size: 13px; }
.bar-track { height: 10px; background: rgba(255, 255, 255, .06); border-radius: 5px; overflow: hidden; }
.bar-fill { height: 100%; background: linear-gradient(90deg, var(--cinnabar), var(--gold)); border-radius: 5px; }
.cols { display: grid; grid-template-columns: 1fr 1fr; gap: 18px; }
@media (max-width: 720px) { .cols { grid-template-columns: 1fr; } h1 { font-size: 30px; } }
ul { margin: 12px 0 0; padding-left: 20px; }
li { margin: 7px 0; font-size: 14px; color: var(--paper-dim); }
li.done::marker { color: #9fd3a8; }
li.todo::marker { color: var(--gold); }
pre {
  background: #0c1119; border: 1px solid var(--line); border-radius: 8px;
  padding: 16px 18px; overflow-x: auto; font-size: 12.5px; color: #d5cbb6;
}
pre code { color: inherit; }
footer { margin-top: 54px; padding-top: 18px; border-top: 1px solid var(--line); color: var(--paper-dim); font-size: 12px; }
.path { color: var(--paper-dim); font-size: 12px; word-break: break-all; }
"""

TPL = Template("""<!doctype html>
<html lang="zh-CN">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>格物山河 · 项目总览</title>
<style>$css</style>
</head>
<body>
<div class="wrap">
  <header>
    <div class="eyebrow">Realm of Observation · Developer Entry</div>
    <h1>格物山河 <small>项目总览 / 开发入口</small></h1>
    <p class="lede">本页由项目数据自动生成，用来先理清世界层级、门系统与代码骨架。
       所有世界与传送门事实直接取自 <code>Content/world/world-registry/</code> 与 <code>portal-index.json</code>。</p>
    <div class="note"><strong>易错点：</strong>项目入口是外世界入口 <code>entry</code>（界面/站点），进入后默认落点是下世界；
       <code>shanhe-scroll</code>（山河卷）只是下世界的核心入口道具，不是项目入口，也不能通向中世界/上世界。</div>
  </header>

  <h2>世界层级</h2>
  <div class="grid worlds">
$world_cards
  </div>

  <h2>门系统家族</h2>
  <div class="card">
    <table>
      <thead><tr><th>slug</th><th>名称</th><th>职责</th><th>所在世界</th></tr></thead>
      <tbody>
$gate_rows
      </tbody>
    </table>
  </div>

  <h2>下世界传送门分布 · $portal_count 个</h2>
  <div class="card">
$portal_bars
    <p class="path">数据源：$portal_path</p>
  </div>

  <h2>入口链路</h2>
  <div class="card">
    <table>
      <thead><tr><th>世界</th><th>入口点</th><th>关卡资产</th><th>目标</th></tr></thead>
      <tbody>
$entry_rows
      </tbody>
    </table>
    <p class="path">路由器 <code>UGwsWorldRouterSubsystem::OpenWorld</code> 只解析注册表，不硬编码关卡路径；实际加载由监听 <code>OnWorldLoadRequested</code> 的平台适配层执行。</p>
  </div>

  <h2>代码骨架</h2>
  <div class="card"><pre><code>$code_tree</code></pre></div>

  <h2>实现状态</h2>
  <div class="cols">
    <div class="card"><h3>已落地</h3><ul>$done_items</ul></div>
    <div class="card"><h3>待填充</h3><ul>$todo_items</ul></div>
  </div>

  <h2>启动与验证</h2>
  <pre><code>$commands</code></pre>

  <h2>环境限制</h2>
  <div class="card"><ul>
    <li class="todo">UBA 执行器对构建 action 返回 9666/5：UBT 编译必须加 <code>-NoUba</code>。</li>
    <li class="todo">UHT 生成的 include guard 不接受文件名连字符：C++ 文件用无分隔符小写名（如 <code>gwsworldregistry.h</code>），目录保持小写连字符。</li>
    <li class="todo">重新编译前需关闭编辑器，否则 <code>UnrealEditor-gewushanhe.dll</code> 被占用导致链接失败。</li>
    <li class="todo">headless 自动化测试需加 <code>-NoZenAutoLaunch</code>，否则 ZenServer 启动失败会卡住。</li>
  </ul></div>

  <footer>生成时间 $generated · 数据源：world-index.json / world-map-entry.json / portal-index.json / Source 目录扫描<br>
    修改数据后运行 <code>python tools/scripts/gen-overview.py</code> 重新生成本页。</footer>
</div>
</body>
</html>
""")


def load_json(path: Path):
    with path.open(encoding="utf-8") as fh:
        return json.load(fh)


def esc(value) -> str:
    return html.escape(str(value), quote=True)


def build_world_cards(worlds, entries) -> str:
    level_by_world = {e["world_id"]: e for e in entries}
    cards = []
    for world in worlds:
        wid = world["world_id"]
        label, desc = WORLD_LABELS.get(wid, (wid, ""))
        enabled = world.get("enabled", False)
        entry_info = level_by_world.get(wid, {})
        level = entry_info.get("level_asset", "—")
        cards.append(
            '<div class="card%s">'
            '<h3>%s <span class="slug">%s</span></h3>'
            '<div class="slug">%s · geo=%s</div>'
            '<p>%s</p>'
            '<p class="path">关卡：%s</p>'
            '<span class="badge %s">%s</span>'
            '</div>'
            % (
                "" if enabled else " disabled",
                esc(label), esc(wid),
                esc(world.get("world_type", "")), esc(world.get("geo_profile", "")),
                esc(desc), esc(level),
                "on" if enabled else "", "启用" if enabled else "预留 / 未启用",
            )
        )
    return "\n".join(cards)


def build_gate_rows() -> str:
    return "\n".join(
        "<tr><td><code>%s</code></td><td>%s</td><td>%s</td><td>%s</td></tr>"
        % (esc(slug), esc(name), esc(duty), esc(where))
        for slug, name, duty, where in GATE_FAMILY
    )


def build_portal_bars(portals) -> str:
    counts = Counter(p["continent"] for p in portals)
    total = sum(counts.values()) or 1
    rows = []
    for continent, count in sorted(counts.items(), key=lambda kv: (-kv[1], kv[0])):
        rows.append(
            '<div class="bar-row"><span>%s</span><div class="bar-track">'
            '<div class="bar-fill" style="width:%.1f%%"></div></div><strong>%d</strong></div>'
            % (esc(continent), 100.0 * count / total, count)
        )
    return "\n".join(rows)


def build_entry_rows(entries) -> str:
    return "\n".join(
        "<tr><td><code>%s</code></td><td><code>%s</code></td><td><code>%s</code></td><td><code>%s</code></td></tr>"
        % (
            esc(e["world_id"]), esc(e["entry_point_id"]),
            esc(e["level_asset"]), esc("%s / %s" % (e["target_world_id"], e["target_entry_point_id"])),
        )
        for e in entries
    )


def build_code_tree() -> str:
    lines = ["Source/gewushanhe/", "├── gewushanhe.Build.cs"]
    base = ROOT / "Source" / "gewushanhe"
    for sub in ("public", "private"):
        folder = base / sub
        if not folder.exists():
            continue
        lines.append("├── %s/" % sub)
        files = sorted(p for p in folder.rglob("*") if p.is_file())
        for i, path in enumerate(files):
            branch = "└── " if i == len(files) - 1 else "├── "
            lines.append("│   %s%s" % (branch, path.relative_to(folder).as_posix()))
    lines += [
        "tools/scripts/check-naming.py",
        "tools/scripts/gen-overview.py",
        "Content/world/world-registry/*.json",
    ]
    return "\n".join(lines)


def build_list(items, cls: str) -> str:
    return "\n".join('<li class="%s">%s</li>' % (cls, esc(item)) for item in items)


def main() -> int:
    worlds = load_json(WORLD_INDEX)["worlds"]
    entries = load_json(WORLD_MAP)["entries"]
    portal_data = load_json(PORTAL_INDEX)
    portals = portal_data["doors"]
    assert len(portals) == portal_data["portal_count"], "portal index is inconsistent"

    commands = """# 生成入口页
python tools/scripts/gen-overview.py

# 命名规范门禁（需求 19）
python tools/scripts/check-naming.py

# 完整重建（必须 -NoUba，且先关闭编辑器）
& "C:\\Program Files\\Epic Games\\UE_5.8\\Engine\\Build\\BatchFiles\\Build.bat" gewushanheEditor Win64 Development `
  "-Project=<项目绝对路径>\\gewushanhe.uproject" -WaitMutex -NoHotReloadFromIDE -NoUba -Rebuild

# 自动化单元测试
& "C:\\Program Files\\Epic Games\\UE_5.8\\Engine\\Binaries\\Win64\\UnrealEditor.exe" `
  "<项目绝对路径>\\gewushanhe.uproject" -NoZenAutoLaunch -NullRHI -unattended -nosplash `
  -ExecCmds="Automation RunTests Gws." -testexit="Automation Test Queue Empty"

# 启动项目（入口关卡）
UnrealEditor.exe gewushanhe.uproject"""

    page = TPL.substitute(
        css=CSS,
        world_cards=build_world_cards(worlds, entries),
        gate_rows=build_gate_rows(),
        portal_count=len(portals),
        portal_bars=build_portal_bars(portals),
        portal_path=PORTAL_INDEX.relative_to(ROOT).as_posix(),
        entry_rows=build_entry_rows(entries),
        code_tree=esc(build_code_tree()),
        done_items=build_list(IMPLEMENTED, "done"),
        todo_items=build_list(PENDING, "todo"),
        commands=esc(commands),
        generated=datetime.now().strftime("%Y-%m-%d %H:%M"),
    )

    OUT.parent.mkdir(parents=True, exist_ok=True)
    with OUT.open("w", encoding="utf-8", newline="\n") as fh:
        fh.write(page)
    print("generated", OUT.relative_to(ROOT).as_posix(), "worlds=%d portals=%d" % (len(worlds), len(portals)))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
