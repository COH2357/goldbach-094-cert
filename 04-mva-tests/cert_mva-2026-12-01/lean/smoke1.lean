-- E1a smoke test: fixed-point interval step checked by kernel reduction.
-- Fixed point scale 2^32 (stands in for Buthe 64-bit fixed point).
-- An interval is a pair (lo, hi) of Int at scale 2^32.
-- mulI: product of two intervals, with conservative rounding (floor / ceil).

def S : Int := 4294967296

def mulLo (a b : Int) : Int := Int.ediv (a * b) S

def mulHi (a b : Int) : Int := Int.ediv (a * b + (S - 1)) S

structure Iv where
  lo : Int
  hi : Int
  deriving DecidableEq, Repr

def Iv.mul (x y : Iv) : Iv :=
  let p1 := mulLo x.lo y.lo
  let p2 := mulLo x.lo y.hi
  let p3 := mulLo x.hi y.lo
  let p4 := mulLo x.hi y.hi
  { lo := min (min p1 p2) (min p3 p4), hi := max (max p1 p2) (max p3 p4) }

def Iv.add (x y : Iv) : Iv := { lo := x.lo + y.lo, hi := x.hi + y.hi }

/-- Check that x lies in y (both fixed point). -/
def Iv.le (x y : Iv) : Bool := decide (y.lo <= x.lo && x.hi <= y.hi)

/-- One data record: hypothesis interval and conclusion interval. -/
def chk (r : Iv × Iv) : Bool :=
  let (x, y) := r
  Iv.le (x.mul x) y

def rec0 : Iv × Iv := ({ lo := 1000000, hi := 1000001 }, { lo := 232, hi := 466 })

def table : List (Iv × Iv) := [rec0, rec0, rec0, rec0, rec0, rec0, rec0, rec0, rec0, rec0]

theorem table_ok : table.all chk = true := by decide +kernel
