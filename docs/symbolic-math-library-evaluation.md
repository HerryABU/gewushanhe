# 符号数学库选型实测：GiNaC / SymEngine / Giac 与本项目 GwsSym

> 结论先行：**GiNaC 满足"保留 π/根号/分数精确形式"，但不满足"精确判号"**；
> 而"精确判号"才是本项目在物理/化学/几何里真正要用的能力。再加上 MSVC/GCC 的
> C++ ABI 不互通、CLN 需要永久维护私有补丁，**决定：引擎内继续用 `GwsSym`，
> GiNaC 只在离线做对照实验**。本文所有结论都由本机实跑得出，不是转述文档。

## 1. 硬性要求（按优先级）

| 编号 | 要求 | 来源 |
|---|---|---|
| R1 | 保留 π、根号、分数的精确形式，√2 不得变成 1.41421356 | 用户明确规定 |
| R2 | 判定/比较/判号**不得经过浮点**，禁止 epsilon 容差 | 用户明确规定 |
| R3 | 能被 UE5.8（MSVC / Win64）的模块直接调用并随包发布 | 工程约束 |
| R4 | 许可证与项目本体 AGPL-3.0 兼容 | `LICENSE` |

## 2. 实测环境（真跑，不是查文档）

- 编译器：MSYS2 **gcc 16.2.0**（`/c/msys64/ucrt64`）
- 依赖：msys2 自带 GMP + 源码编译 **CLN 1.3.7**（`MAKE_EXIT=0`，850 个目标文件）+ **GiNaC 1.8.10**（`MAKE_EXIT=0`）
- 产物：`libcln.a`、`libginac.a` 全静态，探针程序 `demo.exe` 静态链接运行成功
- 探针源码：`tools/symoracle/`（`demo.cpp` / `demo2.cpp` / `demo3.cpp`）

## 3. R1：精确形式——**满足，但有一个致命 API 陷阱**

### 3.1 陷阱：`sqrt(numeric(2))` 会静默变成浮点

```
A) sqrt(numeric(2))              print = 1.4142135623730950488   is power = no   is numeric = yes
B) pow(ex(2), numeric(1,2))      print = sqrt(2)                 is power = yes  is numeric = no
C) sqrt(ex(2))                   print = sqrt(2)                 is power = yes  is numeric = no
```

A 走的是 `numeric` 重载，直接求值成 CLN 的 `cl_F` 浮点（精度跟随全局 `Digits`）；
只有把参数包成 `ex`（B/C/E）才留下 `power` 对象。

这个陷阱的后果在第一次探针里全部暴露：

```
sqrt(2) * sqrt(2)      => 1.9999999999999999999
(1+sqrt2)*(1-sqrt2)    => -0.9999999999999999999
(1+sqrt2)*(1-sqrt2) == -1 ?  => 1.084202172485504434E-19     ← 差 1e-19
```

即"符号库"本身也会出现 `1/3*3 != 1` 那类问题，只要调用点踩到 `numeric` 重载。

### 3.2 用对重载后，恒等式是精确的

```
sqrt(2)*sqrt(2)      = 2
expand((1+√2)(1-√2)) = -1
expand((√2+√3)^2)    = 5+2*sqrt(3)*sqrt(2)
```

### 3.3 但 GiNaC **不做**规范化

```
sqrt(8)            = sqrt(8)              （不会化成 2√2）
sqrt(2)*sqrt(3)    = sqrt(3)*sqrt(2)      （不会化成 √6，顺序也不整理）
1/(1+sqrt2)        = (1+sqrt(2))^(-1)     （normal() 也做不到有理化）
1/(sqrt2+sqrt3)    = (sqrt(3)+sqrt(2))^(-1)
```

对照 `GwsSym`：`√8 → 2√2`、`√2·√3 → √6`、`1/(1+√2) → -1+√2`、`1/(√2+√3) → -√2+√3`。

## 4. R2：精确判号——**不满足，且失败是静默的**

这是决定性的实测结果（`demo3.exe`）：

```
csgn(sqrt2 - 7/5)   = csgn(-7/5+sqrt(2))     ← 原样返回，没判
csgn(3/2 - sqrt2)   = csgn(3/2-sqrt(2))
csgn(sqrt3 - 7/4)   = csgn(-7/4+sqrt(3))
csgn(5/3 - sqrt2)   = csgn(5/3-sqrt(2))
csgn(1 - sqrt2)     = csgn(1-sqrt(2))

-- 关系运算符 --
sqrt(2) < 3/2  -> false        ← 真值是 true
sqrt(2) > 7/5  -> false        ← 真值是 true
```

两个互斥命题**同时**返回 `false`，说明 GiNaC 在无法判定序关系时默认给 `false`，
既不报错也不返回"未知"。对物理/化学求解器来说，这比"不支持"更危险：
一个 `if (sqrt2 > 7/5)` 会静默走错分支。

`csgn(22/7 - Pi)` 同样原样返回（π 与有理数的大小关系也不判），只有 `evalf` 才给出
`0.0012644892...`——回到"高精度近似"，不满足 R2。

