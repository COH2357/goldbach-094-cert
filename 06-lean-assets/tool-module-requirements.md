# 工具模块进入 `verified-imports` 的必要条件（2026-12-01 实测）

> 背景：`MertensRHLimit` 工具 PR #7174 在删除 `research/notes/...` 后仍被 advisory CI 判红。原因不是代码，而是**工具模块必须对应一个已发布的 gap（研究任务）**。

## 1. advisory 工作流要求（`.github/workflows/advisory.yml`）

PR 必须：
1. 恰好新增**一个**文件，路径匹配 `lean/Conjectures/<课题>/<引理>.lean`；
2. 该文件必须是**已发布 gap**（`research/gaps.json` 或 `research/problems.json` 的 pending 任务）的 `file`，且 `module` 一致；
3. 通过导入规则检查，然后用 gap 冻结的 `statement` 跑 Lean 核验。

因此：**没有对应 gap 的工具模块 PR 不可能通过 advisory**（会停在 `gap-of-file: the gap is not posted`）。

## 2. `verified-imports` 的生成机制（`deploy/jenkins/seed_verified_imports.py`）

索引不是“main 上所有模块”，而是：

1. 从 `research/gaps.json` + `research/problems.json` 收集所有 gap；
2. 对每个 gap，取 `module`/`file`，要求文件在 main 上、且该模块出现在某个 **ACCEPTED verdict 的 `manifest.rests_on`** 里、且文件内容 SHA-256 与主树一致；
3. 满足条件的模块才写入 `verified-imports.json`。

⇒ **即使管理员手动把工具模块 merge 进 main，只要没有对应 gap/ACCEPTED 记录，它也不会被索引，其他任务无法 import。**

## 3. 现有工具模块为什么可用

`RhSchoenfeldPsi`、`MertensAbelBridge`、`MertensSmallRangeCert`、`FinitePostBoundaryThrough524288` 等都在 `research/gaps.json` 里，例如 `L-goldbach-rh-schoenfeld-psi` 对应
`research/problems/goldbach/routes/explicit-sieve-analytic-inputs/tasks/L-goldbach-rh-schoenfeld-psi.json`；
它们经过 desk 核验/ACCEPTED 后才进入 `verified-imports`。

## 4. 让 `MertensRHLimit` 可用的正确路径

1. **注册 gap**：按 `goldbach-research-tasks` 技能准备变更集（父题、路线、冻结 Lean 声明、依赖、双语说明），走研究目录 PR；合并后平台发布该 gap（`file = lean/Conjectures/Goldbach/MertensRHLimit.lean`，`module = Conjectures.Goldbach.MertensRHLimit`，`statement` = 工具主定理）。
2. **重新提交工具 PR**：gap 在 main 后，工具 PR 可过 advisory → desk 核验 → ACCEPTED；该 gap 对应的模块进入 `verified-imports`，其他任务即可 `import`。
3. 备选：若维护者愿意直接接受“research 工件”形式，可把模块源码放在 `research/`（非 `lean/Conjectures/`），advisory 会显示 “adds no proof file” 而变绿；但这不是可 import 的模块，仍需要第 1 步才能真正可用。

## 5. 对 PR #7174 的现状

- 2026-12-01 17:25 已删除 `research/notes/mertens-rh-limit.md`，PR 现为单文件（`lean/Conjectures/Goldbach/MertensRHLimit.lean`，897 行）；
- advisory 仍红：因为 `MertensRHLimit` 没有已发布 gap（且 `seed_verified_imports.py` 也要求 gap+ACCEPTED 才会索引）；
- 结论：**需要维护者注册一个工具 gap 才能“彻底解决”**；这是平台机制，不是 PR 内容问题。

## 6. 2026-12-01 17:55 更新：PR 已关闭 + 一键复现已上线

- `MertensRHLimit` 工具 PR #7174 已 **closed**（GitHub 不能删除 PR，只能关闭）；关闭评论说明了原因（无 gap → advisory/索引不可过），并指向 gist。
- 一键复现已放进 gist（6 个文件）：https://gist.github.com/COH2357/43ab157b732a92c6752339de63a02922
  - `README.md`、`MertensRHLimit.lean`（44,316 B，SHA-256 `725e16…`）、`verify.py`、`reproduce.ps1`、`reproduce.sh`、`SHA256SUMS`
  - 脚本会浅克隆 pinned commit `1dfedf0c…` → `lake exe cache get` → `lake build` 5 个依赖 → 下载源文件到 `research/mertens-rh/` → 跑 `verify.py`，预期 `ALL CHECKS PASSED`。
  - 已在本机用 PS5.1、PS7、以及现有仓库路径测试通过；fresh-clone 的 shallow fetch（pinned SHA）也验证可达。
- Discussion #7128 已更新：一键复现命令、pinned commit、修正的字节数/文件数、PR 关闭原因与后续路径（等维护者注册工具 gap 后再开 PR → desk 核验 ACCEPTED → 进入 verified-imports）。
