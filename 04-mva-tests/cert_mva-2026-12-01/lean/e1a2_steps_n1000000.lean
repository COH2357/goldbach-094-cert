-- E1a-bis: pure kernel reduction throughput, generated.
-- s n folds n steps of one Nat add, one Nat mul, one Nat mod, one Nat add.

def s (n : Nat) : Nat := (List.range n).foldl (fun acc b => acc + b * b % 7) 0

theorem steps_1000000 : s 1000000 = 1999998 := by decide +kernel
