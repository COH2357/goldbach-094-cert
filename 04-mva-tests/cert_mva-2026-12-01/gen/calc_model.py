import math

def N(T):
    """Riemann-von Mangoldt zero count up to height T."""
    return (T / (2 * math.pi)) * math.log(T / (2 * math.pi * math.e))


def req_T(x, c=0.94):
    """Smallest T such that 2 x^2 (log T + 5)/T <= c sqrt(x), rectangular kernel."""
    target = 2 * x * x / (c * math.sqrt(x))          # need T/(log T+5) >= target
    T = target * 70.0
    for _ in range(200):
        T = target * (math.log(T) + 5.0)
    return T


print("x, required_T_rect, N(required_T), buthe_T, N(buthe_T), ratio_T")
for x in [1e10, 1e12, 1e14, 1e16, 1e18, 1e19]:
    Tr = req_T(x)
    Tb = 3.221225472e9
    print("x=%.0e  T_req=%.3e  N(T_req)=%.2e  T_buthe=%.3e  N=%.2e  ratio=%.2e"
          % (x, Tr, N(Tr), Tb, N(Tb), Tr / Tb))

print()
print("tail of rectangular kernel at x=1e19 for various T (target 0.94*sqrt(x)=%.3e)"
      % (0.94 * math.sqrt(1e19)))
for T in [1e9, 1e12, 1e18, 1e24, 1e30]:
    print("  T=%.0e  tail=%.3e  ratio_to_target=%.2e"
          % (T, 2 * 1e38 * (math.log(T) + 5) / T,
             2 * 1e38 * (math.log(T) + 5) / T / (0.94 * math.sqrt(1e19))))

print()
print("x=1e4, T=100: tail =", 2 * 1e8 * (math.log(100) + 5) / 100 + 4e4)
print("x=1e4: 0.94*sqrt(x) =", 0.94 * 100)
print("Bessel-kernel cost model: zeros needed = N(T), sample points per interval")
print("N(3.221e9) =", N(3.221225472e9))
print("Buthe max shard 1.25e10 items, 4 zero-sum terms each -> 5e10 multiply-adds per point")
print("total Buthe: 1200 CPU-hours on 2010 Xeon ~ 1.2e3*3.6e3*2.27e9 = %.2e flops-ish"
      % (1200 * 3600 * 2.27e9))
