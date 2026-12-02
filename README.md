# 「0.94 墙」数值证书项目资料库（cert-0.94）

> **公开仓库说明（2026-12-01）**：本仓库为公开分享版；第三方论文/数据（Büthe 论文、博士论文、附录数据）**不随仓库分发**，只保留链接与关键数字（见 `01-literature/README.md`）。内部绝对路径已脱敏为 `<workspace>` / `<repo>` 等占位符。本仓库是研究笔记与实测记录，非同行评审论文。

> 最后整理：2026-12-02
> 状态：**分析完成 / MVA 实测完成 / 外部报告 1+2 已归档 / 原始文献与附录数据已归档 / 外部贡献 1 份已归档**
> 维护：本目录是 0.94 墙项目的**唯一权威资料库**；其它位置的同名文件应视为副本或历史版本。

---

## 0. 一句话结论

**0.94 墙（Büthe 2018，`|x−ψ(x)| ≤ 0.94√x` on `11<x≤10^19`）在 goldbach.tech 现行平台规则下，纯 Lean 内核核算路线 = NO-GO；**
**唯一有价值的可立项部分是「Büthe Table 1 微证书（2.7 KB 数据，内核 40 秒可核验）+ 归约定理形式化（估 31–51 人周）」，但它仍解决不了“求值量”问题；**
**若坚持要 0.94，必须先改平台规则（允许数值引理通道 / verified extraction）——这是唯一真正的门。**

（依据：`03-internal-analysis/cert_how.md` 分析 + `04-mva-tests/cert_mva-2026-12-01/REPORT.md` 实测 + `02-external-reports/` 两份 Gemini 报告。）

---

## 1. 背景：0.94 墙是什么

- Büthe 2018（`01-literature/Buthe2018_analytic-psi_arXiv1511.02032.pdf`）Theorem 2：
  `|x−ψ(x)| ≤ 0.94√x`（`11 < x ≤ 10^19`），以及同源的 `ϑ`、`li−π`、`π*`、Skewes 下界等估计。
- 平台现状：`[10^6,10^10]` 用筛法证书验证（`Taska94d` 等，1.55 MB）；`[10^10,1.024×10^19]` 的**解析部分没有任何形式化**。
- 为什么绕不过：0.94 依赖低位零点三角和的**相位抵消**；RH（`RhSchoenfeldPsi`）在 `[10^10,10^19]` 比 0.94 弱 20–50 倍；零点自由区 / `Re>7/8` 半平面 / θ 桥都更弱或循环。

## 2. 关键数字一览（全部来自本目录内的实测/原始文献）

| 项目 | 数值 | 来源 |
|---|---|---|
| Büthe 计算输入 | 零点到高度 `10^11`（精度 2^-64） | 2018 论文 §6；2015 论文附录 B |
| Büthe 计算成本 | <1200 CPU h（2010 Xeon）、峰值内存 340 GB、最大分片 1.25×10^10 项、最大区间分 13 块（单块 290 h）、舍入界 0.016 | 2018 论文 §6 |
| Table 1（0.94 的全部解析数据） | **31 行 / 62 个有理数**，写成 Lean + 内核核验 **2,682 B / 53 行 / 39.6 s** | MVA E3b |
| Lean 内核初等算术吞吐 | ≈ **2.0×10³ 次运算/秒**（比编译代码慢 10⁵–10⁶ 倍） | MVA E1a |
| 数据表路线容量 | 单文件 2 MiB → **2.0×10⁴ 条**；20 min 内核 → 2.0×10⁵ 条；16 GiB → 6.5×10⁴ 条；**Büthe 需 10^11–10^12 条**（差 5×10⁶–5×10⁷ 倍） | MVA E3 |
| 零点数据体积 | 3.6×10^11 个零点 ×16 B ≈ **5.7 TB**；装成 Lean 文件需 **2.7×10⁶ 个文件**（16 叉树 ≥6 层，构建 ≥10⁵ 小时） | MVA §2.2 |
| 现有矩形核显式公式（`ZetaTruncatedExplicitPsi`）压到 0.94 所需 | `x=10^19` 时 **T ≈ 5.09×10^30**（`T>10^30` 已在 Lean 内核证明），而 Büthe 的 Bessel 核 `T=3.22×10^9`，差 **1.6×10^21 倍** | MVA E2b |
| 最小可取区间（论文附录 B，x=10^10） | `c=21, eps=1e-6, T1=1.26×10^7` → **Nzeros ≈ 2.7×10^7 个**；4 B/零点 ≈ **>100 MiB**，超出平台源码预算 | Gemini 报告二 §五 |
| 归约定理形式化工作量 | Prop 1–6 + Lemma 1–3 + 零点隔离 ≈ **31–51 人周（8–12 人月）** | MVA §2.3 |
| 平台限制 | 单文件 ≤2 MiB；源码编译 ≤30 min；内核复核 ≤20 min；内存 ≤16 GiB；任务社区依赖（直接+间接）≤16；禁 `axiom/sorry/native_decide`；只认 `verified-imports` 索引；不认外部二进制 | 仓库 `CONTRIBUTING.md` / `deploy/join-zh.txt` |

