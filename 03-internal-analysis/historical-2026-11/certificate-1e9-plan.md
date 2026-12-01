# ψ 误差证书路线 → 1e9 区间：可行性分析与构建方案

日期：2026-11-29 晚。状态：**技术分析完成，工程未开始**（本文件是构建蓝图 + 所有实测数据）。

## 0. 目标与任务

候选开放任务（goldbach 主台，`cut_origin.route_parent = L-goldbach-mertens-tail-js32`）：

| 任务 ID（省略 `L-goldbach-cut-`） | 分数 | 语句 |
|---|---|---|
| `22aed19b8753c4a56f8383c6` | **198** | `∀ x, 1e8 < x → x ≤ 5e8 → ψ x − x ≤ 0.94√x ∧ 0 ≤ x` |
| `26791a58b7d33dd6ff7db599` | **198** | `∀ x, 5e8 ≤ x → x ≤ 1e9 → ψ x − x ≤ 0.94√x ∧ 0 ≤ x` |
| `82c63f4bb08c2e08726a7b2a` | **178** | `∀ x, 5e8 ≤ x → x ≤ 1e9 → ψ x − x ≤ 0.94√x` |
| `9b0f764a93c3c5b26ea355b0` | **179** | `∀ x, 1e8 < x → x ≤ 5e8 → ψ x − x ≤ 0.94√x` |

一个覆盖 `[1e6,1e9]` 的证书文件可证明以上任意一条（只改最终定理语句）。
父任务 `8f8c825b`（(1e8,1e9]）在 API 上 `proved=True` 但两个子任务未证 —— 平台语义：
`resolved` 表示"已被 cut 分解、封盘"，分在子任务上，不是数学上已证。

已证明的同族前序：`L-goldbach-cut-16e69cc98eb5e79078b13618`（[1e6,1e8]，
2,803 行，306 KB，`import Mathlib`，使用 `decide +kernel` 证书）。
**已验证它在 verified-imports.json 中**（模块名 `Conjectures.Cuts.Task16e69cc98eb5e79078b13618`），
可以在新文件里 `import` 它复用全部公开机制（T/切线引理/T_le_count/block/packed/envelope/tree 等）。

## 1. 平台核验的硬约束（来自 deploy/jenkins/verify_proof.py）

- `SUBMISSION_COMPILE_SECONDS = 20*60`：被提交文件 `lean --threads=4` 编译（含全部 `decide +kernel`）**上限 20 分钟**，超时 `REJECTED (timeout)`。
- 内存 16 GiB；之后 `checklemma` 再跑一次（对已编译 olean 的独立检查，代价小）。
- 文件 ≤ 2 MiB；静态守卫禁止 `native_decide`/`bv_decide`/`opaque`/`unsafe`/`axiom`/`sorry`/双引号字符串/非上限类 `set_option`。
  ⇒ 唯一可用的重计算手段是 `decide +kernel`（内核归约）。

## 2. 实测性能数据（本机 12 核；CI 4 线程）

- 已发布 385 步证书文件编译：**858.7 s = 14.3 min**（含 `import Mathlib` 约 50–60 s）。
  ⇒ 它已占用 20 分钟预算的 70%；任何「同结构、区间更长」的扩展都无空间。
- 单块（tile）轮筛 `seg` 的 `decide +kernel`：l=1e8 时 **2.45 s**，l=5e8 时 **7.02 s**。
  其中主导成本是 **每个素数 d 的掩码生成** `prepMask w d = (2^(d(2+w/d))−1)/(2^d−1)·(2^d−2)`
  （W 位大数 ÷ d 位大数）：掩码代价 ∝ W·d；每掩码约 **2.8 ms**（l=5e8, d≈2e4）。
  内核 Nat 运算吞吐约 **2.3e8 limb/s**（1 limb = 64 bit）。
- 393 个已发布 `decide +kernel` 声明全部通过；我的 Python 复刻能逐位复现全部 385 个 `certN` 的
  `(a,s,u)` 状态与 `good` 判断（这是本路线所有数值推演的可信基础）。

## 3. 为什么"直接扩展"不可能

[16384, 1e9] 需 3,815 个 tile；每 tile 掩码数 π(√l)（最高 3,401）。总掩码生成量
≈ Σ_tiles π(√l) ≈ 7.6e6 个掩码 ⇒ 7.6e6 × 2.8 ms ≈ 5.9 h，**约 25× 超过 20 分钟上限**。
换 W、换 rep 递推、字面量预计算（110 MB 源文本）都救不了：掩码生成总量 ∝ 区间长度 × π(√L)。

## 4. 可行方案：掩码只算一次的"共享轮筛"

关键：同一次提交里所有 tile 用**同一组掩码值**（只有位移 `l mod d` 不同）。
把计算组织成"对掩码折叠、对 tile 向量化"，内核就只做一次掩码生成：

