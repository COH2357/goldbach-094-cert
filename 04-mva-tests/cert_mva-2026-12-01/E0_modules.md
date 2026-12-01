# E0 模块审计：三个 Zeta 文件的接口与可复用性

只读审计，未编译。文件规模：`ZetaTruncatedExplicitPsi.lean` 875 行 / 44,763 B；`ZetaZeroCountExplicit.lean` 12,683 行 / 609,551 B；`RhZetaZeroSum.lean` 24 行 / 1,107 B。

**总结论**：三个文件的最终定理都是**无 `sorry` 槽的闭式 `Real` 误差上界**（`RhZetaZeroSum` 例外，它要求 `RiemannHypothesis`）。
但零点集合 `Z` 在两个大文件里都是**存在量化 + `↔` 成员刻画**，不可计算、不可枚举、无坐标数值。
故它们只能当"误差预算/尾界"的证明底座，**不足以**直接产出可复算的数值证书。

---

## 1. `ZetaTruncatedExplicitPsi.lean`

### 1.1 import（第 1–20 行，逐字）

```lean
import Conjectures.Goldbach.RhSchoenfeldPsi
import Mathlib.Analysis.Analytic.Order
import Mathlib.Analysis.Complex.Basic
import Mathlib.Analysis.Complex.ExponentialBounds
import Mathlib.Analysis.Normed.Group.InfiniteSum
import Mathlib.Analysis.Real.Pi.Bounds
import Mathlib.Analysis.SpecialFunctions.Pow.Complex
import Mathlib.Analysis.SpecialFunctions.Pow.Real
import Mathlib.NumberTheory.ArithmeticFunction.VonMangoldt
import Mathlib.NumberTheory.LSeries.RiemannZeta
import Mathlib.Tactic.FieldSimp
import Mathlib.Tactic.GCongr
import Mathlib.Tactic.Linarith
import Mathlib.Tactic.NormNum
import Mathlib.Tactic.Positivity
import Mathlib.Tactic.Ring
import Mathlib.Topology.Algebra.InfiniteSum.Real
import Mathlib.Analysis.SpecialFunctions.Log.Basic
import Mathlib.NumberTheory.LSeries.ZetaZeros
import Mathlib.Analysis.SpecialFunctions.Log.Deriv
```

唯一项目内依赖 `Conjectures.Goldbach.RhSchoenfeldPsi` 已在仓库索引中（见 §4）。

### 1.2 最终定理（第 866–867 行，逐字）

```lean
open SchoenfeldRH in
theorem Conjectures.Goldbach.ZetaTruncatedExplicitPsi :
    (∀ x T : ℝ, 2 ≤ x → 3 ≤ T → ∃ Z : Finset ℂ, (∀ s : ℂ, s ∈ Z ↔ 0 < s.re ∧ s.re < 1 ∧ |s.im| ≤ T ∧ riemannZeta s = 0) ∧ ‖((∑ n ∈ Finset.Icc 1 ⌊x⌋₊, (x - (n : ℝ)) * ArithmeticFunction.vonMangoldt n : ℝ) : ℂ) - (((x ^ 2 / 2 : ℝ) : ℂ) - ∑ ρ ∈ Z, ((analyticOrderNatAt riemannZeta ρ : ℕ) : ℂ) * (x : ℂ) ^ (ρ + 1) / (ρ * (ρ + 1)))‖ ≤ 2 * x ^ 2 * (Real.log T + 5) / T + 4 * x) := by
```

- **无假设**（`open ... in` 只开命名空间）。RHS 为 `Real`：`2x²(log T+5)/T + 4x`。
- 零点是 `∃ Z`，由 `↔` 刻画：用户不必提供 `Z`，也拿不到 `Z` 的具体元素。
- 更强的可复用版是 `GoldbachRealPsi.first_premise`（第 620 行，误差 `4x`，全无限和）：

```lean
theorem first_premise :
    let K := {z : ℂ // 0 < z.re ∧ z.re < 1 ∧ riemannZeta z = 0}
    let f (x : ℝ) (z : K) := (analyticOrderNatAt riemannZeta z.val : ℂ) *
      (x : ℂ)^(z.val+1)/(z.val*(z.val+1))
    ∀ x : ℝ, 2 ≤ x → Summable (f x) ∧
       ‖((∑ n ∈ Finset.Icc 1 ⌊x⌋₊, (x - (n : ℝ)) * vonMangoldt n : ℝ) : ℂ) -
         (((x^2/2 : ℝ) : ℂ) - ∑' z, f x z)‖ ≤ 4*x
```

