<div align="center">
  <img src="docs/assets/banner.svg" alt="Colliding Blocks" width="100%">
</div>

<p align="center">
  <a href="https://github.com/MKSW1/Physics-Engine/releases"><img src="https://img.shields.io/github/v/release/MKSW1/Physics-Engine?style=for-the-badge&logo=github&logoColor=white&label=Release&color=3EDC9E" alt="Release"></a>
  <img src="https://img.shields.io/badge/tests-150%20passed-3EDC9E?style=for-the-badge&logo=checkmarx&logoColor=white" alt="tests">
  <img src="https://img.shields.io/badge/C-99-00599C?style=for-the-badge&logo=c&logoColor=white" alt="C99">
  <img src="https://img.shields.io/badge/C%2B%2B-17-00599C?style=for-the-badge&logo=cplusplus&logoColor=white" alt="C++17">
  <img src="https://img.shields.io/badge/Windows-10%20%7C%2011-0078D6?style=for-the-badge&logo=windows11&logoColor=white" alt="Windows">
  <img src="https://img.shields.io/badge/Visual%20Studio-2022-5C2D91?style=for-the-badge&logo=visualstudio&logoColor=white" alt="Visual Studio">
  <img src="https://img.shields.io/badge/EasyX-2023%2B-FF6B00?style=for-the-badge" alt="EasyX">
</p>

<p align="center">
  <img src="https://img.shields.io/badge/%CF%80-3.14159265358979323846-1F6FEB?style=for-the-badge" alt="pi">
  <img src="https://img.shields.io/badge/%E7%A2%B0%E6%92%9E%E6%AC%A1%E6%95%B0-31415926535-3EDC9E?style=for-the-badge" alt="collisions">
  <img src="https://img.shields.io/github/stars/MKSW1/Physics-Engine?style=for-the-badge&logo=github&logoColor=white&label=Stars&color=yellow" alt="Stars">
  <img src="https://img.shields.io/github/license/MKSW1/Physics-Engine?style=for-the-badge&logo=opensourceinitiative&logoColor=white&color=2EA44F" alt="License">
  <img src="https://img.shields.io/badge/PRs-welcome-brightgreen?style=for-the-badge&logo=git&logoColor=white" alt="PRs welcome">
</p>

<h3 align="center">两个物块，一次一次地撞，撞出了 3.14159265358979…</h3>

<p align="center">
  <i>一个物块质量 1，另一个 10ⁿ，后者以任意速度撞过来。数一数总共撞了多少次——得到的是圆周率。</i>
</p>

---

## 30 秒看懂

轻块（质量 1）靠在左边的墙上，重块（质量 10ⁿ）从右向左压过来。所有碰撞都是完全弹性的，没有任何摩擦力。数一下"撞了多少次"：

| n | 质量比 | 碰撞次数 N | 看起来像 |
|:-:|:--|--:|:--|
| 2 | 1 : 100 | **31** | 3.1 |
| 4 | 1 : 10⁴ | **314** | 3.14 |
| 6 | 1 : 10⁶ | **3141** | 3.141 |
| 8 | 1 : 10⁸ | **31415** | 3.1415 |
| 10 | 1 : 10¹⁰ | **314159** | 3.14159 |
| 12 | 1 : 10¹² | **3141592** | 3.141592 |
| 16 | 1 : 10¹⁶ | **314159265** | 3.14159265 |
| 36 | 1 : 10³⁶ | **3141592653589793238** | 3.141592653589793238 |

质量比每多两个数量级，就多撞出两位 π。n 取到 36 时，碰撞次数就是 π 的前 19 位数字。

这不是巧合，而是一个可以严格证明的结论：

$$
\theta=\arctan\sqrt{\frac{m_1}{m_2}}=\arctan\left(10^{-n/2}\right),\qquad
N=\left\lfloor\frac{\pi}{\theta}\right\rfloor
$$

n 为偶数时 $\pi/\theta \approx \pi\cdot10^{n/2}$，取整就是把 π 的小数点往右挪——**π 的数字于是变成了碰撞次数**（严格写法与修正项见后文）。

<div align="center">
  <img src="docs/assets/spacetime.svg" alt="时空轨迹" width="100%">
</div>

---

## 这个项目做了什么

不是一个"能跑就行"的演示，而是一个**把答案算准**的碰撞模拟器：