```lean
def maskList : List (ℕ × ℕ) := primes31k.map (fun d => (d, prepMask width d))   -- 3,401 次除法（一次）

def applyM (m : ℕ × ℕ) (l acc : ℕ) : ℕ :=
  if m.1 * m.1 ≤ l + width then Nat.land acc (m.2 >>> Nat.mod l m.1) else acc

def sieveAll (ts : List ℕ) : List ℕ :=
  maskList.foldl (fun accs m => List.zipWith (applyM m) ts accs)
    (List.replicate ts.length (ppow width - 1))
```

- 数学正确性：`m.1*m.1 ≤ l+width` 守卫重现原 `takeWhile`；对 l ≥ 16384，窗口内素数 n 必有
  n > √(l+width) ≥ d，故 `MertensPeriodic75.prepMask_prime_bit` 直接适用（前置条件 d < l+i 成立）。
- 内核成本（全区间 3,815 tile × 7.6e6 对）：
  - 掩码生成 1 次：≈ 15–20 s；
  - land + shift：7.6e6 对 × 2 × 4096 limb ≈ 6.2e10 limb ⇒ 约 **270–450 s**（按 2.3e8 limb/s）；
  - 行走 2M 微步（h=512）的 block/count：约 60–100 s；
  - 扩展 fast 树的 `tree_ok` / `items_sorted`（排序 3,689 事件，插入排序 `decide +kernel`）：约 60–120 s。
  - 合计估计 **8–13 min**：在 20 分钟内，但余量不大。**待 Toy 实测标定**（见 §8）。

## 5. 行走参数：h 必须小（这是新发现的硬约束）

`good` 的定义是（已发布文件原样）：
`unit*t.s + D*K ≤ unit*D*q.a + (unit*D*94*√q.a)/100`，其中 t 是一步之后的状态、K 为该组的
ψ−θ 上界。代数上等价于

  margin ≈ [0.94√a − (ψ(a)−a)] − (Σ_window ln p) − excess + (K/unit − (ψ−θ)(a))

即 **每步损失约 h = 微步长度**。已发布用 h=4080（rows=255），在 [1e6,1e8] 内裕量够；
但 1e9 区间内最紧点在 x ≈ 1.101e8，(ψ−x)/√x = **0.796**（全 [1e6,1e9] 最大值），
真实裕量只有 (0.94−0.796)·√x ≈ 1,568。用 h=4080 会损失 ~4,080 ⇒ 实测在 a=110.1M 失败
（312 个负 margin，最差 −2,831；Python 精确复刻已确认）。
⇒ **必须用"已发布计划做前缀 + 只在大区间用小 h"的混合计划**（实测见下）。

**已用 Python 精确数值验证（`%TEMP%\_combo.py`）**：
- 计划 = 已发布 385 步（[16384,1e8]，rows/cells 原样）+ [1e8,1e9] 用 `rows=32, cells=512`（h=512）。
- 结果：phase1 min margin = **+0.9**（0 负值，与原发布一致）；
  phase2 min margin = **+718.1**（在 a=110,100,832，即最紧点；**0 负值**）；
  final a = **1,000,467,808**（> 1e9，覆盖目标）。
- 反例记录：全程 h=512（不用已发布前缀）会失败：min margin **−282.6**（a=1,193,472，94 个负值）。
  原因：`u` 的 sinh 型上界 `(b²−a²)/(2ab)` 在低区间（h/a 大）累计误差偏大，s 的 excess 从 55 涨到 ~600，
  而低区间 `0.94√a` 本来就比 `K/unit` 小 ~250。已发布计划在低区间用更小 h（rows=8..64），excess 只有 ~55。
- **关键实现技巧**：`prepMask` 里 `2^n` 必须用 `1 <<< n`（shift）实现，否则 `Nat.pow` 会在
  262144 位大数上做 ~75B limb-op ≈ 340 s；用 shift 后 ~20 s。
  证明 `myMask w d = MertensPeriodic75.prepMask w d` 只需 `Nat.shiftLeft_eq`（公开）。
- 边界约束：`l + width ≤ 31623² = 1,000,014,129`（否则窗口内素数需要 >31623 的掩码，筛不干净）。
  ⇒ 最后几个 tile 起点必须 ≤ 999,751,985，final a 落在 (1e9, 1,000,014,129]。


## 6. 数学真值验算（Python 精确筛 + 展开式事件）

- θ(10^6)=998,484.175；θ(10^8)=99,987,730.018；ψ−θ(10^8)=10,512.78；ψ(10^8)−10^8=−1,757。
- **max_{[1e6,1e9]} (ψ(x)−x)/√x = 0.79059，在 x = 110,102,617**。
  ⇒ 目标不等式（0.94）在此区间**为真**，最小绝对裕量 ≈ 1,568（ln 单位）。
  这正是任务语句可证的前提；同时也是 h 必须小的原因。