### 1.3 可复用定义/定理（逐字签名，节选）

```lean
-- ZeroReciprocalConstant.norm_sum_bound（第 59 行）
theorem norm_sum_bound {ι : Type*} (w : ι → ℂ) (m : ι → ℕ) {c : ℝ}
    (hstrip : ∀ i, 0 < (w i).re ∧ (w i).re < 1)
    (hc : c < 1/20)
    (hs : HasSum (fun i => (m i : ℂ) * (1/(1-w i) + 1/w i)) (c:ℂ)) :
    Summable (fun i => (m i : ℂ) / (w i*(w i+1))) ∧
      ‖∑' i, (m i : ℂ) / (w i*(w i+1))‖ ≤ 1/10
-- XiZetaOrder（第 142/149/165 行；xi、hform、hstrip 为 section 变量，使用时是显式参数）
theorem zero_iff (s : ℂ) (h : 0 < s.re ∧ s.re < 1) :
    riemannZeta s = 0 ↔ xi s = 0
theorem order_eq (ha : Differentiable ℂ xi) (s : ℂ) (h : 0 < s.re ∧ s.re < 1) :
    analyticOrderNatAt riemannZeta s = analyticOrderNatAt xi s
def zeroEquiv : {w : ℂ // xi w = 0} ≃
    {w : ℂ // 0 < w.re ∧ w.re < 1 ∧ riemannZeta w = 0}

-- ZetaTrivialSeries（第 178–179、206 行）：平凡零点整块可和，界 ≤ 1
noncomputable def point (k : ℕ) : ℂ := -(2*((k:ℂ)+1))
noncomputable def correction (x : ℝ) (k : ℕ) : ℂ :=
  ((x:ℂ) ^ (point k+1) - 1) / (point k*(point k+1))
theorem bound (x : ℝ) (hx : 1 ≤ x) :
    Summable (correction x) ∧ ‖∑' k, correction x k‖ ≤ 1
-- RealPsiAlgebra（第 228、255 行）
def e (x : ℝ) (w : ℂ) := ((x:ℂ)^w-(x:ℂ)⁻¹)/(w*(w+1))
theorem assemble {ι : Type*} (x : ℝ) (hx : 2 ≤ x) (w : ι → ℂ) (m : ι → ℕ) (P : ℂ)
    (hconst : Summable (fun i => (m i:ℂ)/(w i*(w i+1))) ∧
      ‖∑' i, (m i:ℂ)/(w i*(w i+1))‖ ≤ 1/10)
    (hpair : Summable (fun i => (m i:ℂ)*e x (w i)))
    (hP : P = (x:ℂ)*(e x 1 - (Real.log (2*Real.pi):ℂ) * (1-(x:ℂ)⁻¹)
       - (∑' i, (m i:ℂ)*e x (w i)) - ∑' n, e x (ZetaTrivialSeries.point n))) :
    let term := fun i => (m i:ℂ)*(x:ℂ)^(w i+1)/(w i*(w i+1))
    Summable term ∧ ‖P-(((x^2/2:ℝ):ℂ)-∑' i,term i)‖ ≤ 4*x
-- UnconditionalZeroTail（第 650/684/710/712 行）：无条件零点尾质量界
noncomputable def kernel (t : ℝ) (z : ℂ) : ℝ :=
  (1 / (((t + 1/2 : ℝ) : ℂ) - z) + 1/z).re
theorem finite_tail {ι : Type*} (z : ι → ℂ) (m : ι → ℕ) {t c : ℝ} (ht : 3 ≤ t)
    (strip : ∀ i, 0 < (z i).re ∧ (z i).re < 1)
    (H : HasSum (fun i => (m i : ℝ)*kernel t (z i)) c)
    (hc : c ≤ Real.log t / 2 + 2)
    (F : Finset ι) (hF : ∀ i ∈ F, t < |(z i).im|) :
    ∑ i ∈ F, (m i:ℝ)/|(z i).im|^2 ≤ 2*(Real.log t+5)/t
abbrev CriticalZero := {z : ℂ // 0 < z.re ∧ z.re < 1 ∧ riemannZeta z = 0}
theorem transported_tail (xi : ℂ → ℂ) (hd : Differentiable ℂ xi) ... :
    ∑ j ∈ F, (analyticOrderNatAt riemannZeta j.val : ℝ)/|j.val.im|^2 ≤
      2*(Real.log t+5)/t
```