### GwsSym 的做法（为什么它能判）

`√2 ⋚ 7/5` 两边平方保序（都是正数）⇒ 转成 `2 ⋚ 49/25`，全整数比较。
一般化：对 `X + Y√R` 判号时，异号情形把 `|X|` 与 `|Y|√R` 的比较降维成
`X²` 与 `R·Y²` 的比较，而后者不含 `√R`，维度严格降一，递归必然收敛。
这是**判定程序**（decide）而不是数值近似（approximate），也是本项目唯一能接受的做法。

## 5. R3：能不能进 UE——MSVC 与 GCC 的 ABI 不能混

- UE 模块由 **MSVC** 编译；GiNaC/CLN 只有 autotools，只能用 **GCC**（`INSTALL.windows`：
  "Building with `nmake` is not supported"，必须借 Cygwin/MSYS 的 `bash`+`make`）。
- MSVC 与 MinGW 的 C++ 目标文件**不可互链**：名字修饰规则不同、`std::string`/`vector`
  布局与分配器不同、异常模型不同（MSVC 用 SEH，GCC 用 DWARF/SJLJ）、`new/delete`
  归属不同。唯一能穿越边界的是**纯 C 接口**（`extern "C"`、只过 POD、不跨库释放内存）。
- 因此：**GCC 编出来的 GiNaC 不能链进 UE 模块**，只能走三条路（见第 7 节）。

### CLN 的 MSVC 移植到底要改什么（源码级定位）

用户提到的 `cl_make_heap_string` LNK2019，根因在本机 CLN 源码里可以直接指到行：

`include/cln/string.h` 第 80–92 行，构造函数**在函数体内**写 `extern`：

```cpp
inline cl_string::cl_string (const char * s)
{
    extern cl_heap_string* cl_make_heap_string (const char *);   // 第 82 行
    pointer = cl_make_heap_string(s);
}
```

块作用域的 `extern` 声明在标准里属于**最内层命名空间**（`cln::cl_make_heap_string`），
MSVC 却归到**全局** `::cl_make_heap_string`，于是修饰名差一个 `@cln@@`：

- CLN 库定义：`?cl_make_heap_string@cln@@YAPEAUcl_heap_string@1@PEBD@Z`
- GiNaC 引用：`?cl_make_heap_string@@YAPEAUcl_heap_string@cln@@PEBD@Z`

修法：把第 82、87 行两条 `extern` 提到命名空间作用域的声明处，函数体内删除。
同类问题在 `include/cln/number.h` 的 `CL_DEFINE_LONG_CONSTRUCTOR` 也有（2009 年
CLN 列表的 MSVC 移植记录里就是这条）。

除此之外还要：`cl_asm.S` 改名 `.cc` 或改用 gcc 汇编出的 `.obj`（`-DNO_ASM`）、
`struct`/`class` 前后声明一致、用 automake 的 `compile` 包装器把 `cl` 伪装成 gcc、
GMP 也必须用 MSVC 编（`/MD`）。CLN 作者 Bruno Haible 2019 年在列表里的原话是
"64-bit MSVC is **nearly** supported, the currently blocking issue is some problem
with `cl_asm.S`"；iMath 手册的实际结论更直接："CLN is not compileable with anything
except gcc"，其 MSVC 配方最后 `make check` 剩 83 个未定义引用。

### 许可证（R4）

- GiNaC / CLN：**GPL-2.0-or-later**。AGPL-3.0 项目链接 GPLv3+ 代码在许可上可行。
- 但 CLN 版权人明确反对分发"用 MSVC 闭源运行库构建的 CLN 二进制"（2009 年列表：
  以 GPLv2 §3 为由，称 Octave 安装包内置 `msvcr80.dll` 属违规）。走 MSVC fork 路线
  会在许可证解释上留下长期争议点，而 MinGW 路线又因第 5 节的 ABI 问题进不了 UE。

## 6. 其余候选

| 库 | 许可 | Windows 构建 | 精确形式 | 精确判号 | 结论 |
|---|---|---|---|---|---|
| **GiNaC 1.8.10** | GPL-2.0+ | autotools/GCC，MSVC 需 fork | 保留（须用 `ex` 重载） | **不支持**，静默 false | 只作离线对照 |
| **SymEngine** | MIT | CMake，官方有 MSVC CI | 保留，`Pi` 是符号 | 不支持，须 `evalf` | 若将来要"通用 CAS"首选，但不解决 R2 |
| **Giac** | GPL-2.0 | 巨大，需 GMP | 支持 | 部分（`is_positive` 有符号推理） | 体积与许可成本过高 |
| **SymPP / Dedekind** | 新项目 | 未成熟 | — | — | 生产环境不考虑 |

## 7. 如果将来真要在引擎内用 GiNaC，只有三条路

1. **clang-cl 全链**：用 clang-cl（MSVC ABI 兼容、用 MSVC 的 STL）编 CLN+GiNaC，
   产物可与 MSVC 模块同链。代价：本机未装 clang，`cl_asm.S` 仍要 gcc 汇编，
   CLN 仍需补丁。**这条最干净，但需要先补工具链并验证 ABI 一致性。**
