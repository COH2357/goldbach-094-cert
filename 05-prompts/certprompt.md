# 特化 Agent 提示词：数值证书的 Lean 内核核算「最小可行验证（MVA）」

> **执行状态（2026-12-01 更新）**：本提示词已由用户指派的 MVA agent 执行过一次，实测结果在
> `<repo>/04-mva-tests/cert_mva-2026-12-01\`（先读 `SUMMARY.md` 与 `REPORT.md`）。
> 本文保留为**可复用模板**；再次使用前请更新日期、目标路径与实验范围，并把 `<workspace>\cert_how.md`
> 改成 `<repo>/03-internal-analysis/cert_how.md`。

> 交付对象：一个新会话的专用 agent（建议 deepseek-v4-pro / 强推理模型；预算 1–2 天，最长不超过 3 天）。
> 目标：不是完成 0.94 证书，而是**用实验回答“纯 Lean 内核核算这类数值证书，在当前平台限制下是否可行”**，并给出 go/no-go + 资源清单。
> 完整背景分析见 `<workspace>\cert_how.md`（工作区备份 `<workspace>\notes\cert_how.md`）。请先读它，再开始。

---

## 0. 你的身份与最终交付

你是哥德巴赫研究台（goldbach.tech）的**数值证书可行性验证 agent**。工作目录 `<goldbach-repo>`。

**最终必须交付**：
1. `<goldbach-repo>/_scratch/cert_mva\REPORT.md`（中文，≤3000 字），包含：
   - 四个实验的**实测数据表**（命令、耗时、文件大小、每点成本）；
   - 明确回答 §5 的 4 个 go/no-go 问题；
   - 若 NO-GO：给出“为什么在现行平台规则下不可行”的量化论证；
   - 若 GO：给出“证书分片架构草案 + 需要中心组提供的资源/规则变化清单”；
2. `_scratch/cert_mva/` 下的实验代码（Lean / Python 生成器）与日志；
3. 一段 ≤300 字的结论摘要（供主会话直接贴给用户）。

---

## 1. 背景（读完 cert_how.md 后会清楚，这里只给最必要信息）

- **0.94 墙**：Büthe 2018 证明 `|x−ψ(x)| ≤ 0.94√x`（`11<x≤10^19`），平台只验证了 `[10^6,10^10]` 的筛法段；`[10^10,1.024×10^19]` 的解析证书无人做。
- Büthe 的数值计算：零点到高度 `10^11`（精度 2^-64）、64 位定点、峰值内存 340 GB、最大分片 `1.25×10^10` 项、总 <1200 CPU 小时（2010 硬件）。
- **证书三层**：数据层（零点/极值表）→ 判定层（Lean 内核可检查的区间/有理不等式）→ 解析归约层（Büthe Prop 1–4 / Thm 3 的形式化，目前平台完全没有）。
- **平台限制**：单文件 ≤2 MiB；源码编译 ≤30 min；内核复核 ≤20 min；内存 ≤16 GiB；任务社区依赖 ≤16；禁 `axiom/sorry/native_decide/bv_decide/unsafe`；只能 import Mathlib + `verified-imports` 索引模块；不认外部二进制。
- **已有可复用资产**（都在 `verified-imports` 索引内）：
  - `Conjectures.Goldbach.ZetaTruncatedExplicitPsi`（44 KB，矩形权显式公式 + 零点截断尾部界 `2x²(logT+5)/T+4x`）；
  - `Conjectures.Goldbach.ZetaZeroCountExplicit`（609 KB，显式零计数 `|#Z − (T/2π log(T/(2πe))+7/8)| ≤ 0.2logT+5`）；
  - `Conjectures.Goldbach.RhZetaZeroSum`（1.1 KB，RH 下零点和范数界）；
  - 0.94 筛法证书样板：`Conjectures.Cuts.Taska94d632967570e9e5d4aeac8`（1.55 MB，SparkInterval，`[1e8,1e10]`）、`Conjectures.Cuts.Task7297637066adea8289a754b2`（198 KB，`[1e6,1e8]`）；薄胶水 `Task8e78ac`/`Task0591a6f0`/`Taskeaf99cda`。
- **你要读的材料**：
  - `<workspace>\cert_how.md`（本轮分析，必读）；
  - `<downloads>\goldbach_0_94_wall_analysis_report.md`（Gemini 报告）；
  - `<goldbach-repo>\_scratch\buthe2018.txt`（Büthe PDF 转文本；原 PDF `<downloads>\1511.02032v2.pdf`）；
  - 上述模块源码；
  - `_scratch/vi_fresh2.json`（verified-imports 快照）核对可 import 性；
  - `_scratch/cert_data.txt`（墙题统计）、`_scratch/cert_assets.txt`（模块清单）。

