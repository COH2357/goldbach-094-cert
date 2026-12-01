-- E3b: Buthe (2018) Table 1 -- the whole numerical data layer of the 0.94 wall --
-- written as a kernel-checked table. M- and M+ are hundredths, i.e. the table is
-- stored as exact integers. Generated file, no hand editing.
import Mathlib

namespace CertMVA

/-- One row of Table 1: left endpoint x of the interval [x,2x], and the two-sided
bounds on (t - psi t)/sqrt t for t in [x,2x], in hundredths. -/
structure Row where
  x : Nat
  mLo : Int
  mHi : Int

def table1 : List Row := [
  { x := 10000000000, mLo := -77, mHi := 85 },
  { x := 20000000000, mLo := -75, mHi := 64 },
  { x := 40000000000, mLo := -73, mHi := 80 },
  { x := 80000000000, mLo := -80, mHi := 86 },
  { x := 160000000000, mLo := -88, mHi := 68 },
  { x := 320000000000, mLo := -88, mHi := 78 },
  { x := 640000000000, mLo := -66, mHi := 74 },
  { x := 1000000000000, mLo := -80, mHi := 81 },
  { x := 2000000000000, mLo := -79, mHi := 76 },
  { x := 4000000000000, mLo := -73, mHi := 73 },
  { x := 8000000000000, mLo := -80, mHi := 76 },
  { x := 16000000000000, mLo := -80, mHi := 68 },
  { x := 32000000000000, mLo := -67, mHi := 93 },
  { x := 64000000000000, mLo := -78, mHi := 77 },
  { x := 100000000000000, mLo := -79, mHi := 72 },
  { x := 200000000000000, mLo := -60, mHi := 76 },
  { x := 400000000000000, mLo := -65, mHi := 73 },
  { x := 800000000000000, mLo := -81, mHi := 88 },
  { x := 1600000000000000, mLo := -66, mHi := 86 },
  { x := 3200000000000000, mLo := -74, mHi := 86 },
  { x := 6400000000000000, mLo := -73, mHi := 66 },
  { x := 10000000000000000, mLo := -88, mHi := 74 },
  { x := 20000000000000000, mLo := -87, mHi := 70 },
  { x := 40000000000000000, mLo := -65, mHi := 73 },
  { x := 80000000000000000, mLo := -82, mHi := 77 },
  { x := 160000000000000000, mLo := -71, mHi := 92 },
  { x := 320000000000000000, mLo := -78, mHi := 71 },
  { x := 640000000000000000, mLo := -94, mHi := 82 },
  { x := 1280000000000000000, mLo := -94, mHi := 75 },
  { x := 2560000000000000000, mLo := -82, mHi := 86 },
  { x := 5120000000000000000, mLo := -83, mHi := 94 }]

/-- Every row is well formed: lower bound at most upper bound, both inside +-1. -/
def rowOK (r : Row) : Bool :=
  decide (-100 <= r.mLo && r.mLo <= r.mHi && r.mHi <= 100)

theorem table1_rows_ok : table1.all rowOK = true := by decide +kernel

/-- The table has 31 rows; this is the entire analytic data layer of Theorem 2. -/
theorem table1_card : table1.length = 31 := by decide +kernel

/-- The constant 0.94 of Theorem 2 (1.5) is exactly the extreme of this table. -/
def maxAbs : Int := table1.foldl (fun a r => max a (max (-r.mLo) r.mHi)) 0

theorem maxAbs_eq : maxAbs = 94 := by decide +kernel

end CertMVA
