# GiNaC 补丁：精确判号 + 任意有理次幂

这个目录保存一套**打到 GiNaC 1.8.10 源码上的补丁**，用于验证「不轻易否决 GiNaC、直接改它的源码能否满足格物山禾的精度硬要求」。结论：**能，但只到离线/独立进程层**——MSVC ABI 与 CLN 的问题仍在（见文末边界）。

补丁不进游戏包。引擎内仍用 `GwsSym`（`Source/gewushanhe/public/gwssymbolicmath.h`）。

## 顶层 API（其他源文件从这里调用）

**只 include `gwssymbolicapi.h`，不要 include 内部实现 `gwsalg.h`。**

```cpp
#include "gwssymbolicapi.h"       // tools/ginac-patch/
using namespace GwsGiNaC;
using GiNaC::numeric;

int s; bool known = TrySign(Sqrt(ex(2)) - numeric(7,5), s);   // s=1, known=true
ex z = PowI(IUnit());             // exp(-1/2*Pi)，不是浮点
bool ok = IsZero(Sqrt(ex(8)) - 2*Sqrt(ex(2)));               // true
EnableStrict(true);               // 进程启动时开启：numeric 幂/开方不再静默浮点
```

提供的顶层函数：`Pi()`、`IUnit()`、`E()`、`Sign/TrySign`、`Compare`、`IsZero/IsPositive/IsNegative`、
`Sqrt`、`Pow`、`PowI`、`EnableStrict`。全部有 `known` 三态或布尔出口，判不出来不会猜。
可运行示例：`probes/top-level-api.cpp`；登记表：`docs/top-level-libraries.md`。

编译需加 `-I tools/ginac-patch -I <prefix>/include`（`gwsalg.h` 会自动适配源码树内与安装后的头文件布局）。

## 许可证

本补丁的格物山禾新增/修改代码为 **AGPL-3.0-or-later**；上游 GiNaC/CLN 是 GPL-2.0-or-later，
可经 GPLv3 §13 / AGPLv3 §13 合并为 AGPL 作品。完整依据、版权声明与保留要求见 `NOTICE.md`。

## 多组准确性验证（47 项，全过）

`probes/validation.cpp` 只通过顶层 API 调用，期望值来自手算/已知常数位，**不用库自身结果当期望**。
原始输出保存在 `probes/validation-results.txt`。七组：

| 组 | 内容 | 例子 |
|---|---|---|
| A | 根式规范化与恒等式 | `√8=2√2`、`∛2·∛4=2`、`(√2+√3)²=5+2√6`、`(1/3)·3=1` |
| B | 根式/n 次根判号 | `√2−7/5>0`、`∛2−126/100<0`、`(1+√2)^(1/3)−4/3>0` |
| C | π/e 判号 | `22/7−π>0`、`π²−10<0`、`e²−8<0`、`π+e−6<0` |
| D | 32 位常数精度 | `π` 与 `3.1415926535897932384626433832795/…`、`e` 与 `2.718281828459045235360287471352/…` 的大小 |
| E | i 与复数幂 | `i⁴=1`、`(1+i)/(1−i)=i`、`exp(iπ)+1=0`、`i^i=exp(−π/2)`、`i^i−1/5>0` |
| F | 失败要响 | 符号 `x`：`known=false`；严格模式下 `sqrt(numeric)`/`pow(I,I)` 抛错；顶层 `PowI` 仍精确 |
| G | 输出形式 | 打印精确式 + `evalf` 对照：`2^(1/3)`、`exp(-1/2*Pi)`、`22/7-Pi` 等 |

复现：

```bash
g++ -std=c++17 -O0 probes/validation.cpp -I . -I <prefix>/include \
    <prefix>/lib/libginac.a <prefix>/lib/libcln.a -lgmp -o validation.exe
./validation.exe        # 退出码 0 = 全过；末尾打印 PASS/FAIL 计数
```

⚠️ 高精度输入必须用 **`p/q` 形式的字符串**：`numeric("3.14159...")` 在 GiNaC 里是 `cl_F` 浮点
（`is_rational()==false`），判号层会明确返回 `known=false`；`numeric("31415.../10000...")` 才是精确有理数。

## 原版实测暴露的问题

用 MSYS2 `ucrt64` 的 gcc + GMP 6 + CLN 1.3.7 + GiNaC 1.8.10 全静态真编，探针 `tools/symoracle/`：

