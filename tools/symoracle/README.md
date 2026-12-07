# symoracle —— 用 GiNaC 做离线对照（不进游戏包）

这三个探针回答了"能不能用 C++ 现成符号库替代 `GwsSym`"这个问题。
结论见 `docs/symbolic-math-library-evaluation.md`，一句话版：

> GiNaC 保留 π/根号/分数的精确**形式**，但**不能精确判号**，
> 且判不了时关系运算符静默返回 `false`；加上 MSVC↔GCC 的 C++ ABI 不互通，
> 所以引擎内仍用 `GwsSym`，GiNaC 只在这里做对照实验。

## 文件

| 文件 | 用途 |
|---|---|
| `probe-forms.cpp` | 看部分/根号/π 是否保留精确形式（**含 `sqrt(numeric(2))` 变浮点的陷阱**） |
| `probe-storage.cpp` | 用 `is_a<power>` / `is_a<numeric>` 判定 √2 在内部到底是符号还是浮点 |
| `probe-sign.cpp` | 判号能力：`csgn(√2-7/5)`、`√2 < 3/2`、`√2 > 7/5` |

## 依赖（仅离线，可用 MSYS2 的 gcc 构建）

GiNaC → CLN → GMP。本机实测可行的步骤（`ucrt64` 环境，总耗时约 27 分钟，其中 CLN 25 分钟）：

```bash
export MSYSTEM=UCRT64; export PATH=/c/msys64/ucrt64/bin:$PATH
OUT=/path/to/symout

# 1) CLN 1.3.7（源码 https://www.ginac.de/CLN/cln-1.3.7.tar.bz2）
cd cln-1.3.7
./configure --prefix=$OUT --disable-shared --enable-static
make -j8 && make install

# 2) GiNaC 1.8.10（源码 https://www.ginac.de/ginac-1.8.10.tar.bz2）
cd ../ginac-1.8.10
PKG_CONFIG_PATH=$OUT/lib/pkgconfig ./configure --prefix=$OUT \
    --disable-shared --enable-static --without-readline
make -j8 && make install

# 3) 探针
cd /path/to/gewushanhe
for f in probe-forms probe-storage probe-sign; do
  g++ -std=c++17 -O1 tools/symoracle/$f.cpp -I $OUT/include \
      $OUT/lib/libginac.a $OUT/lib/libcln.a -lgmp -o Saved/$f.exe
done
```

注意：GiNaC 必须 `make install` 后再编译探针，否则 `ginac/ginac.h` 里的
`#include "parser.h"` 会命中 mingw-w64 自带的 `parser.h`（Win32 媒体解析器），
报一堆 `CHAR/DWORD does not name a type`。

## 关键实测输出（2026-12-07，gcc 16.2.0 / CLN 1.3.7 / GiNaC 1.8.10）

```
A) sqrt(numeric(2))          print = 1.4142135623730950488   is power=no  is numeric=yes
C) sqrt(ex(2))               print = sqrt(2)                 is power=yes is numeric=no

sqrt(2)*sqrt(2)      = 2                       ← 用对重载后精确
expand((1+√2)(1-√2)) = -1
sqrt(8)              = sqrt(8)                 ← 不规范化成 2√2
1/(1+√2)             = (1+√2)^(-1)            ← 不做有理化（normal 也不行）

csgn(√2 - 7/5)  = csgn(-7/5+sqrt(2))          ← 不判
√2 < 3/2        -> false                       ← 真值 true，静默错误
√2 > 7/5        -> false                       ← 真值 true，静默错误
```

对照 `GwsSym`（`Source/gewushanhe/public/gwssymbolicmath.h`）：

```
√8 → 2√2      √2·√3 → √6      1/(1+√2) → -1+√2
Compare(√2, 7/5) = +1          Compare(√2, 3/2) = -1
```

全整数、可回代、失败时 `IsValid()==false`，绝不猜。