| 能力 | 说明 |
|:--|:--|
| 交互演示 | EasyX 图形窗口，实时显示物块、碰撞次数、精确理论值、误差、碰撞速率 |
| 精确求解 | 事件驱动：解析求出下一次碰撞的精确时刻，**没有时间步长**，因此不会穿透、不会漏记 |
| 精确计数 | 内置 400 位 π 的十进制数字表，用大数运算直接给出**任意 n ≤ 300** 的精确整数解，不依赖浮点精度 |
| 可验证 | 150 项单元测试；CI 上真跑 n=1…14（最多 3141 万次碰撞）并与解析值逐位比对 |
| 可移植 | 物理核心是纯 C99，不依赖任何 Windows 头文件，Linux 上一样能跑测试和基准 |

---

## 和旧版比，改了什么

旧版（`OrginCode.cpp`，单文件 484 行）保留在仓库里作为对照，不再参与编译。

| 维度 | 旧版 | 现在 |
|:--|:--|:--|
| 碰撞检测 | 自适应 `dt` + 每步多次 CCD 迭代，上限 1e9 | 事件驱动解析解，O(1) 求出下一次碰撞时刻 |
| 时间推进 | `dt = 1 / 10^(n/4)`，n 稍大就退化成 1e-12 秒/帧，画面几乎静止 | 无 `dt`，模拟时间连续且精确 |
| 大 n | n > 22 直接跳过模拟打印近似值 | 同一套算法给出精确解，且能解释为什么它与模拟逐一相同 |
| 精度 | 手写 200 位 π 常量塞进 `long double`（只剩 18 位有效） | 常量存成十进制字符串，运算不丢位 |
| 结构 | 全局变量 + 单文件，无法测试 | core / analysis / render / app 四层，纯 C 核心可单测 |
| 编码 | 源码含中文，需要用户手动加 `/utf-8`，否则乱码 | 工程已内置 `/utf-8` + Unicode 字符集，开箱即用 |
| 交互 | 只能输一个 n，然后等 | 空格暂停、R 重开、E 直接出结果、←/→ 调 n |
| 输入 | `scanf` 失败后 `while (getchar() != '\n');`，遇 EOF 死循环 | `fgets` + `strtol`，非法输入不会卡死 |

顺带修掉的几个旧版 bug（都可以在 `OrginCode.cpp` 里对着看）：

1. `if (n >= 21) wsxnn = ...` 紧接着被 `if (n >= 16)` 覆盖，**这段代码永远不会生效**。
2. `displayDynamicInfo()` 里对同一个 `infoBuf` 连续两次 `sprintf`，第一次写的"理论值"立刻被覆盖——**界面上那一行从来没显示过**。
3. `#define _USE_MATH_DEFINES` 写在 `#include <math.h>` 之后，不起作用。
4. `clock()` 在 MSVC 上精度只有 1 ms，却被用来判断 0.008 s 的刷新间隔，节流形同虚设。
5. 重块质量是 10ⁿ，绘制尺寸却固定 40 px，肉眼完全看不出质量比。
6. `MAX_CCD_ITERATIONS = 1e9` 作为"保险"没有任何意义——真跑到那个量级，主线程早就卡死了。

---

## 快速开始

### 方式一：Visual Studio（推荐）