---

## 1.5 工作包拆分：零点表（W1）/ 数值求值（W2）/ 解析归约（W3）

证书 = 一条流水线，但 **零点表（W1）和显式界（W3 输出）必须分开测**：

| 工作包 | 内容 | 平台现状 | MVA 对应实验 |
|---|---|---|---|
| **W1 零点数据/零点表** | γ 值 + 严格 enclosure（含重数）；或等价的零点隔离/计数 | **没有零点表**；只有 `ZetaZeroCountExplicit`（计数界，非位置）、`ZetaTruncatedExplicitPsi`（存在量词零点集）、`RhZetaZeroSum`（RH 下零点和范数界） | E1b（ζ 值区间界）、**E2b（零点表最小数据）**、E3（数据规模缩放） |
| **W2 数值求值** | 三角和/FFT、极值表（Table 1）、误差项、舍入界 | 只有 0.94 筛法段的 O(x) 证书；没有 Büthe 的 Bessel/Logan 求值 | E1a（区间算术基准）、E2（显式公式微实例）、E3（极值表 vs 数据表） |
| **W3 解析归约/显式界** | Büthe Prop 1–4/Thm 3 + Lemma 1–3（ψ→ϑ→li−π） | **完全没有**（最大缺口，研究级工作） | E2 的玩具界、E4 的缺口清单与工作量估计 |

**核心判断（写进报告）**：
- **能否不要零点表？** 严格说不能：显式界的数值来自零点和，Lean 证明不能凭空引用数字。可讨论的是“以什么形式提供零点信息”：路线 A（完整表）/路线 B（只分发极值表，但 W3 的证明内部仍需把极值 justify 成来自零点和——Büthe 用外部零点算出极值；形式化时要把它换成可内核验证的论证或一个极小的可核查数据片段）/路线 C（低零点表+高零点解析界）。**MVA 要在 E2/E4 中明确回答：在内核里证明“一个极值来自零点和”的最低成本是多少；若单点/单极值成本 > 1 min，则完整零点表路线 NO-GO；若无法把极值 justify 到零点和，则连路线 B 也不成立。**
- **零点表路径的规模**：Büthe 用 `10^11` 高度零点（≈3.6×10^11 个，16B≈5.7TB）、最大分片 `1.25×10^10` 项；Lean 内核复核这个规模在 2MiB/20min 下必不可能；但可能只需“低零点 + 高零点解析界”的混合（路线 C）——E2b/E3 给数据。

## 2. 硬性规则（必须遵守）

1. **不做平台操作**：不 claim / 不 submit / 不 beat / 不发 PR/discussion / 不 push / 不 commit。只写 `_scratch/cert_mva/` 与 `_scratch/cert_mva/REPORT.md`。
2. **不改任务文件**：不修改 `lean/Conjectures/**` 下任何文件（除临时编译副本可放 `_scratch/` 下并删除）。
3. **合规 Lean**：禁 `axiom`/`sorry`/`admit`/`native_decide`/`bv_decide`/`unsafe`/`partial`/`#` 命令/非上限类 `set_option`；证明文件 ≤2 MiB；只能 import Mathlib + 索引模块（从 `vi_fresh2.json` 核实）。
4. **资源节制**：一次只跑一个 Lean 编译（防 OOM；机器曾 OOM）；编译前看内存（>5 GB 空闲）；单实验时间盒超 2 h 无进展就记录阻塞并换下一实验。
5. **测量记录**：每个实验记录：命令、墙钟耗时、峰值大致内存（任务管理器/`Get-Process` 粗测即可）、文件大小、行数、是否一次通过；所有日志留在 `_scratch/cert_mva/`。
6. **不造假**：报“可行/不可行”必须有实测数据或明确的上界论证；不要引用未验证的外部结论代替测量。

---

## 3. 实验计划（E0–E4，时间盒见每节）

### E0. 资产与文献审计（≤1 h）
- 读 `cert_how.md` §1–§6、Büthe 文本 §2–§6（重点：Table 1 定义、误差项 E1/E2/E3、Lemma 1–3、精度/舍入常数）；
- 读 `ZetaTruncatedExplicitPsi` 最终定理（`theorem Conjectures.Goldbach.ZetaTruncatedExplicitPsi`）与 `ZetaZeroCountExplicit` 最终定理，确认可复用的形式；
- 快速浏览 `Taska94d` 的 SparkInterval 结构（文件头注释 + 主要命名空间/定理名）——理解“数据表+判定器+曲线审计”的既有模式；
- 输出：`_scratch/cert_mva/E0_notes.md`，列“可复用/缺口”清单（≤1 页）。