2. **MinGW 编 C-ABI shim DLL**：UE 用 `FPlatformProcess::GetDllHandle` 加载，
   只过 `const char*`/int64。代价：随包带 `libstdc++-6.dll`/`libgcc_s_seh`/`libwinpthread`，
   且所有调用都要序列化字符串。
3. **MSVC 直编 CLN+GiNaC 私有 fork**：代价是永久维护补丁 + 第 5 节的许可争议。

三条路都不解决 R2——判号仍要自己实现或做高精度误差分析。所以无论选哪条，
`GwsSym` 的判号算法都得留着。

## 8. 决策

- **引擎内保留 `GwsSym`**：唯一满足 R1+R2 的实现，header-only、零依赖、可回代。
- **GiNaC 只作离线对照**：`tools/symoracle/` 里的探针用 gcc + CLN + GiNaC 全静态编译，
  用于验证恒等式（`expand` 类）与核对我们的规范化结果；不进游戏包，不引入 GPL 链接。
- 若将来确有"通用符号微积分"需求（求导/积分/解方程），再按第 7 节选路，
  但那时也应该**单独进程/服务化**，而不是塞进 UE 模块。

## 9. 复现

```bash
# CLN（约 25 分钟）
cd Saved/symeval/cln-1.3.7
./configure --prefix=$OUT --disable-shared --enable-static && make -j8 && make install

# GiNaC（约 2 分钟）
cd ../ginac-1.8.10
PKG_CONFIG_PATH=$OUT/lib/pkgconfig ./configure --prefix=$OUT --disable-shared --enable-static --without-readline
make -j8 && make install

# 探针
g++ -std=c++17 tools/symoracle/demo3.cpp -I $OUT/include $OUT/lib/libginac.a $OUT/lib/libcln.a -lgmp -o demo3.exe
./demo3.exe
```

（全部在 MSYS2 `ucrt64` 环境下，`PATH` 加 `/c/msys64/ucrt64/bin`。）

## 10. 后续更新：GiNaC 源码补丁（2026-12-08）

第 5–8 节的结论是**未打补丁的 GiNaC 1.8.10**。用户要求不要轻易否决 GiNaC，
于是直接改它的源码重试，补丁与实测数据在 `tools/ginac-patch/`。

**原版失败的三条被逐条修掉：**

| 能力 | 原版 | 补丁后 |
|---|---|---|
| 判号 | `csgn(√2−7/5)` 原样返回；`<`/`>` 两个互斥命题都 false | `csgn=1`、`√2<3/2=true`、`√2>7/5=true` |
| 根式规范化 | `√8`、`√2·√3` 不化 | `2√2`、`√6`；`∛2·∛4−2 = 0` |
| π | 保持符号但判不了号 | `22/7−π >0`、`π²−10<0`、`π−√2>0`（Machin 公式 + 有理上下界） |
| 非整数次幂 | 完全平方能化，判号仍无解 | 任意有理次幂走严格有理区间判号，n 次根用整数 `floor` 双向取整 |
| √有理数 | `sqrt(numeric(1,2))` 静默变 `0.7071...` | `sqrt(ex(1)/2) → ½√2`；严格模式下 `sqrt(numeric)` 直接抛错 |

实现要点：`gwsalg.h` 提供两条路——平方根线性组合环（`Σ(num/den)·√rad`，全 CLN 大整数、
唯一表示、四则封闭，相等可判）和严格有理区间（n 次根双向取整、π 用 Machin 级数余项界定、
逐位加密到 1024 bit）。两条路都不用浮点/epsilon，判不出则 `known=false`。
`power::eval`、`mul::eval`、`csgn_eval`、`relational::operator safe_bool` 四处挂钩。

**工程结论不变**：补丁版仍只作离线对照，不进 UE 模块。原因不是能力不够，而是
CLN/GiNaC 的 MSVC 移植链太长（见 `tools/ginac-patch/README.md` 第 6 节边界），
且 CLN 版权人对 MSVC 闭源运行库二进制有异议。引擎内继续用 `GwsSym`；
若要做通用符号微积分，应独立进程/服务化。

### 10.1 补记：e、i 与复数幂

`tools/ginac-patch/README.md` 又补了虚数单位与 e：

- `power::eval`：`pow(ex(I),ex(I)) → exp(-π/2)`（主值）、`sqrt(I) → (1+I)/√2`，都不再浮点化；
  `sqrt(I)^2 == I`、`I^I == exp(-π/2)` 可精确判定。
- 区间层：`exp` 用折半 + 级数余项给严格有理界，`exp(1)<11/4`、`I^I` 与 1/5、1/4 的大小可判。
- 陷阱：GiNaC 的 `pow(const numeric&,const numeric&)` 内联重载会绕过 `power::eval`，
  `pow(I,I)` 仍给浮点；必须写 `pow(ex(I),ex(I))`，或开 `gws_set_strict_pow(true)` 让它报错。
- 原版本身已精确的复数运算（`I²`、`(1+I)/(1−I)`、`exp(Iπ)=-1`）保持不变。
