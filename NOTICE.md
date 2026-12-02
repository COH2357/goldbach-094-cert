# NOTICE / 第三方材料与授权说明

本仓库是「0.94 墙 / 数值证书」项目的资料库。除了项目自身的分析与实测外，包含以下第三方材料，**转载/公开前请核对各自授权**：

| 材料 | 来源 | 授权/获取方式 |
|---|---|---|
| `01-literature/Buthe2018_analytic-psi_arXiv1511.02032.pdf`（及 `.txt` 提取文本） | J. Büthe, *An analytic method for bounding ψ(x)*, Math. Comp. 87 (2018) | arXiv:1511.02032（按 arXiv 页面许可使用；`.txt` 为本地 OCR/提取文本） |
| `01-literature/Buthe2015_PhD-thesis_Bonn.pdf` | J. Büthe, *Untersuchung der Primzahlzählfunktion und verwandter Funktionen*, PhD thesis, Universität Bonn, 2015 | 波恩大学开放获取库（bonndoc，链接见下）；请按该库条款使用 |
| `01-literature/Buthe2015_PhD-thesis_data-and-appendices.pdf` 与 `..._data.zip`、解包目录 | 上述博士论文的附录 B 数据（`psi-bounds6` 输出、参数、`NPiX` 数据） | 同上（论文附带数据）；请按该库条款使用 |
| `02-external-reports/Gemini_report1_...md`、`Gemini_report2_...md` | 由 Gemini（外部 AI）生成，用户提供 | 用户所有；引用请注明为 AI 生成的分析稿 |
| `02-external-reports/literature-review_2026-11-30_beyond-0.94-paths.md` | 用户/前序 agent 整理 | 用户所有 |
| `07-contributions/2026-12-02_feng-ruijie_mertens-one-sided-packed/` | feng-ruijie（外部贡献，PR #1） | 随本仓库以 CC BY 4.0 归档并注明作者；如作者另有声明，以作者声明为准 |

项目自身内容：`README.md`、`ONE-PAGER.md`、`DISTRIBUTION.md`、`CROSS-CHECK.md`、`CHANGELOG.md`、`MANIFEST.md`、`03-internal-analysis/`、`04-mva-tests/`、`05-prompts/`、`06-lean-assets/`（含平台公开 API 快照）、`07-contributions/README.md` 等；外部贡献材料见上表。

**公开版处理（2026-12-01）**：第三方 PDF/数据已从仓库移出、只留链接；内部绝对路径已脱敏。若要在仓库内重新分发论文 PDF，请先核对许可。
1. 确认 `01-literature/` 中 PDF/数据的再分发符合各自许可（或改为只放链接 + 本地提取文本）；
2. 删除任何内部路径/账号信息（如 `E:\...` 路径、平台 handle）；
3. 保留本 NOTICE 与来源链接。

来源链接：
- arXiv:1511.02032 — https://arxiv.org/abs/1511.02032
- 博士论文 — https://bonndoc.ulb.uni-bonn.de/xmlui/handle/20.500.11811/6448
- goldbach.tech 平台 — https://www.goldbach.tech
