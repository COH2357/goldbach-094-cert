import Lean

namespace MertensPackBench

def repeatPow (v span : Nat) (k : Nat) : Nat := Id.run do
  let mut x := v
  let mut width := span
  for _ in [0:k] do
    x := x + (x <<< width)
    width := width * 2
  return x

def hadamardPacked (word nprec pa pb lo : Nat) : Nat := Id.run do
  let mut x := 0
  let mask := (1 <<< word) - 1
  for l in [0:nprec] do
    let mm := ((pb >>> l) &&& lo) * mask
    x := x + ((pa &&& mm) <<< l)
  return x

end MertensPackBench