另有若干通用模板可取用（签名长，此处只记形状，正文已核对）：`RealPsiFinish.from_real_formula`（第 301 行，由任意 `ξ` 的 Hadamard 数据生成 ψ 公式）、`SchoenfeldRH.Explicit.explicit_formula_real`（第 448 行，Perron 加权显式公式，含平凡零点项）、`SchoenfeldRH.Explicit.perron_weighted_real`（第 372 行）、根级 `psi_from_positive_kernel`（第 760 行，把 4x 与尾界拼成最终定理的 `∃ Z` 版本）。

### 1.4 证明在做什么

`norm_sum_bound`（零点倒数常数 ≤ 1/10）→ `XiZetaOrder`（ξ 零点与临界带 ζ 零点等价、重数对齐）→ `ZetaTrivialSeries`（平凡零点整块求和 ≤ 1）→ `RealPsiAlgebra.assemble` + `RealPsiFinish.from_real_formula`（组装 `Σ_{n≤x}(x-n)Λ(n)` 的显式公式，误差 4x）→ `UnconditionalZeroTail`（尾质量 `Σ ord/|im|² ≤ 2(log t+5)/t`）→ `psi_from_positive_kernel`（把 `Σ' = Σ_{|im|≤T} + tail` 用三角不等式合成 `2x²(log T+5)/T + 4x`）。

### 1.5 危险构造

`axiom` 无；`sorry` 无；`native_decide` 无；`admit` 无；`set_option` **无**。（`private` 声明较多，如 `unitFactor`、`kernel`、`budget`，用户不可复用。）

---

## 2. `ZetaZeroCountExplicit.lean`

### 2.1 import

第 1–100 行，**全部为 Mathlib，无任何项目模块**（该文件自包含）。逐行形式为 `import <下列模块>`，按文件顺序（每行列出 10 个）：

