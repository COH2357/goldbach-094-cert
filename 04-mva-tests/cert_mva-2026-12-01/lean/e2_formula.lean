-- E2 part A: instantiate the platform's existing rectangular-kernel explicit formula
-- (Conjectures.Goldbach.ZetaTruncatedExplicitPsi) at concrete numbers, and discharge
-- the tail with a closed integer constant.
-- Purpose: measure how many glue lines a usable numerical instance costs, and what the
-- tail degenerates to at small x.
import Conjectures.Goldbach.ZetaTruncatedExplicitPsi

namespace CertMVA

open ArithmeticFunction

/-- log 10 <= 3, from exp 1 > 2.7182818283. -/
theorem log_ten_le_three : Real.log 10 ≤ 3 := by
  rw [Real.log_le_iff_le_exp (by norm_num : (0 : ℝ) < 10)]
  have h5 : Real.exp 3 = Real.exp 1 ^ 3 := by
    have h := Real.exp_nat_mul 1 3
    simpa using h
  rw [h5]
  nlinarith [Real.exp_one_gt_d9, Real.exp_pos 1]

/-- 2*x^2*(L+5)/T + 4*x with x = 10^4, T = 100 is at most 22040000 for L <= 6. -/
theorem tail_1e4_100 : ∀ L : ℝ, L ≤ 6 →
    2 * (10000 : ℝ) ^ 2 * (L + 5) / 100 + 4 * 10000 ≤ 22040000 := by
  intro L hL
  have hsum : L + 5 ≤ 6 + 5 := by linarith
  have hp : (0 : ℝ) ≤ 2 * (10000 : ℝ) ^ 2 / 100 := by norm_num
  have e1 : 2 * (10000 : ℝ) ^ 2 * (L + 5) / 100
      = (2 * (10000 : ℝ) ^ 2 / 100) * (L + 5) := by ring
  have e2 : 2 * (10000 : ℝ) ^ 2 * (6 + 5) / 100
      = (2 * (10000 : ℝ) ^ 2 / 100) * (6 + 5) := by ring
  have h1 : 2 * (10000 : ℝ) ^ 2 * (L + 5) / 100
      ≤ 2 * (10000 : ℝ) ^ 2 * (6 + 5) / 100 := by
    rw [e1, e2]
    exact mul_le_mul_of_nonneg_left hsum hp
  have hc : 2 * (10000 : ℝ) ^ 2 * (6 + 5) / 100 + 4 * 10000 = 22040000 := by norm_num
  linarith

/-- 2*x^2*(L+5)/T + 4*x with x = 10^4, T = 300 is at most 7400000 for L <= 6. -/
theorem tail_1e4_300 : ∀ L : ℝ, L ≤ 6 →
    2 * (10000 : ℝ) ^ 2 * (L + 5) / 300 + 4 * 10000 ≤ 7400000 := by
  intro L hL
  have hsum : L + 5 ≤ 6 + 5 := by linarith
  have hp : (0 : ℝ) ≤ 2 * (10000 : ℝ) ^ 2 / 300 := by norm_num
  have e1 : 2 * (10000 : ℝ) ^ 2 * (L + 5) / 300
      = (2 * (10000 : ℝ) ^ 2 / 300) * (L + 5) := by ring
  have e2 : 2 * (10000 : ℝ) ^ 2 * (6 + 5) / 300
      = (2 * (10000 : ℝ) ^ 2 / 300) * (6 + 5) := by ring
  have h1 : 2 * (10000 : ℝ) ^ 2 * (L + 5) / 300
      ≤ 2 * (10000 : ℝ) ^ 2 * (6 + 5) / 300 := by
    rw [e1, e2]
    exact mul_le_mul_of_nonneg_left hsum hp
  have hc : 2 * (10000 : ℝ) ^ 2 * (6 + 5) / 300 + 4 * 10000 ≤ 7400000 := by norm_num
  linarith

/-- A fully concrete instance of the platform explicit formula: x = 10^4, T = 100.
The zero set stays existential (it cannot be enumerated or isolated with the modules
that exist today), and the right-hand side is discharged to the integer 22100000. -/
theorem explicit_psi_instance_1e4 :
    ∃ Z : Finset ℂ, (∀ s : ℂ, s ∈ Z ↔ 0 < s.re ∧ s.re < 1 ∧ |s.im| ≤ 100 ∧ riemannZeta s = 0) ∧
      ‖(((∑ n ∈ Finset.Icc 1 ⌊(10000 : ℝ)⌋₊, ((10000 : ℝ) - (n : ℝ)) * vonMangoldt n : ℝ)) : ℂ)
        - ((((10000 : ℝ) ^ 2 / 2 : ℝ) : ℂ)
          - ∑ ρ ∈ Z, ((analyticOrderNatAt riemannZeta ρ : ℕ) : ℂ) * (10000 : ℂ) ^ (ρ + 1) / (ρ * (ρ + 1)))‖
      ≤ 22100000 := by
  obtain ⟨Z, hZ, hb⟩ :=
    Conjectures.Goldbach.ZetaTruncatedExplicitPsi 10000 100 (by norm_num) (by norm_num)
  refine ⟨Z, hZ, le_trans hb ?_⟩
  have hlog : Real.log 100 ≤ 6 := by
    have h2 : Real.log 100 = 2 * Real.log 10 := by
      have h : (100 : ℝ) = 10 ^ 2 := by norm_num
      rw [h, Real.log_pow]
      push_cast
      ring
    have h3 := log_ten_le_three
    linarith
  linarith [tail_1e4_100 (Real.log 100) hlog]

/-- The same instance at T = 300: the tail shrinks by 3x, confirming the 1/T scaling,
but at x = 10^4 it is still 10^5 times the size of 0.94*sqrt(x). -/
theorem explicit_psi_instance_1e4_T300 :
    ∃ Z : Finset ℂ, (∀ s : ℂ, s ∈ Z ↔ 0 < s.re ∧ s.re < 1 ∧ |s.im| ≤ 300 ∧ riemannZeta s = 0) ∧
      ‖(((∑ n ∈ Finset.Icc 1 ⌊(10000 : ℝ)⌋₊, ((10000 : ℝ) - (n : ℝ)) * vonMangoldt n : ℝ)) : ℂ)
        - ((((10000 : ℝ) ^ 2 / 2 : ℝ) : ℂ)
          - ∑ ρ ∈ Z, ((analyticOrderNatAt riemannZeta ρ : ℕ) : ℂ) * (10000 : ℂ) ^ (ρ + 1) / (ρ * (ρ + 1)))‖
      ≤ 7400000 := by
  obtain ⟨Z, hZ, hb⟩ :=
    Conjectures.Goldbach.ZetaTruncatedExplicitPsi 10000 300 (by norm_num) (by norm_num)
  refine ⟨Z, hZ, le_trans hb ?_⟩
  have hlog : Real.log 300 ≤ 6 := by
    have h1 : Real.log 300 ≤ Real.log 1000 := by
      apply Real.log_le_log (by norm_num)
      norm_num
    have h4 : Real.log 1000 ≤ 9 := by
      have h2 : Real.log 1000 = 3 * Real.log 10 := by
        have h : (1000 : ℝ) = 10 ^ 3 := by norm_num
        rw [h, Real.log_pow]
        push_cast
        ring
      have h3 := log_ten_le_three
      linarith
    linarith
  linarith [tail_1e4_300 (Real.log 300) hlog]

end CertMVA
