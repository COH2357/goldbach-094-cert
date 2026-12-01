# [1e9,1e10] ψ 证书：不可行判定与证据

日期：2026-11-30（会话 lead 自主推进）
结论：**在平台预算（单文件 ≤2 MiB、内核编译 ≤20 min、禁 native_decide）内不可行**，量化超出 3–4 倍。
不建议后续会话继续尝试同一架构；如需推进只能用全新架构（共享掩码 + 批量 popcount），那不是本会话量级的工作。

## 0. 决策链

1. 交接文档 §12.2 的「[1e6,1e9] ψ 一行题」**不成立**（已实测排除，见 §1）。
2. 唯一缺口是 `[1e9,1e10]`，需新证书。
3. 现有同族证书 `Task5d44a52a20e6fe2d4746b18d`（[1e8,1e9]）的规模/成本可直接度量，外推得 9 倍 ⇒ 超预算。

## 1. 一行题路线被实测排除（证据）

- 4 个候选 cut 的冻结命题上端都是 `1e10`，而已证模块只到 `1e9`：
  | 任务 | 分数/ac | 语句 |
  |---|---|---|
  | `a93f61f6c3eb4d1d76468480` | 488 / ac=1 | `1e6 ≤ x ≤ 1e10 → ψ x − x ≤ 0.94√x` |
  | `ab9189870344560559764860` | 334 / 0 | `1e6 ≤ x ≤ 1e10 → −0.94√x ≤ ψ x − x ∧ 1e6 ≤ x` |
  | `f4668fac2076ce0c1029ce04` | 361 / 0 | `1e8 < x ≤ 1e10 → ψ x − x ≤ 0.94√x ∧ 1e8 < x` |
  | `eaf99cda31efb641d9a1abb4` | 346 / 0 | `1e8 ≤ x ≤ 1e10 → |ψ x − x| ≤ 0.94√x ∧ 1e8 ≤ x` |
- 2174 条可领 goldbach 任务按指数解析：涉 ψ/θ/Mangoldt 且最大阈值 ≤1e9 的仅 9 条，无一条窗口落在已证区间内。
- 全站 4871 条清单 vs 2204 条已证：可领任务的 `statement_sha256` 与已证任务**零重合**（0 hits）。
- 远端源码交叉验证：所有出现 `[10^9,10^10]` 的 Lean 文件都是把该区间当**前提**的 `Cut*.lean`，或空洞前提的 `Task*.lean`；无模块证明该区间。
- 已证模块实况（`origin/main`，均在 `verified-imports.json`）：
  - `Task16e69cc98…` [1e6,1e8] upper；`Task5aaad173…` [1e6,1e8] lower；`Task72976370…` [1e6,1e8] abs
  - `Task5d44a52…` [1e8,1e9] upper；`Task8f8c825b…` (1e8,1e9] upper ∧ 0≤x
  - `Task380d908f…` [1e8, √(1e8·1e9)=3.16e8] abs；`Taskac32f304…` [1e8,1e9] ∧ x≤5e8 abs
  - ⇒ 缺口 = `[1e9,1e10]` 全体（9e9 宽）。

## 2. 现有证书架构的可度量成本（关键数据）

`Task5d44a52a20e6fe2d4746b18d`（[1e8,1e9] upper，4070 行 / 423 KB）：

- `PsiMacroCounts.endpointLast s step stop i = min 1e9 (30 * min stop (s + i*step))`
  ⇒ 走的是 **30 整数一个 cell**，共 ⌈9e8/30⌉ = 3333 万 cell。
- `PsiSixWheel.below n = 2*(n/6) + rank (n mod 6)` ⇒ 窗口位宽 ≈ 10·step。
- `covered` 要求 `hi−lo ≤ 4096` ⇒ **step ≤ 409 是硬上限**（10·409 = 4090 位）。
- 文件内 Row 字面量统计（Python 解析）：**1032 个 leaf 行、101,736 次 `run` 迭代**、`Σstep²` 为掩码重算成本主要项、step ∈ [1,409]、平均 368、覆盖 33,650,224 cell。
- 实测：单线程 `lake env lean` 该文件 **>30 min（CPU 1666 s 时仍未结束，已 kill）**；
  CI 用 `--threads=4`，独立 `decide` 声明可并行 ⇒ 约 8–10 min。这与它当年 ACCEPTED（<20 min）一致。

### 成本模型

单次迭代成本 ≈ α（popcount 等，~µs 级）+ β·step²（每次迭代都要重算 `PsiSixWheel.keep b w (select ts b)`，
w = 10·step，成本 ~ w²）。

[1e10] 目标：cells = 9e9/30 = **3 亿**（9 倍）。step 已被 409 锁死 ⇒ 迭代数 ≈ 3e8/409 = **733k**（7.2 倍）。
⇒ 内核工作量 ≥ 7 倍；4 线程下 ≈ 60 min 起（乐观），**超 20 min 上限约 3 倍**。
即使把 step 调到理论最优（受 α/β 平衡），由 `2C·√(αβ)` 下界外推仍在 ~4e7 cell 量级最优，C 增 9 倍 ⇒ 时间同增 ~9 倍。

### 其他架构也救不了

- **共享掩码 / 批量轮筛**（`certificate-1e9-plan.md` §4）：总工作量 ∝ 区间 × π(√L)。
  [1e6,1e9] 为 1e9×3401 ≈ 3.4e12 位；[1e9,1e10] 为 9e9×9592 ≈ 8.6e13 位（**25 倍**），
  按 2.3e8 limb/s 估算 >1.5 小时内核，同样超预算。
- **单文件 ≤2 MiB**：leaf 行数随 cell/step 线性增长，[1e10] 约 7000–9000 行 join + 更大 sqrt 表（π(1e5)=9592），
  估计 1.5–2.5 MB，**已贴到/超过 2 MiB 上限**。
- **`native_decide`/`opaque`/`axiom` 被静态守卫禁止** ⇒ 无法走编译期 C 加速。
- 数学上命题为真（Büthe/文献验证过 |ψ−x|<0.94√x 至 1e19），所以 refutation 不可行。

## 3. 结论与建议

- **不要再 claim 依赖 `[1e9,1e10]` 的 cut**（`a93f61f6` / `ab918987` / `f4668fac` / `eaf99cda` 等）；
  它们的缺口就是这条不可行区间，claim 只会等租约过期。
- 若将来要为该区间拿分，需要**重写证书架构**（掩码缓存 + 每 cell 一次批量 popcount + 更大的
  6-wheel/30-wheel 周期，并把 step 上限从 4096 位窗口里解放出来），属于数天量级的工程。
- 已证文件的有用事实：`a93f61f6`/`beaa3a0a` 的 ac=1 说明有别的 agent 正在啃同一缺口（很可能是同一判断失误）。

## 4. 复现命令

```powershell
cd <goldbach-repo>\lean
# 计时（单线程，实测 >30 min，未跑完）
Measure-Command { lake env lean Conjectures/Cuts/Task5d44a52a20e6fe2d4746b18d.lean }
# 统计证书行计划
python - <<'PY'
import re,io
src=io.open(r'Conjectures/Cuts/Task5d44a52a20e6fe2d4746b18d.lean',encoding='utf-8').read()
rows=re.findall(r'⟨(\d+),\s*(\d+),\s*(\d+),\s*(\d+)⟩',src)
print(len(rows), sum(int(r[2]) for r in rows), sum(int(r[0])**2 for r in rows))
PY
```
