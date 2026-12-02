# Mertens 单侧平滑与打包核验实测

> 贡献者：feng-ruijie（GitHub PR #1，2026-12-02 合并）。
> 性质：外部贡献的实验记录与代码；维护者尚未独立复核全部数值结论，本文不改变本库 §0 的“纯内核 0.94 = NO-GO”结论。
> 授权：随本仓库以 CC BY 4.0 归档，引用请注明作者；如作者另有声明，以作者声明为准。

对应的公开练习是 $10^{12}<x\le10^{14}$ 上的 Mertens 下界。已有 Lean 归约把它化为零点区间表和有限谱和上界。这里给出数学路线、全量数值实验和可生成的 Lean 内核样本，供后续研究 `0.94` 的单侧子题。 [题台命题](https://www.goldbach.tech/api/task?lemma=L-goldbach-cut-ac47ff306746681c7cc0ecdc) · [通用 Lean 组件与复跑说明](https://github.com/Crescent12138/goldbach-grh-circle-toolkit/pull/82)

## 与 Büthe 的差异和节省的工作量

Büthe 在 $x$ 两侧的短邻域使用 Logan 核平滑，配合 FFT 与带限插值得到 $|x-\psi(x)|\le0.94\sqrt{x}$。他的实现已批量求三角和。我们的数学改动是对 $x$ 左边做两次正的紧支撑平均，专门给 $x-\psi(x)$ 做界。取 $r\in[u,1]$ 和 $s\in[v,1]$，其归一化密度分别正比于 $r^{\lambda-1}$ 与 $s^{2\lambda-1}$。由单调性直接得到 $\mathbb E[\psi(xrs)]\le\psi(x)$。在 RH 下，配对零点的权重由下面的乘积给出。 [Büthe 第 3–4 节](https://arxiv.org/html/1511.02032v2#S3)

\[
W(\rho)/\rho,\qquad
W(z)=K_{u,\lambda}(z)K_{v,2\lambda}(z),\qquad
K_{a,p}(z)=\frac{p}{1-a^p}\frac{1-a^{z+p}}{z+p}.
\]

这给自然的 $O(|\operatorname{Im}\rho|^{-3})$ 高位权重衰减，并把平滑主项损失显式写成 $x(1-W(1))$。在 Mertens 低段，Abel 转移已在 Lean 中核验，只需 $x-\psi(x)\le 2.964\times10^{-6}x+0.8556\sqrt{x}$。按这个误差选 $u=0.999996984$、$v=0.999997853$、$\lambda=410901.5$，截断高度取 $1,132,490$。Büthe 在同一数量级的一个点 $x\approx3.62\times10^{13}$ 使用的截断高度约 $9.18\times10^8$。高度相差约 810 倍，其中包括两条路线目标误差和适用范围的差异。 [Büthe 的实测参数](https://arxiv.org/html/1511.02032v2#S6) · [Mertens 下界的原始用途](https://arxiv.org/html/2208.01229#S3)

核验侧的改动是把复卷积写成三次打包整数乘法，并用位掩码一次比较整批有符号字段。连续单元用四点三次插值的 Bernstein 控制值和四阶余项收口。定号侧利用固定 Riemann–Siegel 截断长度成带求 Dirichlet 主和，再插值到括区两端。每行半宽可按定号难度选取，然后给纵坐标偏移统一记账。低位行可单独走 Euler–Maclaurin。

## 已复核的规模

| 实验 | 数据和耗时 | 覆盖范围 |
| --- | --- | --- |
| 自适应括区候选 | 2,001,050 行，1,985 个低位行标记为 Euler–Maclaurin | BigInt 复核位置正性、相邻区间分离、截断、加权扰动和逆平方质量。较高行的 Hardy $Z$ 定号筛选使用浮点 |
| 主和批量计算 | 406 段，3,998,130 个端点，约 29 秒 | 数值主和，抽查 489 个直接求和值，最大差约 $7.3\times10^{-11}$ |
| 全相位网格 | 3,219,251 个点，网格及两组控制值的最大值约为 $-0.24227$、$-0.24208$、$-0.24258$，约 74 秒 | 定点网格值及两组 Bernstein 控制值都通过 $-0.24$ 的数值门限 |
| Lean 小窗 | 真实候选表生成十个矩，933 个节点，生成源码约 936 KiB，用 `decide +kernel` 核验 | 整数运算及其控制值比较，输入系数的数学误差需要另给证书 |
| Lean 旋转因子 | 65,536 个字段，5.4 秒，约 3.2 GiB 峰值 | 内核直接生成定点值，全部字段范围守卫与 64 个标量对照点通过 |
| Lean 逐条对照 | 128 个实际高位括区，64 秒编译、70 秒本地重放，约 103 MiB 编译文件 | 两端符号和逐行区间端点都通过 Lean，供比较直接证书的体积 |

数值计时来自 Windows 的单机实测。自适应宽度的配对扰动上界取 $0.077$，整数候选合计 $0.06888517088569054$。逆平方质量的候选下界为 $0.02309379471392417$。具体定理还需给每行的区间存在性，以及从根位置和核系数到连续谱和的全量误差证明。

## 复跑

采用 Node.js、支持 `__int128` 的 C++20 编译器和 GNU MP。`bundle` 为本目录的绝对路径。输出放在临时目录，使用 Lean 4.36.0。Odlyzko 原始表约 36 MB，SHA-256 为 `2ef7b752c2f17405222e670a61098250c8e4e09047f823f41e2b41a7b378e7c6`。 [原始零点表](https://www-users.cse.umn.edu/~odlyzko/zeta_tables/)

```sh
bundle=/path/to/goldbach-094-cert/07-contributions/2026-12-02_feng-ruijie_mertens-one-sided-packed
work=$(mktemp -d)
curl -fL https://www-users.cse.umn.edu/~odlyzko/zeta_tables/zeros6 -o "$work/zeros6.txt"
sha256sum "$work/zeros6.txt"
g++ -std=c++20 -O3 "$bundle/src/phase-packed-data.cpp" -lgmp -o "$work/phase-packed"
g++ -std=c++20 -O3 "$bundle/src/dirichlet-band.cpp" -lgmp -o "$work/dirichlet-band"
cd "$work"

# Lean 小窗
./phase-packed emit-window ActualPackedWindow.lean
lean --root="$bundle/src" -o "$work/PackBench.olean" "$bundle/src/PackBench.lean"
LEAN_PATH="$work${LEAN_PATH:+:$LEAN_PATH}" lean -M7600 ActualPackedWindow.lean

# 全量数值实验
MERTENS_ADAPTIVE_RADII_OUTPUT="$work/radii.bin" node "$bundle/src/select-radii.mjs" zeros6.txt 1132490 > radii.json
node "$bundle/src/verify-radii.mjs" zeros6.txt radii.bin
./dirichlet-band --adaptive zeros6.txt radii.bin
./phase-packed full masked
```

在 Windows MinGW 上可把 `-lgmp` 换成 Lean 工具链中的 `lib/libgmp.a`，两条 C++ 命令都适用。可先跑 `dirichlet-band zeros6.txt 398 0.00009` 做高位带主和抽样，再扩大到 `--adaptive`。小窗的两个 `#print axioms` 预期只报告 `[propext, Quot.sound]`。

## `0.94` 上仍需验证的环节

- 先选单侧目标和有限子区间，重算平滑与尾项预算。现有 $1.98\times10^{-6}x$ 的平滑损失上界在 $x=10^{12}$ 就达到 $1.98\sqrt{x}$，所以 `0.94` 需要调整窗口参数并重估截断和带符号相位和。
- 用可核验的定点符号计算生成全批括区。为低位及困难行保留回退，随后整批检查相邻区间和质量。`zeros6` 表在程序中提供候选中心。
- 把经认证的权重和旋转因子接到打包卷积，证明每个网格单元的连续上界，再把插值、尾项与未列零点或额外重数合并。已有的小窗测出了批量整数核验的一个实际落点。

这组实验补充了逐条算术吞吐的基线。后续节省时间最明确的方向，是在窄带上先验一整批真实输入，再把已经核验过的零点区间用于同一高度范围内的多个相位窗口。 [原有 MVA 报告](../../04-mva-tests/cert_mva-2026-12-01/REPORT.md) · [通用 Lean 组件](https://github.com/feng-ruijie/goldbach-grh-circle-toolkit/tree/bfd3555023bbb1d969e70b59cfd92f64b48200ae/research_handoff/chebyshev-certificates)