| 表达式 | 原版 GiNaC | 问题 |
|---|---|---|
| `sqrt(8)` | `sqrt(8)` | 不提平方因子 |
| `sqrt(8) - 2*sqrt(2)` | 原样 | 判不出零 |
| `sqrt(2)*sqrt(3)` | `sqrt(3)*sqrt(2)` | 不合并 |
| `sqrt(numeric(1,2))` | `0.7071067811865475244` | **静默浮点化** |
| `csgn(sqrt(2)-7/5)` | `csgn(-7/5+sqrt(2))` | 不判 |
| `sqrt(2) < 3/2` | `false` | 真值是 true |
| `sqrt(2) > 7/5` | `false` | 真值是 true |

两个互斥命题同时 `false`——底层原因是 `GiNaC::numeric` 只装 CLN 的 `cl_N`（复有理数），不含代数数；`csgn_eval` 只对 `is_exactly_a<numeric>` 求值，其余一律 `hold()`；`relational::operator safe_bool()` 对符号式只看 info 标志，判不出就 `false`。

## 补丁内容

| 文件 | 作用 |
|---|---|
| `gwsalg.h` | **核心**。新增命名空间 `GiNaC::gwsalg`，三条精确路径：① 平方根线性组合环 `Σ(num/den)·√rad`，全 `cl_I` 大整数、唯一表示、四则封闭；② 严格有理区间，整数 n 次根按 `floor` 双向取整，逐位加密到 1024 bit；③ Machin 公式 `π = 16·atan(1/5) − 4·atan(1/239)` 给出 π 的有理上下界。对外 `Sign(ex, known&)` / `Compare` / `SqrtExact`。**判不出来就 `known=false`，绝不猜。** |
| `power.cpp.patch` | `power::eval` 拦截有理底数的 `^(1/2)`：`√8 → 2√2`、`√(1/2) → ½√2`；已经最简的 √n 用 `this->hold()` 终止（否则 `mul::eval` 的重组会无限递归爆栈）。只对 `is_rational()` 的指数生效，浮点 `0.5` 仍保留原行为。 |
| `mul.cpp.patch` | 合并同指数的数值幂：`2^(1/3)·4^(1/3) → 8^(1/3) → 2`、`√2·√3 → √6`。 |
| `inifcns.cpp.patch` | `csgn_eval` 先问 `gwsalg::Sign`，判得出就返回 `numeric(±1/0)`。 |
| `relational.cpp.patch` | `relational::operator safe_bool` 先问 `gwsalg::Sign`，再决定 `== < <= > >=`。 |
| `numeric.cpp.patch` / `numeric.h.patch` | `sqrt(numeric)` 对完全平方给精确有理数；非完全平方在**严格模式**下抛异常，默认保持原浮点行为（GiNaC 内部数值例程依赖它）。严格模式入口：`gws_set_strict_sqrt(true)`。 |

应用方法：

```bash
cd ginac-1.8.10/ginac
cp /path/to/gwsalg.h .
patch -p2 < ../tools/ginac-patch/power.cpp.patch
# ...其余 *.patch 逐个应用（路径是 a/ginac/... → b/ginac/...）
```

## 补丁后的行为

`probes/before-after.cpp`、`probes/nth-roots.cpp`、`probes/interval-sign.cpp` 的实测输出：

```
sqrt(8)                    = 2*sqrt(2)
sqrt(8)-2*sqrt(2)          = 0
sqrt(ex(1)/2)              = 1/2*sqrt(2)
sqrt(2)*sqrt(3)            = sqrt(6)
csgn(sqrt2-7/5)            = 1
csgn(sqrt2-3/2)            = -1
csgn(22/7-Pi)              = 1
sqrt2 < 3/2                = 1
sqrt2 > 7/5                = 1
sqrt2 == 7/5               = 0
(sqrt2+sqrt3)^2 == 5+2sqrt6 = 1
(1/(1+sqrt2))*(1+sqrt2)==1 = 1
8^(1/3)                    = 2
27^(2/3)                   = 9
csgn(2^(1/3)-5/4)          = 1
csgn(2^(1/3)-126/100)      = -1
2^(1/3) < 126/100          = 1
csgn(2^(1/3)*4^(1/3)-2)    = 0
csgn(Pi^2-10)              = -1
csgn(355/113-Pi)           = 1
csgn(Pi-sqrt2)             = 1
csgn((1+sqrt2)^(1/3)-4/3)  = 1
```

关键点：**非整数次幂不再靠浮点**。GiNaC 原本就能把 `8^(1/3)` 化成 `2`；补丁补的是它判不了号的那一半——任意有理次幂和 π 用严格有理区间给出确定符号，纯根式则用精确代数环给出确定相等/不等。

### e、i 与复数幂（`probes/complex-and-e.cpp`）

