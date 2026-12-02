# 04 MVA 实测结果（用户指派的 agent，2026-12-01）

相关外部贡献：[07-contributions/2026-12-02_feng-ruijie_mertens-one-sided-packed](../07-contributions/2026-12-02_feng-ruijie_mertens-one-sided-packed/README.md)（Mertens 单侧打包实测；不改变本目录 MVA 结论）。

原始目录：`<goldbach-repo>/_scratch/cert_mva\`（2026-12-01 15:30–16:33 运行）
现位置：`cert-0.94/04-mva-tests/cert_mva-2026-12-01/`

## 先看什么

1. `SUMMARY.md` —— 300 字结论（可直接贴给用户/中心组）
2. `REPORT.md` —— 完整实测（§0 结论、§1 数据表、§2 四个问题、§3 阻塞与缺口、§4 文件清单、§5 建议）
3. `E0_notes.md` / `E0_modules.md` / `E0_sieve_cert.md` —— 平台资产与既有证书审计

## 关键实测数字

| 项目 | 数值 |
|---|---|
| Büthe Table 1（微证书） | 31 行 / 62 个数；2,682 B / 53 行 / 39.6 s；内核 5.93 ms/条、103 B/条、258 KB/条 |
| Lean 内核初等算术吞吐 | ≈2.0×10³ 次运算/秒（比编译代码慢 10⁵–10⁶×） |
| 数据表路线 | 2 MiB→2.0×10⁴ 条；20 min→2.0×10⁵ 条；16 GiB→6.5×10⁴ 条；Büthe 需 10¹¹–10¹² 条（差 5×10⁶ 倍） |
| 零点表规模 | 3.6×10¹¹ 个零点、16 B/个≈5.7 TB；装成 Lean 文件需 2.7×10⁶ 个文件（16 叉树≥6 层，构建≥10⁵ h） |
| 矩形核 T 门槛 | x=10¹⁹ 需 T≈5.09×10³⁰（内核已证 T>10³⁰）；Büthe Bessel 核 T=3.22×10⁹；差 1.6×10²¹ 倍 |
| 归约层工作量 | Prop1 3–5、Prop2 4–6、Prop3 3–4、Prop4 4–6、Prop5–6 6–10、Lemma1–3 3–5、零点隔离 8–15 ⇒ **31–51 人周** |
| 其他 | `import Mathlib` 热启动 34.8 s；`Taska94d` 1.55 MB、9,941 行、959 声明、591 处 `decide +kernel`；198 KB 证书重编译 325 s |

## 文件结构

- `lean/`：E1a 打包表、E2b 矩形核 T 门槛、E3b Table 1 全表核验（已通过）、E2a 显式公式实例（未编译，环境原因见 REPORT §3.2）、smoke 基线；
- `gen/`：生成器（E1a/E3 数据表、成本模型）；
- `logs/`：Lean 日志、墙钟秒数、内存采样；失败调试日志也在（`e2_threshold{,2..7}` 为调试过程，最终以 `e2_threshold8 = 37.85 s` 为准）；
- 注意：报告中的路径写作 `_scratch/cert_mva/...`，现已整体移到本目录，复现时按相对路径映射。

## 复现提示

- 环境：Lean 4.36.0 / Mathlib `fc4f59e577fe`；本机 `.lake` 是 junction（`<lean-cache>`），在 workspace-write 沙箱下写 `.lake` 会 permission denied（REPORT §3.2），需要 danger-full-access 或把 `.lake` 实体化到工作区内；
- 报告里 E2a 未通过是环境原因，不是数学错误；E1a/E2b/E3b 的结论不受影响。