## 3. 目录结构与看什么

```
cert-0.94/
├── README.md                  ← 本文件（先读）
├── DISTRIBUTION.md            ← 分发指南（给中心组 / agent / 公开，各自取哪些）
├── CROSS-CHECK.md             ← 四份材料（报告1/报告2/cert_how/MVA）结论对照与差异
├── CHANGELOG.md               ← 本资料库变更记录
├── ONE-PAGER.md               ← 一页纸结论（可直接贴给别人）
├── MANIFEST.md                ← 文件清单（大小 + SHA-256 前 16 位）
├── 01-literature/             ← 原始文献（Büthe 2018 论文、2015 博士论文、附录数据包）
├── 02-external-reports/       ← 外部报告（Gemini 报告 1、报告 2、文献综述）
├── 03-internal-analysis/      ← 我们自己的分析（cert_how.md + historical-2026-11/ 历史笔记）
├── 04-mva-tests/              ← 用户 agent 的 MVA 实测（报告、LeAN 代码、生成器、日志）
├── 05-prompts/                ← 特化 agent 提示词（certprompt.md，已执行，保留为模板）
├── 06-lean-assets/            ← 平台现状盘点（墙题统计、模块清单、verified-imports 快照）
├── 07-contributions/          ← 外部贡献（报告 + 代码 + 实测；维护者未独立复核全部数值）
└── _inbox/                    ← 以后收到的补充材料（报告三、新文献、测试结果）放这里
```

**推荐阅读顺序**：本 README → `ONE-PAGER.md` → `04-mva-tests/cert_mva-2026-12-01/REPORT.md`（实测细节）→ `03-internal-analysis/cert_how.md`（工程分析）→ `02-external-reports/` 两份报告；外部贡献看 `07-contributions/README.md`（按需）。

## 4. 四份核心材料的关系

| 材料 | 谁写的 | 角色 | 关键结论 |
|---|---|---|---|
| `02-external-reports/Gemini_report1_...` | Gemini（外部 AI） | 第一版技术评估 | 0.94 依赖零点三角和；单人沙盒不可行；组织级算力+改规则才可能 |
| `02-external-reports/Gemini_report2_...` | Gemini（外部 AI） | 补充评估（2015 论文 + 零点表） | 2015 博士论文附录能省“28 区间参数调优 + Appendix A 误差证明重建”，但不含零点坐标；零点表与 0.94 是上下游关系；零点数据 >100 MiB（最小档）/5.7 TB（全量） |
| `03-internal-analysis/cert_how.md` | 本会话（内部） | 工程分析 + MVA 提示词设计 | 证书三层（数据/判定/归约）；平台已有 `ZetaTruncatedExplicitPsi`、`ZetaZeroCountExplicit` 但无用 Bessel 核；墙题统计 98 题/8.4 万分 |
| `04-mva-tests/cert_mva-.../REPORT.md` | 用户派的 MVA agent | **实测**（最关键） | 微证书可行且便宜；数据表路线被三条上限排除；矩形核 T 门槛 5.09×10^30；归约层 31–51 人周；**纯内核路线 NO-GO，规则改是唯一门** |

## 5. 已确认的事实（可直接引用）

