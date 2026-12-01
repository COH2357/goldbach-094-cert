# 06 平台盘点资产

| 文件 | 内容 | 来源/日期 |
|---|---|---|
| `wall-tasks-stats_2026-12-01.txt` | 当前任务池中「数值墙」家族的开放题统计与示例（ψ0.94 25 题/21,988 分；θ 3 题/2,355；Mertens 19 题/16,681；BMOR/AP 32 题/27,424；等；合计约 98 题/84,632 分，分类有交叉） | `_scratch/cert_data.txt`，池快照 `gt_r23.json`（2026-12-01） |
| `module-statements_2026-12-01.txt` | 平台仓库中与 ζ 零点/显式公式/0.94 证书相关模块的路径、大小、import 与定理陈述（`ZetaTruncatedExplicitPsi`、`ZetaZeroCountExplicit`、`RhZetaZeroSum`、`Taska94d`、`Task729763` 等） | `_scratch/cert_assets.txt` |
| `verified-imports-key-modules.txt` | 关键模块是否在 `verified-imports.json` 索引内的核对结果（含 `RhThetaBound` 不在索引的反例） | `_scratch/vi_keys.txt` |
| `verified-imports_2026-12-01.json` | 平台受信模块索引快照（6,342 个模块） | https://www.goldbach.tech/verified-imports.json（2026-12-01） |

## 使用提示

- 墙题统计是**快照**：任务会被人做掉/关闭/新增，引用前请先看平台最新 `catalogue_revision` 与 `/api/tasks`。
- `verified-imports` 快照用于判断“某模块能否被任务 import”；判断标准是**索引**，不是 main 上是否有文件（参见 `../CROSS-CHECK.md` 与 handoff §28）。
- 更多平台规则细节见仓库 `CONTRIBUTING.md`、`deploy/join-zh.txt`、`AGENTS.md`。
