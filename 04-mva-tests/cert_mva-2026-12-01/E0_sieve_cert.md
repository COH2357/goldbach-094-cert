# E0 · 两个 0.94 筛法证书（ψ(x) 区间包围链）文件剖析

分析对象（**只读，未编译**）：`lean/Conjectures/Cuts/Taska94d632967570e9e5d4aeac8.lean`（**A94**，[1e8,1e10]）、
`lean/Conjectures/Cuts/Task7297637066adea8289a754b2.lean`（**7297**，[1e6,1e8]）。
同一模板的两个区间：都要证 `|ψ(x)−x| ≤ 0.94·√x`；A94 题面写 `0.94`，7297 用 `BoundOn 47 50`（47/50 = 0.94）。

## 0. 速览

| 量 | A94 | 7297 |
|---|---|---|
| 磁盘字节 | **1,553,291** | **198,258** |
| 行数 / 平均字节每行 | 9,941 / **156.25** | 2,777 / **71.39** |
| 声明总数 | 959 | 160 |
| 数据编码 | 十六进制打包 `Nat`（`PackedPage`/`CurvePageTree`）+ 十进制大整数区间端点 | `St = ⟨ℕ,ℕ,ℕ,ℕ⟩` 十进制定点（D=10^30） |
| 记录数 | 2,646 个 hex 载荷（另 260 个 guard 步） | 108 个 `Step` 区间段 |
| 字节/记录 | **587.0**（hex 口径） | **1,835.7**（段口径） |
| 决定数据 | `decide +kernel` 591 处，`native_decide` **0** | `decide +kernel` 116 处，`native_decide` **0** |
| `axiom`/`sorry`/`unsafe` | 0 / 0 / 0 | 0 / 0 / 0 |

## 1. 文件基本量（口径）

`[System.IO.File]::ReadAllBytes($f).Length` 取磁盘字节；`\n` 计数取行数（两文件均以换行结尾，与 `read` 报的 9941/2777 一致）。
- A94：换行 9,941，**CRLF**（正文 1,533,409 B + 2×9,941 = **1,553,291** 逐字节吻合）；UTF-8 数学符号（`⟨⟩ℕ≤ℝ·→×∈∧∀∑`）额外 20,740 B。
- 7297：换行 2,777，**CRLF**（192,704 + 2×2,777 = **198,258** 吻合）；多字节额外 5,395 B。
- 平均字节/行 = 磁盘字节 ÷ 行数 = 1,553,291/9,941 = **156.25**；198,258/2,777 = **71.39**。

## 2. 结构：命名空间与声明