1. **微证书可行且极便宜**：Table 1 的 62 个数写成 Lean 数据 + `decide +kernel` 核验，2.7 KB / 53 行 / 40 秒。
2. **数据表路线不可行**：2 MiB/20 min/16 GiB 三条上限都比 Büthe 需要的数据量小 5×10⁶ 倍以上；把零点表搬进 Lean 是“写 2.7×10⁶ 个文件”，结构性不可达。
3. **平台现有显式公式（矩形核）不能替代 Bessel 核**：`x=10^19` 需 `T≈5×10^30`，与 Büthe 的 `3.22×10^9` 差 1.6×10^21 倍；“把 T 调大一点”这条路彻底关闭。
4. **零点表与 0.94 是上下游**：零点表（原料）→ 三角和求值/极值（加工）→ 显式界（成品）。平台没有零点表（只有“计数界”与“存在量词零点集”），Büthe 用的外部零点表不能当公理导入；2015 论文附录数据只有参数/极值日志，**没有零点坐标**。
5. **唯一门槛是规则**：要么允许“数值引理通道”（数值断言以带签名、有限、可审计的 axiom 形式进入 KProof 公理清单），要么做 verified extraction；否则必须在 Lean 内重跑 ≈1200 CPU 小时的多精度计算（换算到内核 ≈10³–10⁵ CPU 年）。
6. **Büthe 论文里其它数值有意义**：Theorem 2 的 `ψ/ϑ/li−π/π*/Skewes` 全部由同一 Table 1 + 筛法段 (6.2) + Lemma 1–3 推出；但一次性证书工程（31–51 人周）仍解决不了求值量问题。BKLNW Table 8 有 1.3–2.2% 已知错误风险，不宜作为证书目标。
7. **外部贡献（2026-12-02）**：`07-contributions/` 归档了 feng-ruijie 的 [Mertens 单侧平滑与打包核验实测](./07-contributions/2026-12-02_feng-ruijie_mertens-one-sided-packed/README.md)；它用两次正紧支撑平均和批量打包整数核验，给出 0.94 单侧子题的吞吐基线，**不改变** §0 的纯内核 NO-GO，数值结论尚待独立复核。

## 6. 待办 / 收件箱

- [ ] 若组织层面决定推进：先做 **Lemma 1 试点**（`ψ→ϑ`，3–5 人周）+ `Task729763` 端到端，风险最低。
- [ ] 若决定改规则：按 MVA §2.4 的 6 条清单与中心组沟通（数值引理通道 / verified extraction / 单文件与依赖上限 / 预构建 / 索引白名单 / 数据与算力）。
- [ ] 以后收到的补充材料请放 `_inbox/`（命名规范见 `_inbox/README.md`），整理后再归入 01/02/04/06/07。
- [x] 2026-12-02：PR #1 的 Mertens 单侧打包实测已整理到 `07-contributions/2026-12-02_feng-ruijie_mertens-one-sided-packed/`。
- [ ] 文献缺口：BKLNW 2021 原文（2002.11068）、Platt 零点验证论文、Mossinghoff–Trudgian–Yang 2024、Fiori–Jaskari 等（需要时再补）。

## 7. 引用与来源

- Jan Büthe, *An analytic method for bounding ψ(x)*, Math. Comp. 87 (2018), arXiv:1511.02032（本地：`01-literature/Buthe2018_analytic-psi_arXiv1511.02032.pdf`）。
- Jan Büthe, *Untersuchung der Primzahlzählfunktion und verwandter Funktionen*, PhD thesis, Bonn, 2015（本地：`01-literature/Buthe2015_PhD-thesis_Bonn.pdf`；附录数据：`Buthe2015_PhD-thesis_data-and-appendices.pdf`、`..._data.zip`）。
- goldbach.tech 平台规则：仓库 `CONTRIBUTING.md`、`deploy/join-zh.txt`、`AGENTS.md`。
- 内部资料：`<workspace>\goldbach-handoff.md` §28–§34；`<workspace>\goldbach-handoff-prompt.md`「0.94 墙 / 数值证书」节。

## 8. 重复文件处理（2026-12-01 17:10 整理）

- 用户提供的 `<goldbach-repo>\resource\`（7 个文件：Büthe 论文/博士论文/附录数据、两份 Gemini 报告、文献综述）**已全部读入并归入本库**；唯一副本原则：原件复制到 `01/02` 后，仓库内 `resource/` 已删除（仓库保持干净）。
- 已删除的重复：`notes/discussion-backups/goldbach_0_94_wall_analysis_report.md`（与报告一逐字节相同）；解包目录里的 `3973-data/pdf/data.pdf`（与 `Buthe2015_PhD-thesis_data-and-appendices.pdf` 逐字节相同）。
- 保留的重复：`04-mva-tests/.../logs/` 中少量空日志/调试日志内容相同——这是 MVA agent 的原始证据，按“证据完整性优先”保留（REPORT 里有说明其来历）。
- 历史笔记（`notes/certificate-*.md`、`cert_cost_model.txt` 等）已迁入 `03-internal-analysis/historical-2026-11/`，不再散落在 `notes/`。