```text
Algebra.Group.Submonoid.BigOperators; Algebra.Order.Field.GeomSum; Analysis.Analytic.IsolatedZeros; Analysis.Asymptotics.Lemmas; Analysis.Calculus.DSlope; Analysis.Calculus.Deriv.MeanValue; Analysis.Calculus.Deriv.Mul; Analysis.Calculus.Deriv.Pow; Analysis.Calculus.Deriv.Slope; Analysis.Calculus.Deriv.Star
Analysis.Calculus.LogDeriv; Analysis.Calculus.MeanValue; Analysis.Calculus.ParametricIntegral; Analysis.Complex.AbsMax; Analysis.Complex.BorelCaratheodory; Analysis.Complex.CauchyIntegral; Analysis.Complex.Circle; Analysis.Complex.Convex; Analysis.Complex.Exponential; Analysis.Complex.ExponentialBounds
Analysis.Complex.HasPrimitives; Analysis.Complex.JensenFormula; Analysis.Complex.Liouville; Analysis.Complex.LocallyUniformLimit; Analysis.Complex.PhragmenLindelof; Analysis.Complex.RealDeriv; Analysis.Complex.Trigonometric; Analysis.Convex.Deriv; Analysis.Convex.SpecificFunctions.Basic; Analysis.Convex.SpecificFunctions.Deriv
Analysis.Distribution.AEEqOfIntegralContDiff; Analysis.Distribution.TemperedDistribution; Analysis.Fourier.LpSpace; Analysis.InnerProductSpace.Calculus; Analysis.MellinInversion; Analysis.Normed.Group.Basic; Analysis.PSeries; Analysis.PSeriesComplex; Analysis.Real.Pi.Bounds; Analysis.SpecialFunctions.Complex.Analytic
Analysis.SpecialFunctions.Complex.LogBounds; Analysis.SpecialFunctions.Complex.LogDeriv; Analysis.SpecialFunctions.Exp; Analysis.SpecialFunctions.Gamma.Beta; Analysis.SpecialFunctions.Gamma.BohrMollerup; Analysis.SpecialFunctions.Gamma.Deligne; Analysis.SpecialFunctions.Gamma.Deriv; Analysis.SpecialFunctions.Gamma.Digamma; Analysis.SpecialFunctions.Gaussian.GaussianIntegral; Analysis.SpecialFunctions.ImproperIntegrals
Analysis.SpecialFunctions.Integrability.Log; Analysis.SpecialFunctions.Integrals.Basic; Analysis.SpecialFunctions.Log.Basic; Analysis.SpecialFunctions.Log.Deriv; Analysis.SpecialFunctions.Log.Summable; Analysis.SpecialFunctions.Pow.Deriv; Analysis.SpecialFunctions.Pow.Real; Analysis.SpecialFunctions.Trigonometric.ArctanDeriv; Analysis.SpecialFunctions.Trigonometric.Basic; Analysis.SpecialFunctions.Trigonometric.Bounds
Analysis.SpecialFunctions.Trigonometric.Complex; Analysis.SpecialFunctions.Trigonometric.DerivHyp; Analysis.SpecialFunctions.Trigonometric.Inverse; Analysis.SpecialFunctions.Trigonometric.InverseDeriv; Analysis.SpecificLimits.Basic; Analysis.SumIntegralComparisons; MeasureTheory.Function.Floor; MeasureTheory.Integral.CircleAverage; MeasureTheory.Integral.Gamma; MeasureTheory.Integral.IntegralEqImproper
MeasureTheory.Integral.IntervalIntegral.FundThmCalculus; MeasureTheory.Integral.IntervalIntegral.IntegrationByParts; MeasureTheory.Integral.IntervalIntegral.Periodic; MeasureTheory.Integral.IntervalIntegral.TrapezoidalRule; MeasureTheory.Integral.Prod; NumberTheory.AbelSummation; NumberTheory.Chebyshev; NumberTheory.EulerProduct.DirichletLSeries; NumberTheory.EulerProduct.ExpLog; NumberTheory.Harmonic.EulerMascheroni
NumberTheory.Harmonic.GammaDeriv; NumberTheory.Harmonic.ZetaAsymp; NumberTheory.LSeries.DirichletContinuation; NumberTheory.LSeries.PrimesInAP; NumberTheory.LSeries.RiemannZeta; NumberTheory.LSeries.SumCoeff; NumberTheory.LSeries.ZetaZeros; NumberTheory.ZetaValues; Order.Filter.AtTopBot.Archimedean; Tactic
Tactic.FieldSimp; Tactic.Linarith; Tactic.Positivity; Tactic.Ring; Topology.Algebra.Group.SubmonoidClosure; Topology.Algebra.InfiniteSum.Field; Topology.Algebra.Order.Field; Topology.Bases; Topology.Order.IntermediateValue; Topology.Order.Monotone
```

（每项前均冠以 `Mathlib.`，共 100 项，与文件第 1–100 行一一对应。）

### 2.2 最终定理（第 12639–12644 行，逐字）

```lean
theorem Conjectures.Goldbach.ZetaZeroCountExplicit :
    (∀ T : ℝ, 3 ≤ T → ∃ Z : Finset ℂ,
      (∀ s : ℂ, s ∈ Z ↔ 0 < s.re ∧ s.re < 1 ∧ 0 < s.im ∧ s.im ≤ T ∧ riemannZeta s = 0) ∧
      |((∑ ρ ∈ Z, analyticOrderNatAt riemannZeta ρ : ℕ) : ℝ) -
        ((T / (2 * Real.pi)) * Real.log (T / (2 * Real.pi * Real.exp 1)) + 7 / 8)| ≤
        0.2 * Real.log T + 5) := by
```

- **无假设**。RHS 为 `Real`：`0.2 * Real.log T + 5`。
- `Z` 存在量化，按 `↔` 刻画；注意是**正虚部半边** `0 < s.im ≤ T`，被计量为全重数零点数 `N(T)`。

### 2.3 可复用定义/定理（逐字签名）