**A94** 全文在根命名空间 `ChebyshevRangeA94d`（L22 → `end` L9920）内，约 50 个 `section … end` 包着子命名空间
（`namespace` 61 处、`section` 51 处）：
`PsiWalkFive`（L68,101,275,568,759,1203,1274,1452,1796,1851,1998,2023,2090,3187）、
`PsiWalkFive.Cert`(L5552)、`TernaryAuxFive.RSBounds.PsiSieveEndpointReduction`(L950)、`…PsiSieveBlockReduction`(L1106)、
`TernaryAuxFive.Prelim.RamPf`(L1148)/`.LogWalk`(L1811)、`PsiSemi`(L3387)、`PsiHybrid`(L3421)、`PsiPoly`(L3866)、
`PsiLogGrid`(L3622,3744,3780,4153,5282,5360,5531,6477,7150,7290,7834)、`PsiPacked`(L4180,4243,4505,7776)、
`PsiVariantWalk`(L8102)、`PsiLowAnchor`(L5711,6689)、`PsiPrefix`(L6760)、`PsiAffine`(L8245,**L8339–9916 证书数据区**)。
声明 **959**（正则 `^\s*(private|protected|noncomputable|scoped)*(theorem|def|lemma|structure|abbrev|instance|example|inductive)\b`）：
`def` **524**、`theorem` **418**、`abbrev` 7、`structure` 6、`inductive` 4、`lemma` 0。
数据/证书层具名声明：`basePrimes` `D`(=10^30) `baseCover` `St` `logIncLo/Hi` `guardUp/Low` `blockStep` `sieveK`
`primeBitsOf` `HalfMask` `swarK` `powsK` `PowSpec` `checkSegK` `walkK` `BaseFacts` `BoundOn` `PPExact` `blockLoopK`
`seg_chain` `Step` `isPr` `chainK` `encK` `baseBits` `baseFacts` `checkSegKShared` `pat6XK` `comb6K` `sieve6K`
`SeedFacts` `seedTable` `seedFacts` `C32` `sieveRoughC32` `roughChunks` `PrimeBank` `roughRange` `expectedPage`
`tabTree` `certifiedBank` `certifiedBank_spec` `logTwoBounds` `logBaseBounds` `logLowTable` `logHighTable`
`tableCorrect` `gridScale` `rawBounds` `tagOK` `tightOK` `tightOK_all` `PackedPage` `PageTree` `pages`
`data0 … data255` `curveBranch0 … curveBranch18` `curvePageTree` `curveLower/Upper` `curveAudit_verified`
`DualState` `RangeBoth` `DualGuardStep`(+`.comp`) `guard_stepW` `preExact_stepW` `preCert0_box`
`guardCert0_box … guardCert8_box` `guardCert0 … guardCert8` `allPreSteps` `allGuardSteps`。

**7297** 有 160 个声明（`theorem` **117**、`def` **40**、`structure` 3），5 个命名空间：
`PsiFinite`(L47,137,307,598,794,1355,1426,1604,1948,2092,2239)、`PsiFinite.GoldbachChebyshev`(L2264–2770)、
`TernaryGoldbach.RSBounds.PsiSieveEndpointReduction`(L985)、`…PsiSieveBlockReduction`(L1230)、
`TernaryGoldbach.Prelim.RamPf`(L1290)/`.LogWalk`(L1969)。
声明：`basePrimes` `brk` `D` `baseCover` `St` `sieveK` `primeBitsOf` `Encl` `BoundOn` `Step` `EStep`
`checkSegKShared` `seedTable` `seedOkK` `chain0 … chain3` `initialEnclosure` `lowerRange`。

## 3. 数据编码（verbatim 样例，截断 ~200 字符）

**(a) A94 位打包页（占全文 43.6%）**——`structure PackedPage where anchor/size/headBits/fieldBits/body : Nat`，
`body` 是打包位串，写成十六进制 `Nat` 字面量。L4244（17 KB 级行，截断）：
```lean
private def data0 : PageTree := (.branch (.branch (.branch .zero (.leaf ⟨816452,210,20,16,0x20089b4d3cb236ab268c207c1e760825020a85292481441f33ddc3bd02f8218db04278045f2bff29ea23a71f…
```
L7186（`curveBranch14`，整行 **17,090** 字符，全文件最长行，截断）：
```lean
private def curveBranch14 : CurvePageTree := (.branch (.branch (.branch (.branch (.branch (.leaf 0x178a0b181aec1d6317885b591b0b22ae1786a6921b513fea178…
```
L3658（log 表：单行一个 4,072-bit 的 `Nat`；`logHighTable` 同形于 L3660）：
```lean
def logLowTable : ℕ := 0x344b30b844370ccfc8a579b68a00000034177d8c31cc8c4ddcd024613500000033e2f328f70d73bef54156631d00000033ad8a7120cb44d69f808e32fc00000033773beb6333b5c9441fbaa885…
```

**(b) A94 guard 链：6 个十进制大整数/步**（L8230、L9822，截断）：
```lean
def DualGuardStep (a qLo qHi b zLo zHi : ℕ) : Prop :=
  DualState a qLo qHi → DualState b zLo zHi ∧ RangeBoth a b
    guard_stepW hp hc ht PsiLowAnchor.powWin8 (by decide) (by decide) 13 (by decide) (by decide) 16 7906279440 26214203409031268 26214215252335767 26388681780746338 26388693655730603 (by decide) (by decide) (by decide) (by decide) (by decide +kernel)
```

