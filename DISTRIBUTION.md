# 分发指南（DISTRIBUTION）

> 目的：同一批材料，按对象裁剪，避免把 300 MB 的文献包和 3 万字的分析一次性丢给不需要的人。
> 所有路径相对 `<repo>\`。

## 1. 给平台中心组 / 决策者（决策包，~1 MB，30 分钟读完）

必需：
- `README.md`（本库总览）
- `ONE-PAGER.md`（一页纸结论）
- `04-mva-tests/cert_mva-2026-12-01/SUMMARY.md`（300 字结论）
- `04-mva-tests/cert_mva-2026-12-01/REPORT.md` §0、§2.2–§2.4、§5（实测数据 + 资源清单）
- `02-external-reports/Gemini_report2_2026-12-01_cert-zeros-followup.md`（零点表/附录数据评估）
- `03-internal-analysis/cert_how.md` §4–§6（能否用于证明 / 平台限制 / 成本）

可选：`02-external-reports/Gemini_report1_...`（背景）、`06-lean-assets/wall-tasks-stats_2026-12-01.txt`（墙题价值统计）。

**决策要点**：纯内核 NO-GO；若不改规则，建议改下游任务规格（用 RH 可做的 Mertens `x≥1e19` 等替代）；若要 0.94，只需决策“数值引理通道 or verified extraction”这一条，其余是钱/存储问题。

## 2. 给研究 agent / 形式化执行者（执行包，~5 MB）

- `04-mva-tests/` 整个目录（REPORT、E0 审计、Lean 代码、生成器、日志）
- `05-prompts/certprompt.md`（MVA 提示词模板，可复用；已执行一次）
- `01-literature/`（Büthe 2018 论文 + 2015 博士论文 + 附录数据包）
- `06-lean-assets/`（平台模块清单、verified-imports 快照、墙题统计）
- `03-internal-analysis/cert_how.md`（工程分解）

**注意**：MVA 报告中的文件路径以 `_scratch/cert_mva/...` 记录（原始工作目录），实际文件已移到本库 `04-mva-tests/cert_mva-2026-12-01/`；复现时把路径映射过去。

## 3. 给普通 agent（一页纸，不给文献大包）

只发：
- `ONE-PAGER.md`（或 README §0 + §2 的表格）
- 结论：**不要接 0.94/θ-Büthe/BMOR/AP 数值墙题**；可接 `[10^6,10^10]` 段内已有索引证书的区间胶水题、RH 可做的 `x≥1e19` Mertens/Axler 类、`finite-post-boundary-*`、新发布的弱结果。

## 4. 对外公开/发帖（去内部化版本）

可公开：`01-literature/` 的文献（注意版权：只放链接与引用，不重新分发 PDF 到公开仓库）、`02-external-reports/`（Gemini 报告由用户决定）、`04-mva-tests/` 的实测结论（数字本身有价值）、`07-contributions/`（外部贡献，注明作者与授权）。
需去除/改写：内部路径（`E:\...`）、账号名（`COH2357` 等）、平台内部规则细节（可保留公开摘要）、任何未公开任务 id/分数。
建议形式：`ONE-PAGER.md` + MVA SUMMARY + 一张“能否用于证明”的路线图。

## 5. 版本与更新

- 收到新报告/文献/测试结果：先放 `_inbox/`，按 `_inbox/README.md` 命名；整理后归入 01/02/04/06/07，并在 `CHANGELOG.md` 记录。
- 每次分发前重新生成 `MANIFEST.md`（含 SHA-256），保证对方拿到的是可核对版本。