```lean
-- ...ZetaZeroCountExplicitAux.TernaryGoldbach.RSBounds.BacklundCountIdentity
noncomputable def closedPositiveZeros (T : ℝ) : Finset ℂ :=
  (positiveZeros (T + 1)).filter (fun ρ => ρ.im ≤ T)
noncomputable def N_le (T : ℝ) : ℕ :=
  ∑ ρ ∈ closedPositiveZeros T, (analyticOrderAt riemannZeta ρ).toNat
theorem mem_closedPositiveZeros_iff {T : ℝ} (hT : 0 < T) {ρ : ℂ} :
    ρ ∈ closedPositiveZeros T ↔ riemannZeta ρ = 0 ∧ 0 < ρ.im ∧ ρ.im ≤ T
noncomputable def mainTerm (T : ℝ) : ℝ :=
  T / (2 * Real.pi) * Real.log (T / (2 * Real.pi)) - T / (2 * Real.pi) + 7 / 8
theorem rosser_bound_high {T : ℝ} (hT : 100 ≤ T) :
    |(N_le T : ℝ) - mainTerm T| < rosserR 1.588 T

-- ...RSBounds.BacklundLowRange
theorem bound_low_range {T : ℝ} (h3 : 3 ≤ T) (h100 : T < 100) :
    |(BacklundCountIdentity.N_le T : ℝ) - BacklundCountIdentity.mainTerm T| ≤
      0.2 * Real.log T + 5
```

其他公开原子：`radius : ℝ := 33/25`（第 168 行与第 7069 行两处、不同 namespace）、`scalar (H L V σ : ℝ) : ℝ`、`majorant (T : ℝ) (z : ℂ) : ℝ`、`positiveZeros (T : ℝ) : Finset ℂ`、`N (T : ℝ) : ℕ`、`rosserF`、`rosserR`、`zeroCount`、`norm_zetaF_le`、`zeta_norm_le_log_sub`。

### 2.4 证明在做什么

巨型 vendored 汇编（461 个 `theorem`）：Euler–Maclaurin / Mertens 常数（`E₁Λ`、`E₁p`、`E₁`、`E₂Λ`）→ Γ/digamma 的 Gauss 表示与 Stirling 界 → Jensen 公式与 `logDeriv` 矩形围道 → ζ 的 Euler–Maclaurin 上界 → Riemann–Siegel/θ 相位 → Backlund 圆 majorant 与变差估计 → `3 ≤ T < 100` 的五段低高度 majorant。主线是 `count_identity`：`N(T) = mainTerm T + 变差/π + Stirling 余项/π`；`T ≥ 100` 用 `rosserR 1.588 T`，`3 ≤ T < 100` 用 `bound_low_range`。**纯计数，不给零点位置。**

### 2.5 危险构造

`axiom` **无**；`sorry` **无**；`native_decide` **无**（用的是 `decide`，见 `def angleCheck (n m : ℕ) (q : ℚ) : Bool := decide`）；`admit` 无。
`set_option` **193 处**，全部是资源类且为 `... in` 局部形式：`maxHeartbeats` 98 处（`1e6`/`1.2e6`/`2e6`/`4e6`）、`maxRecDepth` 95 处（`4096`/`8192`）；无任何改变逻辑/可检查性的开关。

---

## 3. `RhZetaZeroSum.lean`

import（第 1 行，逐字）：

```lean
import Mathlib
```

唯一（也是最终）定理，第 3–4 行逐字：

```lean
theorem Conjectures.Goldbach.RhZetaZeroSum :
    RiemannHypothesis → ∀ (Z : Finset ℂ) (a : ℂ → ℂ) (x : ℝ), 0 < x → (∀ s ∈ Z, 0 < s.re ∧ s.re < 1 ∧ riemannZeta s = 0) → ‖Finset.sum Z (fun s => a s * (x : ℂ) ^ s)‖ ≤ Real.sqrt x * Finset.sum Z (fun s => ‖a s‖) := by
```

- **有假设**：第一个参数就是 `RiemannHypothesis`（RH 本身）。另需调用方给 `Z`、`a`、`x`、`0 < x`、以及每个 `s ∈ Z` 在临界带且为 ζ 零点。
- RHS 为 `Real`：`Real.sqrt x * Σ ‖a s‖`（逐零点 `|x^s| = x^{1/2}`）。
- **`Z` 不是存在量化，而是用户显式传入** —— 与 §1、§2 结构相反。
- 无 `def`；无 `axiom`/`sorry`/`native_decide`/`set_option`。证明仅三行 `calc`（`norm_sum_le` → `hRH` 给 `s.re = 1/2` → `Complex.norm_cpow_eq_rpow_re_of_pos`），**不含任何数值计算**。

---

## 4. 可导入性：`_scratch/vi_fresh2.json`

