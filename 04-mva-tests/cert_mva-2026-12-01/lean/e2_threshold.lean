-- E2 part B: what truncation height T does the platform's existing rectangular-kernel
-- explicit formula (Conjectures.Goldbach.ZetaTruncatedExplicitPsi) need, in order that
-- its tail term 2*x^2*(log T + 5)/T falls below 0.94*sqrt(x) = (47/50)*sqrt(x)?
-- Proved: T must exceed 10^30 at x = 10^19 (Buthe needs only T = 3.22e9), and T must
-- exceed 10^16 already at x = 10^10, the left edge of the unfilled gap.
import Mathlib

namespace CertMVA

/-- log 10 >= 2, from exp 1 < 2.7182818286. -/
theorem log_ten_ge_two : (2 : ℝ) ≤ Real.log 10 := by
  rw [Real.le_log_iff_exp_le (by norm_num : (0 : ℝ) < 10)]
  have h2 : Real.exp 2 = Real.exp 1 ^ 2 := by
    have h := Real.exp_nat_mul 1 2
    simpa using h
  rw [h2]
  nlinarith [Real.exp_one_lt_d9, Real.exp_pos 1]

/-- Generic lower bound for the rectangular-kernel tail. -/
theorem tail_lower {T M A B : ℝ} (hT : 0 < T) (hM : 0 < M) (hTM : T ≤ M)
    (hA : 0 ≤ A) (hB0 : 0 ≤ B) (hB : B ≤ Real.log T + 5) :
    A * B / M ≤ A * (Real.log T + 5) / T := by
  have h1 : 1 / M ≤ 1 / T := one_div_le_one_div_of_le hT hTM
  have h1' : (0 : ℝ) ≤ 1 / M := le_of_lt (one_div_pos.mpr hM)
  have h5 : (0 : ℝ) ≤ Real.log T + 5 := le_trans hB0 hB
  have h6 : A * B ≤ A * (Real.log T + 5) := mul_le_mul_of_nonneg_left hB hA
  have h2 : A * B * (1 / M) ≤ A * (Real.log T + 5) * (1 / T) :=
    mul_le_mul h6 h1 h1' (mul_nonneg hA h5)
  calc A * B / M = A * B * (1 / M) := by ring
    _ ≤ A * (Real.log T + 5) * (1 / T) := h2
    _ = A * (Real.log T + 5) / T := by ring

/-- For T >= 10^29, log T + 5 >= 63. -/
theorem log_lower_high {T : ℝ} (h1 : (10 : ℝ) ^ 29 ≤ T) :
    (63 : ℝ) ≤ Real.log T + 5 := by
  have hm : Real.log ((10 : ℝ) ^ 29) ≤ Real.log T :=
    Real.log_le_log (by positivity) h1
  rw [Real.log_pow] at hm
  push_cast at hm
  have h2 := log_ten_ge_two
  nlinarith