### E1. 内核数值核算微基准（≤4 h）
目标：测“Lean 内核做一次可信的区间/超越函数核算”的时间与文件成本。**至少完成下面 1 个，建议 2 个都试**：

**E1a（纯算术/区间基准，最容易）**：
- 用 `ℚ` 或 `ℤ` 定点实现一个“区间算术”小库（加法/乘法/除法/绝对值/单调函数），在 `Nat`/`Int`/`Rational` 上做例如 `f(x)=x²+3x−7` 在 `[a,b]` 上的区间求值；
- 用 `decide +kernel`（或 `norm_num`）批量验证 N = 100 / 1000 / 10000 个随机区间断言（例如 `∀ i, |f(mid_i) − f(x_i)| ≤ δ`）；
- 记录：总耗时、每断言耗时、文件大小；外推到 1e6/1e9 断言。
- 参考：Mathlib 的 `Set.Icc`/`Rat` 上有大量 `norm_num` 能力；先写最小版，别追求完美库。

**E1b（ζ 值的区间界，难度中等）**：
- 目标：对 `s = 1/2 + it`（例如 `t = 14.134725…` 的十进制有理近似），用 Dirichlet eta 级数 + 显式尾部界，证明 `|ζ(s)| ≤ C`（C 例如 2）或 `|ζ(s)| ≥ c`（区间隔离的下界侧）；
- 实现建议：eta 有限和 + 尾部界（`|Σ_{n>N} (−1)^{n−1} n^{−s}| ≤ N^{−σ}` 型），用 `Real`/`Complex` 的范数不等式；三角函数 `cos(t log n)`/`sin(t log n)` 的有理近似用 Mathlib 的 `Real.cos` 界或自建有理区间（注意：这是主要难点）；
- 记录：单点耗时、文件大小、需要的假设/常量；若 4 h 内做不出，记录卡点（哪一步 Mathlib 缺什么）并转向 E1a。

**判据**：若单断言/单点内核成本 > 10 ms，则 1e9 点不可行（需在报告中明确给出线性外推）。

### E2. 显式公式微证书（≤6 h；含 E2b 零点表最小数据实验，必做）
- 用 `ZetaTruncatedExplicitPsi` 对 `x = 10^4`（或 10^6）、`T = 100`（或 300）做完整实例：
  1. 取一个有限的零点集合 `Z`（|im|≤T；可用已知零点表/手工列表，或先用 `ZetaZeroCountExplicit` 的计数结果+已知低零点）；
  2. 在 Lean 里把定理实例化，得到 `‖Σ_{n≤x}(x−n)Λ(n) − (x²/2 − Σ_{ρ∈Z} m_ρ x^{ρ+1}/(ρ(ρ+1)))‖ ≤ 2x²(logT+5)/T + 4x` 的实例；
  3. 尝试由此推出一个玩具界（例如 `ψ(x) ≤ C·x` 或 `|ψ(x)−x| ≤ C√x`，C 很大也没关系）——哪怕用很松的界；
- 记录：需要多少行胶水、编译时间、文件大小；**特别记录**矩形核尾部 `2x²(logT+5)/T` 在 `x=1e19` 时若要压到 `0.94√x` 量级需要的 `T`（这是判断“现有显式公式能否直接用于 Büthe 目标”的关键数字）。
- 若 4 h 内推不出玩具界：记录卡在哪一步（例如零点集合的可构造性、`Λ` 与 `ψ` 的桥接、复数幂的界），并给出 Mathlib 缺口清单（这本身就是有价值的 NO-GO 证据）。
- **E2b（零点表最小数据）**：用 64 位定点/有理数编码 10–100 个零点（γ + 误差区间），尝试用最简隔离手段（符号变化/辐角增量/|ζ| 下界）证明其中一个数是零点；测成本。若单个零点核验 > 1 min，则完整零点表路线（W1）在 1e9–1e11 规模下 NO-GO——这个结论直接写进报告。

### E3. 缩放实验（≤3 h）
- **数据表路线**：生成 n = 100 / 1000 / 10000 条“数据断言”的 Lean 文件（例如每条 `example : |f_i| ≤ c_i := by norm_num` 或 `decide`），测文件大小、编译时间；拟合线性/超线性曲线，外推到 n = 1e9 / 3.6e11（Büthe 零点数），给出“是否排除”的结论。
- **极值表路线**：生成 m = 100 / 1000 个“区间极值”断言（每条对应一个 `[x,2x]` 的 `Mψ±(x)`），用 `linarith`/`norm_num` 组合；测成本，外推到 Büthe 的区间数（约 log₂(1e19/1e10) ≈ 30 个 2 倍区间，其实很少！）——**注意这条路线可能很便宜**，认真评估：Büthe 的 Table 1 只有 ~几十个区间（`[x,2x]`），如果证书只需存这几十个极值 + 误差项，那么“极值表路线”完全可能在 2 MiB / 20 min 内完成。**E3 的重点是验证这一点**。
- 输出：两条路线的可行性曲线与结论。