**结构**：736,964 B，UTF-8，顶层是 **JSON object（字典），不是数组**：`{ "<module>": "<64-hex sha256>", ... }`。
头：`{"Conjectures.Cuts.Cut0006359b9359c1daf33b4825": "5a9be25b…e83f", …}`；尾：`…, "Conjectures.TwinPrimes.ZeroExtension": "1a24484a…c32f"}`。
键数 **6342**；全部 6342 个值严格匹配 `^[0-9a-f]{64}$`（0 例外）。键为点分模块名（无 `.lean` 后缀），无嵌套对象/数组。

| 模块名 | 是否在 JSON | sha256 |
|---|---|---|
| `Conjectures.Goldbach.ZetaTruncatedExplicitPsi` | **是** | `392d822c5f1f4d82a0abd5272741f54cc026f085d5f8fa790965b1f09cb0d022` |
| `Conjectures.Goldbach.ZetaZeroCountExplicit` | **是** | `92cd59f0b55d90d23acb43fad23b56bc5d42a941a76b54dfe5ab0a892de4a81f` |
| `Conjectures.Goldbach.RhZetaZeroSum` | **是** | `6be3a609ae97d25a531a299ea6c5904e513d4be27c67b4744fa996d34168fef3` |

三个**精确命中**（精确键比较，非模糊匹配）。其项目内依赖亦命中：`Conjectures.Goldbach.RhSchoenfeldPsi` = `38c15e15136891a5b176ff2c76542d646740b7487c552f0c2000cdd0693641db`。`Conjectures.Goldbach.*` 前缀共 1058 个键。三行 import 可直接写，无需登记或豁免。

---

## 5. 数值证书还缺什么

**已有（可直接用）**：① 无条件 ψ 加权显式公式，误差 `≤ 4x`（`first_premise`，全无限和，最干净）；② 无条件尾界 `Σ_{|im|>T} ord/|im|² ≤ 2(log T+5)/T`（`finite_tail` / `transported_tail`）；③ 无条件 `N(T)` 计数界 `|N(T) − mainTerm| ≤ 0.2 log T + 5`；④ 零点集合的精确 `↔` 刻画、ξ↔ζ 搬运与重数对齐（`zeroEquiv`、`order_eq`）；⑤ 平凡零点整块可和（界 ≤ 1）；⑥ RH 下逐零点 `x^{1/2}` 消去。

**缺口**：

1. **无可计算零点列表**。三处都是 `∃ Z` 或用户传入 `Z`，只由 `↔` 谓词刻画，`Finset ℂ` 无枚举、无坐标，`Σ_{ρ∈Z}` 无法变成可复算的数。
2. **无零点数值隔离/区间算术**。没有任何 `def` 给出 `|ρ − ρ₀| ≤ ε` 型隔离，无 certified 虚部小数，无 `native_decide` 式可复算校验。
3. **无 `truncatedSum` / `zeroSet` 具名定义**（检索确认两文件无 `def` 名含 `truncat`/`zeroSet`）：截断和与零点谓词都**内联**在最终定理类型里，想复用必须自己抄那串 `Finset`/`λ` 表达式。
4. **无具体数值实例**。量词全是 `∀ x T`，没有把 `x = 10^6`、`T = 10^8` 代入的 `example`，故无现成 ψ 误差数值、无现成零点高度数值。
5. **无到 Goldbach 计数的桥**。三文件止于 ψ 加权和 / `N(T)` / 范数界，无任何连接 `r₂(n)`、圆法主弧次弧或 `Λ` 以外算术函数的定理。
6. **`RhZetaZeroSum` 是条件性的**（要求 RH），且结论只有范数上界、无数值。
7. **`analyticOrderNatAt` 与 `Complex.cpow` 本身 `noncomputable`**：即使拿到 `Z`，被求和项仍是不可计算表达式；要数值化必须另建 `Float`/`Interval` 求值层（这三文件内没有）。

**因此**：这三个模块适合做误差预算/尾界的**证明层底座**；要产出数值证书，还须在其上新建 (a) 零点枚举 + 区间隔离、(b) 截断和的区间求值器、(c) 具体 `x,T` 实例化与最终算术核验。三者当前均不存在。

---

*方法：`read` 读全文/指定区间，`grep`/`Select-String` 列出 `theorem`/`def`/关键字，PowerShell `ConvertFrom-Json` 解析 `vi_fresh2.json`。未编译，未修改 `cert_mva/` 之外任何文件。*