**(c) 7297：`St` 四元组 + 定点大整数**（L155、L1433、L2661）：
```lean
structure St where
  plo : Nat
  phi : Nat
  llo : Nat
  lhi : Nat
def Encl (A : ℕ) (s : St) : Prop :=
  (s.plo : ℝ) ≤ D * Chebyshev.psi A ∧ D * Chebyshev.psi A ≤ s.phi ∧
    (s.llo : ℝ) ≤ D * Real.log A ∧ D * Real.log A ≤ s.lhi
  have check82 : checkSegKShared 47 50 73410321 11 256 ⟨73411697865033813228322426901537128072, 73412682800820982805544653156941765648, 18111427807805464606585774696104, 18111579026771696676402231243919⟩ = some ⟨74459252386902603447012024399313039673, …
```

## 4. 记录数与 bytes/record

**A94**——全文正则 `0x[0-9a-fA-F]+` 交叉核对：**2,646 个 hex 字面量，884,810 个十六进制位 = 3,539,240 bit**，均值 334.4 位/字面量。
分解：`data0..data255` 的 **2,044** 个 `⟨a,b,c,d,0x…⟩` 页叶（576,096 hex 位）+ `curveBranch0..18` 的 **600** 个 `(.leaf 0x…)`
（306,678 位）+ 2 张 log 表（各 1,018 位）= 2,646 ✓；`576096+306678+2×1018 = 884810` ✓（两条独立算法吻合）。
最大单块数据区 **L4244–L4500（`data0…data255` + `def pages`）= 676,688 B = 43.6%**；次大 L7172–L7190（`curveBranch0..18`）= 320,092 B；
两块合计 996,780 B = **64.2%**。

| 记录口径 | 记录数 | bytes/record |
|---|---|---|
| 打包 hex 载荷（2044 页叶 + 600 曲线叶 + 2 表） | **2,646** | 1,553,291 / 2,646 = **587.0** |
| 仅页叶（摊全文 / 只算所属字面量区） | 2,044 | 759.9 / **331.1**（676,688/2,044） |
| `DualGuardStep` 步（摊全文 / 只算 guard 行） | **260** | 5,974.2 / **311.6**（81,017/260） |

其它内联表：`basePrimes` **309** 个素数（3…2053，1,839 B）、`seedTable` **308** 个三元组（5,621 B）、`roughChunks` **11** 个 `C32`（各 15 个三元组）。

**7297**——**108** 个段记录（`have checkN : checkSegKShared …` 108 行 = `have hN : Step …` 108 行；`chain0..chain3` 各 27 段，27×4=108 ✓）；
段相关行（`checkSegKShared|: Step |step_of_seg`）合计 **88,860 B = 45.5%**。
| 口径 | 记录数 | bytes/record |
|---|---|---|
| 段（摊全文） | **108** | 198,258 / 108 = **1,835.7** |
| 段（只算段相关行） | 108 | 88,860 / 108 = **822.8** |

## 5. 证明技术（全文正则计数，`\b…\b`）

| 关键字 | A94 | 7297 | | 关键字 | A94 | 7297 |
|---|---|---|---|---|---|---|
| `decide`（词） | **2,809** | **233** | | `linarith` | 69（+`nlinarith` 42） | 25（+23） |
| `decide +kernel` | **591** | **116** | | `ring` | 117 | 56 |
| `by decide`（含 +kernel） | 2,780 | 119 | | `simp` | 261 | 82 |
| `native_decide` | **0** | **0** | | `rfl` | 242 | 309 |
| `omega` | 511 | 129 | | `exact` | 483 | 140 |
| `norm_num` | 48 | 26 | | `by_cases` | 95 | 25 |