/-- At x = 10^19 the rectangular-kernel tail is still above (47/50)*sqrt(x) at T = 10^30,
so no admissible T works. -/
theorem rect_kernel_needs_T_above_1e30 :
    ∀ T : ℝ, 3 ≤ T → T ≤ 10 ^ 30 →
      (47 : ℝ) / 50 * Real.sqrt (10 ^ 19) < 2 * (10 ^ 19) ^ 2 * (Real.log T + 5) / T := by
  intro T h3 hT
  have hTpos : (0 : ℝ) < T := by linarith
  have hsq : Real.sqrt (10 ^ 19 : ℝ) ^ 2 = 10 ^ 19 := Real.sq_sqrt (by norm_num)
  have hnn : (0 : ℝ) ≤ Real.sqrt (10 ^ 19 : ℝ) := Real.sqrt_nonneg _
  have hsqrt : Real.sqrt (10 ^ 19 : ℝ) ≤ 10000000000 := by
    have h : Real.sqrt (10 ^ 19 : ℝ) ≤ 10 ^ 10 := by nlinarith
    rwa [show (10 : ℝ) ^ 10 = 10000000000 by norm_num] at h
  have hlog0 : (0 : ℝ) ≤ Real.log T := Real.log_nonneg (by linarith)
  have hA : (0 : ℝ) ≤ 2 * (10 ^ 19) ^ 2 := by norm_num
  rcases le_total T ((10 : ℝ) ^ 29) with hcase | hcase
  · have hlo := tail_lower hTpos (by norm_num : (0 : ℝ) < 10 ^ 29) hcase hA
      (by norm_num : (0 : ℝ) ≤ 5) (by linarith : (5 : ℝ) ≤ Real.log T + 5)
    have hv : 2 * ((10 : ℝ) ^ 19) ^ 2 * 5 / 10 ^ 29 = 10000000000 := by norm_num
    rw [hv] at hlo
    calc (47 : ℝ) / 50 * Real.sqrt (10 ^ 19)
        ≤ (47 : ℝ) / 50 * 10000000000 := mul_le_mul_of_nonneg_left hsqrt (by norm_num)
      _ = 9400000000 := by norm_num
      _ < 10000000000 := by norm_num
      _ ≤ 2 * (10 ^ 19) ^ 2 * (Real.log T + 5) / T := hlo
  · have hlog := log_lower_high hcase
    have hlo := tail_lower hTpos (by norm_num : (0 : ℝ) < 10 ^ 30) hT hA
      (by norm_num : (0 : ℝ) ≤ 63) hlog
    have hv : 2 * ((10 : ℝ) ^ 19) ^ 2 * 63 / 10 ^ 30 = 12600000000 := by norm_num
    rw [hv] at hlo
    calc (47 : ℝ) / 50 * Real.sqrt (10 ^ 19)
        ≤ (47 : ℝ) / 50 * 10000000000 := mul_le_mul_of_nonneg_left hsqrt (by norm_num)
      _ = 9400000000 := by norm_num
      _ < 12600000000 := by norm_num
      _ ≤ 2 * (10 ^ 19) ^ 2 * (Real.log T + 5) / T := hlo

/-- Already at the left edge x = 10^10 of the unfilled gap the rectangular-kernel
formula needs T > 10^16, i.e. ~10^16 zeros, against the 5*10^10 integers that the
existing sieve certificate handles. -/
theorem rect_kernel_needs_T_above_1e16 :
    ∀ T : ℝ, 3 ≤ T → T ≤ 10 ^ 16 →
      (47 : ℝ) / 50 * Real.sqrt (10 ^ 10) < 2 * (10 ^ 10) ^ 2 * (Real.log T + 5) / T := by
  intro T h3 hT
  have hTpos : (0 : ℝ) < T := by linarith
  have hsq : Real.sqrt (10 ^ 10 : ℝ) ^ 2 = 10 ^ 10 := Real.sq_sqrt (by norm_num)
  have hnn : (0 : ℝ) ≤ Real.sqrt (10 ^ 10 : ℝ) := Real.sqrt_nonneg _
  have hsqrt : Real.sqrt (10 ^ 10 : ℝ) ≤ 100000 := by
    have h : Real.sqrt (10 ^ 10 : ℝ) ≤ 10 ^ 5 := by nlinarith
    rwa [show (10 : ℝ) ^ 5 = 100000 by norm_num] at h
  have hlog0 : (0 : ℝ) ≤ Real.log T := Real.log_nonneg (by linarith)
  have hA : (0 : ℝ) ≤ 2 * (10 ^ 10) ^ 2 := by norm_num
  have hlo := tail_lower hTpos (by norm_num : (0 : ℝ) < 10 ^ 16) hT hA
    (by norm_num : (0 : ℝ) ≤ 5) (by linarith : (5 : ℝ) ≤ Real.log T + 5)
  have hv : 2 * ((10 : ℝ) ^ 10) ^ 2 * 5 / 10 ^ 16 = 100000 := by norm_num
  rw [hv] at hlo
  calc (47 : ℝ) / 50 * Real.sqrt (10 ^ 10)
      ≤ (47 : ℝ) / 50 * 100000 := mul_le_mul_of_nonneg_left hsqrt (by norm_num)
    _ = 94000 := by norm_num
    _ < 100000 := by norm_num
    _ ≤ 2 * (10 ^ 10) ^ 2 * (Real.log T + 5) / T := hlo

end CertMVA
