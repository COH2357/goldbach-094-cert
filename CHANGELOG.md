# 变更记录（CHANGELOG）

## 2026-12-02

- 整理 PR #1（feng-ruijie）贡献：`_inbox/2026-12-02_contributor_mertens-packed/` → `07-contributions/2026-12-02_feng-ruijie_mertens-one-sided-packed/`，补作者/授权说明与复跑路径（原记录：与 Büthe 的差异、批量计时及 `0.94` 的剩余核验条件）。
- 新增 `07-contributions/README.md` 与目录约定；`_inbox/README.md` 更新归档流程。
- `MANIFEST.md` 改为按 Git blob（LF）生成，修正此前 CRLF 工作区导致的尺寸/哈希偏差；`tools/make_manifest.py` 同步更新。

## 2026-12-01

## 2026-12-01（17:10 去重整理）

- 确认用户提供的 `<goldbach-repo>\resource\` 中 7 个文件均已入本库；`resource/` 已从仓库删除（仓库干净，无未跟踪文件）。
- 去重：删除 `notes/discussion-backups/goldbach_0_94_wall_analysis_report.md`（与报告一相同）；删除解包目录 `3973-data/pdf/data.pdf`（与附录 PDF 相同）。
- 迁入历史笔记（8 个文件）→ `03-internal-analysis/historical-2026-11/`，并加子目录 README。
- 重生成 `MANIFEST.md`（144 个文件，含 SHA-256 前 16 位）。


- **17:00** 建立 `cert-0.94/` 权威资料库：归档文献（Büthe 2018 论文 + 2015 博士论文 + 附录数据 zip/解包/Readme）、两份 Gemini 报告、文献综述、内部 `cert_how.md`、MVA 实测目录、`certprompt.md`、平台盘点资产、README/DISTRIBUTION/CROSS-CHECK/ONE-PAGER/MANIFEST。
- **16:43** 收到用户提供的 Gemini 报告二（`goldbach_0_94_cert_and_zeros_followup_report.md`，8965 B）与 Büthe 2015 博士论文 PDF（700,808 B）、附录数据 PDF（303,526 B）、数据 zip（285,190 B）。
- **16:33** 用户指派的 MVA agent 完成实测：`REPORT.md`（20,125 B）与 `SUMMARY.md`（1,418 B）；结论：微证书 GO、数据表路线 NO-GO、矩形核 T 门槛 5.09×10^30、归约层 31–51 人周、纯内核路线 NO-GO。
- **16:27** 用户 agent 将 3973 系列文件与报告二放到 `<goldbach-repo>\resource\`（后移入本资料库，仓库恢复干净）。
- **16:36** 本轮内部更新：`cert_how.md` 增加 §2.5「零点表与显式界：三个工作包（W1/W2/W3）」，`certprompt.md` 增加 §1.5 与 E2b「零点表最小数据」实验。
- **14:00** `cert_how.md` 初版完成（32.9 KB）：证书三层、平台资产盘点、墙题统计（98 题/84,632 分）、三种工程模式、Büthe 其它数值优先级、MVA 实验设计。
- **13:00** `certprompt.md` 初版完成（12.8 KB）：E0–E4 MVA 计划与硬约束。

## 2026-11-30

- Gemini 报告一（`goldbach_0_94_wall_analysis_report.md`，9,491 B）：0.94 依赖零点三角和；单人沙盒不可行；组织级算力 + 改规则才可能；BKLNW Table 8 错误风险提示。
- 文献综述（`显式界文献与方向整理（超越0.94路径）.md`，7,225 B）：五个“超越 0.94”方向（拼接、零点自由区、Fiori–Jaskari、θ 桥、Zenodo Lean 资源）与各自的不可行/可用性分析。

## 来源与迁移记录

| 日期 | 原位置 | 现位置 |
|---|---|---|
| 2026-12-01 | `<workspace>\cert_how.md` | `03-internal-analysis/cert_how.md` |
| 2026-12-01 | `<workspace>\certprompt.md` | `05-prompts/certprompt.md` |
| 2026-12-01 | `<goldbach-repo>/_scratch/cert_mva\` | `04-mva-tests/cert_mva-2026-12-01/` |
| 2026-12-01 | `<goldbach-repo>\resource\`（临时） | `01-literature/`、`02-external-reports/` |
| 2026-12-01 | `<workspace>\notes\cert_how.md`、`notes\certprompt.md`（副本） | 已删除（以本库为唯一权威） |
| 2026-12-02 | `_inbox/2026-12-02_contributor_mertens-packed/` | `07-contributions/2026-12-02_feng-ruijie_mertens-one-sided-packed/` |