1. 安装 [Visual Studio 2019/2022](https://visualstudio.microsoft.com/)，勾选"使用 C++ 的桌面开发"。
2. 安装 [EasyX](https://easyx.cn/)（2023 夏季版及以上），安装时选择对应的 VS 版本。
3. 双击 `Physics Engine.sln`，按 `F5` 运行。

工程里已经配好 `/utf-8` 和 Unicode 字符集，**不需要再手动改项目属性**。

### 方式二：MinGW-w64

```bash
# 需要 EasyX 的 MinGW 版本：https://easyx.cn/downloads/

# 1) 物理与计数核心是纯 C
gcc -std=c99 -O2 -c "Physics Engine/physics.c" -o physics.o
gcc -std=c99 -O2 -c "Physics Engine/analysis.c" -o analysis.o

# 2) 界面层是 C++
g++ -std=c++17 -O2 -c "Physics Engine/render.cpp" -o render.o
g++ -std=c++17 -O2 -c "Physics Engine/app.cpp"    -o app.o
g++ -std=c++17 -O2 -c "Physics Engine/main.cpp"   -o main.o

# 3) 链接
g++ -o PhysicsEngine.exe physics.o analysis.o render.o app.o main.o \
    -leasyx -lgdi32 -lmsimg32 -lwinmm
```

### 方式三：只想看数字（不装 EasyX 也能跑）

```bash
make test        # 编译 + 跑 150 项单元测试
make bench       # n=1..14 全部真跑一遍，与精确值逐位比对
make count       # 打印 n=8 的精确碰撞次数
```

或者直接跑命令行程序：

```bash
PhysicsEngine.exe --bench 14      # 基准表
PhysicsEngine.exe --count 40      # 立刻给出 n=40 的精确值
PhysicsEngine.exe -n 8            # 直接以 n=8 打开窗口
PhysicsEngine.exe --no-gui -n 10  # 只跑模拟、打印结果
```

---

## 使用说明

| 按键 | 作用 |
|:--|:--|
| `空格` | 暂停 / 继续 |
| `R` | 用当前 n 重新开始 |
| `E` | 跳过动画，直接出结果 |
| `←` `→` | n 减一 / 加一（自动重开） |
| `ESC` | 退出 |

界面按碰撞规模自动切换三种播放模式：

| 模式 | 触发条件 | 做法 |
|:--|:--|:--|
| 时间轴回放 | N ≤ 50 万（n ≤ 10） | 先一次性跑完整段轨迹并录成关键帧，再用 6 秒匀速回放，画面平滑 |
| 实时事件流 | 50 万 < N ≤ 2000 万（n = 11、12、13） | 每帧推进一批碰撞，计数器直接飙到最终值 |
| 解析模式 | N > 2000 万（n ≥ 14） | 不浪费 CPU，直接用十进制大数给出精确解 |

三种模式显示的数字完全一致——这正是项目要说明的事情。

---

## 原理：三个步骤

**第一步：一次弹性碰撞就是一次反射。**
一维完全弹性碰撞下，$v_1' = \frac{(m_1-m_2)v_1 + 2m_2v_2}{m_1+m_2}$。若把速度换成 $u=\sqrt{m_1}\,v_1,\; w=\sqrt{m_2}\,v_2$，动能守恒变成 $u^2+w^2=\text{const}$（一个圆），而动量和守恒变成一条直线的反射。

**第二步：在速度空间里，状态点一直在同一个圆上跳。**
撞墙 = 关于 $w$ 轴反射；两块互撞 = 关于另一条过圆心的直线反射。两条镜面的夹角恰好是 $\theta$，而"两次反射＝一次旋转 2θ"，所以每完成一对碰撞（一次撞墙 + 一次互撞），状态点就绕圆心多转过 $2\theta$。

**第三步：什么时候停下来？**
当两块都向右、且重块跑得不比轻块慢时，再也不会相撞。此时状态点正好转过 $\pi$（180°）。于是

$$
N\cdot2\theta \approx \pi \;\Longrightarrow\; N=\left\lfloor\frac{\pi}{\theta}\right\rfloor,\qquad \theta=\arctan\sqrt{\frac{m_1}{m_2}}
$$

把 $m_2/m_1=10^{n}$ 代进去，$\theta=\arctan(10^{-n/2})$，n 为偶数时就是 $\pi\cdot10^{n/2}$。

---

## 精确解是怎么来的

模拟能跑，但 n=36 意味着 $3.14\times10^{18}$ 次碰撞——用 CPU 数是不现实的。所以项目里还有一条"数学路线"：

令 $\varepsilon=10^{-n/2}$，利用

$$
\frac{1}{\arctan\varepsilon}=\frac{1}{\varepsilon}+\frac{\varepsilon}{3}-\frac{4\varepsilon^{3}}{45}+\frac{44\varepsilon^{5}}{945}-\cdots
$$

于是 $\pi/\arctan\varepsilon=\pi/\varepsilon+O(\varepsilon)$，而 $\pi/\varepsilon$ 只是把 π 的小数点挪了挪：

- n 为偶数：$\pi/\varepsilon=\pi\cdot10^{n/2}$
- n 为奇数：$\pi/\varepsilon=\pi\sqrt{10}\cdot10^{(n-1)/2}$（9.934588…）

代码里直接内嵌了 π 和 π√10 各 400 位十进制数字（`analysis.c`），取整就退化成"截断字符串"，再加上一个小于 0.11 的修正项（`frac_crosses_one`）就得到严格整数。**n 取到 300 也不会错一位**，而且这一步是常数时间。

模拟值、解析值、π 的数字三者完全吻合——`make bench` 会逐位比对并打印结果。

---

## 性能与精度

在一台普通 Linux 虚拟机（gcc 11，-O2）上的实测：

```
   n        模拟值                  精确值 耗时(ms)    ns/碰撞
   8          31415                   31415       1.3       41.3
  10         314159                  314159      12.6       40.2
  12        3141592                 3141592     126.6       40.3
  13        9934588                 9934588     398.4       40.1
  14       31415926                31415926    1260.1       40.1
----------------------------------------------------------------------
合计 45945005 次碰撞，约 2 s，平均 40~50 ns/次；不一致 0 项
```

- 单次碰撞约 **40~50 ns**，且与 n 无关（事件驱动的好处：每次碰撞的代价是常数）。
- 4594 万次碰撞后，动能相对漂移仍在 **1e-13** 以内（`make test` 会断言）。
- 物块位置从不越过墙面，也从不互相重叠（同样有断言）。

---

## 代码结构

```
Physics Engine/
├── physics.h / physics.c     纯 C99 物理核心：事件驱动碰撞、能量守恒
├── analysis.h / analysis.c   精确计数：内嵌 400 位 π，十进制大数取整
├── render.h / render.cpp     EasyX 绘制层（只画，不算）
├── app.h / app.cpp           播放调度：三种模式、按键、帧率控制
├── main.cpp                  命令行入口：交互 / 基准 / 直接出数
├── OrginCode.cpp             旧版单文件实现，仅作对照，不参与编译
└── Physics Engine.vcxproj    VS 工程（已内置 /utf-8、Unicode、Release 优化）

tests/
├── test_core.c               150 项断言：计数表、模拟一致性、能量、穿透、边界、渲染冒烟
└── mock/                     Linux 下的 graphics.h / windows.h / conio.h 替身
```

```mermaid
flowchart LR
    A["main.cpp<br/>命令行 / 交互输入"] --> B["app.cpp<br/>播放调度 · 三种模式"]
    B --> C["physics.c<br/>事件驱动碰撞"]
    B --> D["render.cpp<br/>EasyX 绘制"]
    C --> E["analysis.c<br/>十进制大数 π"]
    E --> D
    C -.-> F["tests/test_core.c<br/>150 项断言"]
```

绘制层依赖 EasyX，物理与计数层零依赖——所以 CI 可以在 Linux 上用 `graphics.h` 替身把渲染层也编译一遍，保证它不会在 Windows 上突然编译不过。

---

## 测试

```
$ make test
Physics Engine 单元测试
== 精确计数表 ==
== 偶数 n 的 pi 前缀性质 ==
== 模拟 vs 解析（n=1..13） ==
== 能量守恒 ==
== 不穿墙 / 不重叠 ==
== pe_run_time 与 pe_run_events 等价 ==
== 内嵌常数 ==
== 边界条件 ==
== 大 n ==
== 渲染冒烟 ==
----------------------------------------
通过 150 项，失败 0 项
```

其中"模拟 vs 解析"这一项，是真的把 n=1…13 共 1450 万次碰撞跑完之后再去比对字符串的。

---

## 常见问题

**Q：为什么 n 必须是偶数才有 π 的数字？**
n 为奇数时 $\pi/\theta\approx\pi\sqrt{10}\cdot10^{(n-1)/2}$，得到的是 9.934588… 的数字（99、993、9934…），规律依然存在，只是不再是 π 本身。程序对奇偶都给了精确值，界面上也会标注对照的是 π 还是 π√10。

**Q：n 能取到多大？**
演示上限 60；精确计数上限 300（受内嵌 400 位 π 限制），超出请自行加长数字表。

**Q：为什么 n ≥ 14 直接给答案，不模拟了？**
n=14 需要 3141 万次碰撞（约 1.3 秒），n=16 是 3.1 亿次（约 12 秒），n=18 是 31 亿次。与其让用户盯着一个跑不完的进度条，不如直接用精确算法给出同一个答案——`make bench` 会把两者逐位对上给你看。

**Q：编译报 `graphics.h: No such file or directory`？**
没装 EasyX。去 [easyx.cn](https://easyx.cn/) 下载对应 VS 版本的安装包，双击安装即可。

**Q：中文显示成乱码？**
新工程已经内置 `/utf-8`。如果你是新建工程手动拷贝源码，请到 项目属性 → C/C++ → 命令行 → 其他选项 里加 `/utf-8`，并把字符集设为 Unicode。

**Q：能移植到 Linux / macOS 吗？**
物理和计数核心（`physics.c`、`analysis.c`）是纯 C99，`make test` 就能在 Linux 上跑。图形界面依赖 EasyX（Windows GDI），要移植得换 SDL/raylib 之类，绘制层只有 300 行，替换成本不高。

---

## 许可与联系

MIT License · 见 [LICENSE.txt](LICENSE.txt)

- 邮箱：cpx5210375@gmail.com
- GitHub：[@MKSW1](https://github.com/MKSW1)
- 项目主页：https://github.com/MKSW1/Physics-Engine

> 这个问题的原始出处是 Galperin 的"撞块计算 π"（*Playing pool with π*，2003）。本项目把它做成了一个可以跑、可以调、也可以验证的实现。