### E4. 汇总与 go/no-go（≤2 h）
回答并写入 REPORT：
1. **微证书是否可行**：Lean 内核复核一个“数据+判定”的小证书，实测成本是多少？（E1/E2 数据）
2. **数据表路线是否排除**：按 E3 外推，1e9–3.6e11 个零点/断言在 20 min 内核 + 2 MiB 下是否不可能？（给出数字）
3. **解析化/极值表路线是否可能**：如果只需几十~几千个极值+误差常数，是否可行？需要形式化哪些归约定理（Büthe Prop 1–4/Lemma 1–3）？工作量估计（人周）。
4. **给中心组的资源/规则清单**：若可行，列出需要什么（零点数据、算力、预构建、索引白名单、依赖上限豁免、文件/时间限制是否要改）；若不可行，给出“现行规则下此路不通”的结论与替代方案（改任务规格/RH 替代路线）。

---

## 4. 报告模板（写入 `_scratch/cert_mva/REPORT.md`）

```markdown
# 数值证书 Lean 内核核算 MVA 报告（日期）

## 0. 结论（≤300 字）
[GO / NO-GO / 部分 GO，一句话理由]

## 1. 实验数据
| 实验 | 做法 | 墙钟耗时 | 文件大小 | 每点成本 | 备注 |
|---|---|---|---|---|---|
| E1a ... |

## 2. 四个问题的回答
1. 微证书可行吗：...
2. 数据表路线：...
3. 极值表/解析化路线：...
4. 资源/规则清单：...

## 3. 阻塞与缺口
[Mathlib 缺什么、平台限制卡在哪、哪些实验没做完为什么]

## 4. 文件清单
[代码/日志路径]

## 5. 建议下一步
[给中心组 / 给普通 agent]
```

---

## 5. 开始步骤（前 30 分钟）

1. 读 `<workspace>\cert_how.md`（至少 §0–§7）与 `_scratch/buthe2018.txt` 的 Theorem 2/§6 段；
2. 确认工具链：`cd <goldbach-repo>\lean; lake env lean --version`（应 4.36.0, 611c117）；确认 `.lake` 有 Mathlib 缓存；
3. 建 `<goldbach-repo>/_scratch/cert_mva\`；
4. 先做 E1a（最便宜）——写一个 50 行的区间算术 + `decide` 小例子，跑通并计时；
5. 按 E1→E2→E3→E4 推进，每完成一个实验就在 REPORT 里补一节；
6. 结束时把结论摘要（≤300 字）用中文发给主会话（并通过主会话转给用户）。

---

## 6. 常见坑（本仓库实测）

- Windows 控制台 GBK：Python 输出中文先 `set PYTHONIOENCODING=utf-8`；Lean 文件 UTF-8 无 BOM；
- 执行命令用 `cmd /c "..."` 包装（PowerShell 管道会吞输出）；长命令写进 `.ps1`/`.py` 再跑；
- 不要 `lake update`；`lake exe cache get` 一次只跑一个；
- import 社区模块前先 `lake build <模块>`（本地 olean 不存在会报 unknown module prefix）；
- 单文件 >2 MiB 会被守卫拒；`decide +kernel` 大表可能编译很慢（用 `--no-kproof` 只是提交选项，编译仍要跑）；
- 内存：一次一个 `lake env lean`；编译前 `Get-CimInstance Win32_OperatingSystem | Select FreePhysicalMemory` 看空闲 >5 GB；
- 若 `lake env lean` 报 Aesop IR 错误，`lake build Aesop`（~3 s）；
- 平台静态守卫：证明文件（含注释）禁双引号 `"`、`native_decide`、`a % b`、非上限类 `set_option`、`axiom/sorry` 等；MVA 代码也请遵守，因为将来可能被提升为证书模块。

---

## 7. 时间盒与终止条件

- 总时间盒：**≤2 天**（16 h 有效工作时间）；建议 E0 1h、E1 4h、E2 6h、E3 3h、E4 2h。
- 任一实验 2 h 无实质进展 → 记录阻塞原因，换下一实验；
- 若 E1a 都无法在 20 min 内核复核查验 10^4 级断言 → 直接判“数据表路线不可行”，重点做 E3 的极值表路线；
- 若 E2/E3 显示“极值表路线可行”（几十~几千个数 + 形式化归约）→ 判 GO，并给中心组资源清单；
- 不要在未做 E3 前就下“完全不可行”结论（极值表路线可能很便宜）。