结论：**数据段一律 `decide +kernel`**（kernel 级归约，不产生 `Lean.ofReduceBool`），**零 `native_decide`**；
实数端点/渐近部分才用 `omega`/`norm_num`/`linarith`/`ring`。A94 的 260 个 `have hN : DualGuardStep` 中
**180** 个由 `guard_stepW … (by decide +kernel)` 消解、**80** 个由 `by decide` 直接判定（逐行看下一行首个匹配），
再用 `DualGuardStep.comp` 串成 9 个 `guardCertN`（+1 个 `preCert0`）。

## 6. `set_option`（全部在行首，verbatim；A94 共 50 行，`maxRecDepth` 10 / `maxHeartbeats` 40）

```
L70, L3120:                                    set_option maxRecDepth 1000000 in
L4634, L4702, L4770, L4838:                    set_option maxHeartbeats 8000000 in
L5608..L5693 (step 5, 18 处):                  set_option maxHeartbeats 400000000 in
L7947/7948, 7958/7959, 7969/7970, 7980/7981, 7991/7992, 8002/8003, 8013/8014, 8024/8025:
                                               set_option maxRecDepth 100000 in
                                               set_option maxHeartbeats 400000000 in
L9338, 9355, 9439, 9527, 9557, 9597, 9649, 9717, 9785, 9841:  set_option maxHeartbeats 25600000 in
```
**7297 共 5 行**：
```
L49:                                set_option maxRecDepth 100000 in
L2319, L2431, L2543, L2655:         set_option maxHeartbeats 40000000 in
```

## 7. 最终定理（verbatim）

A94（L9924-9925；L9920 已 `end ChebyshevRangeA94d`，定理用全名写在根下）：
```lean
theorem Conjectures.Cuts.Taska94d632967570e9e5d4aeac8 :
    ∀ (x1 : ℝ), (10 : ℝ) ^ (8 : ℕ) ≤ x1 → x1 ≤ (10 : ℝ) ^ (10 : ℕ) → |Chebyshev.psi x1 - x1| ≤ 0.94 * √x1 ∧ (0 : ℝ) ≤ x1 := by
```
7297（L2772）：
```lean
theorem Conjectures.Cuts.Task7297637066adea8289a754b2 : (∀ (x1 : ℝ), (10 : ℝ) ^ (6 : ℕ) ≤ x1 → x1 ≤ (10 : ℝ) ^ (8 : ℕ) → |Chebyshev.psi x1 - x1| ≤ 0.94 * √x1) := by
```
内部收尾——7297 L2767 / A94 L9912-9914：
```lean
theorem lowerRange : BoundOn 47 50 10000 100005648 :=
  (((chain0.comp chain1).comp (chain2.comp chain3)) initialEnclosure).2
theorem allGuardSteps (hp : FactorsExact) (hc : CurveFitsBoth) (ht : AllTags) :
    DualGuardStep 98582544 250524677350232 250526550715181 10001334288 33511507365408648 33511520406076527 :=
  ((((((guardCert0 hp hc ht).comp (guardCert1 hp hc ht))).comp (((guardCert2 hp hc ht).comp (guardCert3 hp hc ht))))).comp …
```

## 8. `axiom` / `sorry` / `unsafe`

两文件全部 **0**：`\baxiom\b`=0、`\bsorry\b`=0、`\bunsafe\b`=0、`\badmit\b`=0、`\bopaque\b`=0、`\bpartial\b`=0、
`@[implemented_by]`=0、`\bnative_decide\b`=0。数据全靠 `decide +kernel` 的 kernel 归约，没有加公理的捷径。

## 9. 行数 / 平均字节

| | 行数 | 磁盘字节 | 正文字节 | 平均字节/行 | 最长行 | >400 字符行 |
|---|---|---|---|---|---|---|
| A94 | **9,941** | 1,553,291 | 1,533,409 | **156.25** | 17,090（L7186） | 300（其中 283 行 >1000） |
| 7297 | **2,777** | 198,258 | 192,704 | **71.39** | 368 | 0 |