GiNaC 原版已经精确支持 `I²=-1`、`(1+I)/(1-I)=I`、`exp(I·π)=-1`，但 `I^I` 与 `√I` 会静默变浮点。
补丁后（**必须把实参显式提升为 `ex`**，见下方注意事项）：

```
pow(ex(I),ex(I))    = exp(-1/2*Pi)
I^I == exp(-Pi/2)   = 1
sqrt(I)             = (1/2+1/2*I)*sqrt(2)
sqrt(I)^2 == I      = 1
csgn(exp(1)-11/4)   = -1        exp(1) > 8/3 = 1
csgn(I^I-1/5)       = 1         csgn(I^I-1/4) = -1
exp(I*Pi)+1 == 0    = 1
```

实现：`power::eval` 增加虚数单位特殊幂（主值 `I^I = exp(-π/2)`、`I^(±1/2) = (±1+I)/√2`）；
区间层新增 `exp` 的严格有理界（折半 + 级数余项 + 平方回去，利用 exp 单调性）。
e 不引入新常量，直接以 `exp(1)` 符号形式存在，判号走区间。

⚠️ **`numeric` 的重载陷阱**：GiNaC 有 `inline numeric pow(const numeric&, const numeric&)`，
`pow(I, I)`（两个参数都是 `numeric`）会直接调 `numeric::power` 返回浮点，**绕过 `power::eval`**。
写 `pow(ex(I), ex(I))` 或 `pow(ex(I), numeric(1,2))` 才走精确路径。
补丁提供 `gws_set_strict_pow(true)`，开启后这两个调用会**抛错**而不是静默给小数；
默认关闭以兼容 GiNaC 内部数值例程。另有 `gws_set_strict_sqrt(true)` 管 `sqrt(numeric)`。

**回归**：GiNaC 自带 45 个测试程序全部通过（44 个秒级；`exam_Gt` 的 banana tests 约 94 秒，单测超时需 >120s）。中途出现的 4 个失败分别是：测试二进制未随静态库重链、`sqrt(numeric)` 无条件抛错破坏内部数值例程、浮点指数 `0.5` 被当成精确 `1/2`；均已修复。

## 构建与复现

```bash
# MSYS2 ucrt64 shell；GMP/MPFR 用 pacman 已装的版本
export PATH=/c/msys64/ucrt64/bin:$PATH
OUT=<prefix>

# CLN 1.3.7（约 25 分钟，autotools）
cd cln-1.3.7
./configure --prefix=$OUT --disable-shared --enable-static && make -j8 && make install

# GiNaC 1.8.10（约 2 分钟）
cd ../ginac-1.8.10
PKG_CONFIG_PATH=$OUT/lib/pkgconfig ./configure --prefix=$OUT --disable-shared --enable-static --without-readline
# 应用本目录的补丁后：
make -j8 && make install

# 探针
P=$OUT
g++ -std=c++17 probes/nth-roots.cpp -I $P/include $P/lib/libginac.a $P/lib/libcln.a -lgmp -o nth-roots.exe
./nth-roots.exe
```

注意 `make install` 要先做，否则 `ginac.h` 里的 `#include "parser.h"` 会命中 mingw-w64 的 Win32 `parser.h`。

## 边界（仍然不能进 UE 模块）

1. **MSVC / MinGW ABI 不相容**：名字修饰、STL、异常模型、`operator new` 四条全冲突。GCC 编出的 `libginac.a` 链不进 `UnrealEditor-gewushanhe.dll`。
2. **CLN 的 MSVC 移植**：`include/cln/string.h:82,87` 块作用域 `extern` 的命名空间归属差异会导致 `LNK2019`；另外 `cl_asm.S`、`number.h` 的 `CL_DEFINE_LONG_CONSTRUCTOR` 都要改，GMP 也得用 MSVC 编。且 CLN 版权人对分发 MSVC 闭源运行库构建的二进制有异议。
3. **π 的相等**：π 超越，区间只能证明不等；`π - π` 这类由结构消掉的可以，`π` 与某个根式/有理数**恰好相等**的情形不存在，但原式没被化简时区间不会误判为相等，只会 `known=false`。
4. **非有理指数**：`2^π`、符号指数不在能力范围内，`EvalInterval` 直接返回 false。
5. **因式分解上限**：根号内部 ≤ 1e9，用 31623 以内素数完全判定无平方因子；更大就走区间路径（仍可判不等，但可能判不出精确相等）。
6. **严格模式默认关**：`sqrt(numeric(1,2))` 默认仍返回 `0.7071...`；格物山禾进程启动时应调用 `gws_set_strict_sqrt(true)`，我们的代码一律用 `sqrt(ex(...))` 走精确路径。
