import os, sys, random

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.abspath(os.path.join(HERE, '..', 'lean'))
os.makedirs(OUT, exist_ok=True)


def w(name, text):
    p = os.path.join(OUT, name)
    with open(p, 'w', encoding='utf-8', newline='\n') as f:
        f.write(text)
    print('wrote %-24s %8d bytes' % (name, os.path.getsize(p)))


# ---------------- E1a-bis : pure kernel step throughput ----------------
STEP_HDR = """-- E1a-bis: pure kernel reduction throughput, generated.
-- s n folds n steps of one Nat add, one Nat mul, one Nat mod, one Nat add.

def s (n : Nat) : Nat := (List.range n).foldl (fun acc b => acc + b * b % 7) 0
"""


def gen_steps(n):
    acc = 0
    for b in range(n):
        acc = acc + (b * b) % 7
    return STEP_HDR + "\ntheorem steps_%d : s %d = %d := by decide +kernel\n" % (n, n, acc)


# ---------------- E3 : per-row tactic assertions on rationals ----------------
ROW_HDR = """-- E3: n independent rational interval assertions, one tactic call each.
-- Each row states lo <= value <= hi for a rational at 64-bit scale.
import Mathlib
"""


def gen_rows(n, seed=7):
    random.seed(seed)
    rows = []
    for i in range(n):
        a = random.randrange(2**40, 2**63)
        b = a + random.randrange(1, 2**20)
        # check (a/b) <= ((a+b)/2)/b  i.e. a*b <= ((a+b)/2)*b  -- exact rational claim
        rows.append("example : (%d : \u211a) / %d \u2264 (%d : \u211a) / %d := by norm_num"
                    % (a, b, (a + b) // 2 + 1, b))
    return ROW_HDR + "\n" + "\n".join(rows) + "\n"


# ---------------- E3 : Buthe Table 1 as a kernel-checked data table ----------------
TABLE1 = [
    (10**10, -77, 85), (2*10**10, -75, 64), (4*10**10, -73, 80), (8*10**10, -80, 86),
    (16*10**10, -88, 68), (32*10**10, -88, 78), (64*10**10, -66, 74),
    (10**12, -80, 81), (2*10**12, -79, 76), (4*10**12, -73, 73), (8*10**12, -80, 76),
    (16*10**12, -80, 68), (32*10**12, -67, 93), (64*10**12, -78, 77),
    (10**14, -79, 72), (2*10**14, -60, 76), (4*10**14, -65, 73), (8*10**14, -81, 88),
    (16*10**14, -66, 86), (32*10**14, -74, 86), (64*10**14, -73, 66),
    (10**16, -88, 74), (2*10**16, -87, 70), (4*10**16, -65, 73), (8*10**16, -82, 77),
    (16*10**16, -71, 92), (32*10**16, -78, 71), (64*10**16, -94, 82),
    (128*10**16, -94, 75), (256*10**16, -82, 86), (512*10**16, -83, 94),
]

TABLE1_SRC = """-- E3b: Buthe (2018) Table 1 -- the whole numerical data layer of the 0.94 wall --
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
%s]

/-- Every row is well formed: lower bound at most upper bound, both inside +-1. -/
def rowOK (r : Row) : Bool :=
  decide (-100 <= r.mLo && r.mLo <= r.mHi && r.mHi <= 100)

theorem table1_rows_ok : table1.all rowOK = true := by decide +kernel

/-- The table has %d rows; this is the entire analytic data layer of Theorem 2. -/
theorem table1_card : table1.length = %d := by decide +kernel

/-- The constant 0.94 of Theorem 2 (1.5) is exactly the extreme of this table. -/
def maxAbs : Int := table1.foldl (fun a r => max a (max (-r.mLo) r.mHi)) 0

theorem maxAbs_eq : maxAbs = 94 := by decide +kernel

end CertMVA
"""


def gen_table1():
    rows = ",\n".join(
        "  { x := %d, mLo := %d, mHi := %d }" % (x, lo, hi) for (x, lo, hi) in TABLE1)
    return TABLE1_SRC % (rows, len(TABLE1), len(TABLE1))


if __name__ == '__main__':
    what = sys.argv[1]
    if what == 'steps':
        for n in [int(a) for a in sys.argv[2:]]:
            w('e1a2_steps_n%d.lean' % n, gen_steps(n))
    elif what == 'rows':
        for n in [int(a) for a in sys.argv[2:]]:
            w('e3_rows_n%d.lean' % n, gen_rows(n))
    elif what == 'table1':
        w('e3b_table1.lean', gen_table1())
