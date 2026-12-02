# 02 外部报告

| 文件 | 日期 | 来源 | 核心结论 |
|---|---|---|---|
| `Gemini_report1_2026-11-30_0.94-wall-analysis.md` | 2026-11-30 | Gemini（外部 AI） | 0.94 依赖低位零点三角和相位抵消；单人沙盒不可行；组织级算力 + 解除限制“可解”；BKLNW Table 8 有 1.3–2.2% 错误风险 |
| `Gemini_report2_2026-12-01_cert-zeros-followup.md` | 2026-12-01 | Gemini（外部 AI，读了 cert_how + Büthe 2015 论文） | 证书必须能被 Lean 内核独立复核；形式化算力 ≠ 原论文 1200 CPU h；2015 论文附录 A/B 能省参数调优与误差证明重建，但不含零点坐标；零点表与 0.94 是上下游；最小档零点数据 >100 MiB（4 B/零点） |
| `literature-review_2026-11-30_beyond-0.94-paths.md` | 2026-11-30 | 用户/前序 agent | 五条“超越 0.94”方向（Büthe 延伸拼接、零点自由区常数、Fiori–Jaskari、θ 桥、Zenodo Lean 资源）的可行性分析 |

## 阅读提示

- 报告二是在读了 `cert_how.md` 之后写的，与我们的工程分析高度互补；**四份材料的一致性/差异对照见 `../CROSS-CHECK.md`**。
- 报告一里“组织级无限算力可解”的说法**需要限定**：MVA 实测显示即使解除平台限制，还缺（a）可计算超越函数/区间算术库、（b）Bessel/Logan 核形式化（31–51 人周）、（c）数值引理/verified extraction 通道。
- 以后收到的新报告（报告三、其他 AI 评估等）放 `../_inbox/`，按 `../_inbox/README.md` 命名，再归入本目录；带代码/实测的外部贡献归入 `../07-contributions/`。