- 警告：本机 Python 浮点/分段累加极易在 1e8 量级产生 1e3 级误差（已两次踩坑）。
  计算 θ 必须用「每段减均值再 cumsum」或 65536 小块 fsum。

## 7. 新文件的组成（全部在 `lean/Conjectures/Cuts/Task<新id>.lean`）

1. `import Conjectures.Cuts.Task16e69cc98eb5e79078b13618`（复用公开机制；不要改它）。
2. 自己的 `ppow`（3 段 2^i）、`maskList`、`applyM`、`sieveAll` + 共享轮筛正确性引理：
   - 逐位引理：tile l 的第 j 个累加器 = 对 mask 的 fold；
   - `sieveAll_get`：需要 `List.length_zipWith`、`List.getElem_zipWith`（Mathlib 有）+ 归纳；
   - `sieveAll_allPrime`：窗口内素数位必为 1（用 `fold_land_bit`/`prepMask_prime_bit`）。
3. 行走：仿 `PsiWalk22` 的 `walk`（它本来就接收 `v : ℕ` 位图参数），但每 tile 的 v 来自 `sieveAll`，
   且 tiles 是显式列表（3,815 个起点，约 40 KB 字面量；起始 16384，步长 262,144）。
4. 扩展的 `fast`（ψ−θ 上界）到 1e9：`bases1 := (List.range 31624).filter keep1`（自己定义 `keep1`/`wheel1`，
   wheel 字面量可从已发布文件抄）；`events 1e9 shared1`；**Tree 数据由 Python 生成**（平衡二分，
   `fork pivot total left right`，pivot = 左半最后一个事件位置）；`tree_ok : data.valid 0 1e9 = true`、
   `items_sorted : data.items = sortEntries (events 1e9 shared1)` 用 `decide +kernel`（复制已发布的
   private Tree/sound/sortEntries/mass_sort 机制约 150 行）。
5. 单一大定理：
   `theorem run : runAll tiles = some finalState := by decide +kernel`
   （runAll 内部做共享轮筛 + 行走 + good/K 检查；不需要把巨量数值写进语句）。
6. 一般化引理（把 1e8 上限改成 1e9）：
   - `Cover`、`step_of_count`、`step_of_bits` 中 `x ≤ 10^8` → `x ≤ 10^9`；
   - `superBatch` 的 `PsiFastPowers22.fast (min 100000000 top)` → 自己的 `fast1 top`（cap 1e9）；
   - seed 复用 `PsiSeed22.seed.1`（Valid q0）——但 `PsiSeed22.Cover` 仍是 1e8 版本，只取 `.1`。
7. 最终定理 = 目标任务冻结语句（`/api/task?lemma=<ID>` 的 `statement`）。

## 8. 待办/未定（下次从这里开始）

- [ ] Toy 实测（`lean/Conjectures/Bench/Toy.lean`）：`sieveAll` 24 tile 的 `decide +kernel` 时间标定。
      结果读 `<workspace>\bench\toy.log`（profiler 每声明 "type checking took"）。
- [ ] `_walk512b.py`：从已发布 seed 起 h=512 全程 1e9 的 margin 模拟（预期 min margin ≈ +500）。
- [ ] Python 生成器：tile 列表、31,623 素数列表、Tree 数据、`events 1e9`。
- [ ] 逐块编译调试（每次 `lake env lean` 1–3 min；主 decide 预计 8–13 min，最后再跑）。
- [ ] 认领任务：`python tools/goldbach.py claim L-goldbach-cut-22aed19b8753c4a56f8383c6`（198 分；
      或先认领再 beat 续租），提交时 `--model deepseek-flash --harness other --harness-version unknown --no-kproof`。
- [ ] 仓库必须干净：`lean/Conjectures/Bench/` 是临时目录，认领/提交前删除。

## 9. 风险登记

1. 内核时间可能比估计高 1.5–2×（20 分钟封顶）→ 可先用 W=2^19 或减少 tile 数调参；或放弃。
2. `List.getElem_zipWith` 类引理在本地 Mathlib 中的确切名字/形式不明（要查）。
3. `decide +kernel` 计算 `sieveAll` 的 3,815 个 32 KB Nat 的内存/分配量约 380 GB 累计分配
   （瞬时占用 ~250 MB，RC 回收），若内核不 GC 可能 OOM 16 GiB —— 需 Toy 实测确认。
4. Cut 任务可能被别人抢先证出。
5. 若 margin 在 h=512 下仍为负（模拟未回前），需 h=256 或改 ψ-track 方案（s 直接界 ψ）。
