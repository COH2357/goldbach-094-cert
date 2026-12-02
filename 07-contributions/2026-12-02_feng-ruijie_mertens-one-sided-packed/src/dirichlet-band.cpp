#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <complex>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string_view>
#include <vector>

struct MpzRaw { int allocated, used; void* limbs; };
extern "C" {
void __gmpz_init(MpzRaw*);
void __gmpz_clear(MpzRaw*);
void __gmpz_set_ui(MpzRaw*, unsigned long);
void __gmpz_add(MpzRaw*, const MpzRaw*, const MpzRaw*);
void __gmpz_sub(MpzRaw*, const MpzRaw*, const MpzRaw*);
void __gmpz_mul(MpzRaw*, const MpzRaw*, const MpzRaw*);
void __gmpz_mul_2exp(MpzRaw*, const MpzRaw*, unsigned long);
void __gmpz_import(MpzRaw*, size_t, int, size_t, int, size_t, const void*);
void* __gmpz_export(void*, size_t*, int, size_t, int, size_t, const MpzRaw*);
size_t __gmpz_sizeinbase(const MpzRaw*, int);
}

namespace {
using C = std::complex<long double>;
using I = __int128_t;
using U = __uint128_t;
using Clock = std::chrono::steady_clock;
constexpr unsigned bytesPerField = 13;
constexpr unsigned fieldBits = bytesPerField * 8;
constexpr I bias = I{1} << (fieldBits - 1);
constexpr std::int64_t scale = 1LL << 40;
constexpr int ticksPerUnit = 16;
constexpr unsigned frequencyNodes = 32;
constexpr unsigned timeNodes = 18;
const long double pi = std::acos(-1.0L);

struct Mpz {
  MpzRaw z{};
  Mpz() { __gmpz_init(&z); }
  ~Mpz() { __gmpz_clear(&z); }
  Mpz(const Mpz&) = delete;
  Mpz& operator=(const Mpz&) = delete;
};

struct Fixed { I re, im; };

long double elapsed(Clock::time_point start) {
  return std::chrono::duration<long double>(Clock::now() - start).count();
}

C phase(long double angle) {
  return {std::cos(angle), std::sin(angle)};
}

Fixed fixed(C value) {
  return {std::llround(value.real() * scale), std::llround(value.imag() * scale)};
}

void encode(unsigned char* field, I value) {
  U digit = static_cast<U>(value);
  for (unsigned b = 0; b < bytesPerField; ++b) {
    field[b] = digit;
    digit >>= 8;
  }
}

I decode(const unsigned char* field) {
  U digit = 0;
  for (unsigned b = bytesPerField; b != 0; --b) digit = (digit << 8) | field[b - 1];
  return static_cast<I>(digit);
}

template<class Coefficient>
void pack(Mpz& out, std::size_t count, Coefficient coefficient) {
  std::vector<unsigned char> fields(count * bytesPerField);
  int carry = 0;
  for (std::size_t j = 0; j < count; ++j) {
    const I digit = coefficient(j) + carry;
    if (digit <= -bias || digit >= bias) throw std::runtime_error("oversized input field");
    encode(fields.data() + bytesPerField * j, digit);
    carry = digit < 0 ? -1 : 0;
  }
  __gmpz_import(&out.z, fields.size(), -1, 1, -1, 0, fields.data());
  if (carry < 0) {
    Mpz base;
    __gmpz_set_ui(&base.z, 1);
    __gmpz_mul_2exp(&base.z, &base.z, fieldBits * count);
    __gmpz_sub(&out.z, &out.z, &base.z);
  }
}

std::vector<unsigned char> guardAndExport(Mpz& value, std::size_t count) {
  std::vector<unsigned char> guard(count * bytesPerField);
  for (std::size_t j = 0; j < count; ++j) encode(guard.data() + bytesPerField * j, bias);
  Mpz adjustment;
  __gmpz_import(&adjustment.z, guard.size(), -1, 1, -1, 0, guard.data());
  __gmpz_add(&value.z, &value.z, &adjustment.z);
  if (value.z.used < 0 || __gmpz_sizeinbase(&value.z, 2) > fieldBits * count)
    throw std::runtime_error("oversized output packet");
  std::vector<unsigned char> result(guard.size());
  std::size_t written;
  __gmpz_export(result.data(), &written, -1, 1, -1, 0, &value.z);
  return result;
}

// The product has three exact signed multiplications. The absolute-sum check
// proves the per-coefficient ranges needed for balanced recovery.
std::vector<C> convolution(const std::vector<Fixed>& a, const std::vector<Fixed>& b,
                           std::size_t start, std::size_t count) {
  I mass = 0;
  I bMax = 0;
  auto abs = [](I x) { return x < 0 ? -x : x; };
  for (auto z : a) mass += abs(z.re) + abs(z.im);
  for (auto z : b) bMax = std::max(bMax, std::max(abs(z.re), abs(z.im)));
  if (mass != 0 && bMax > (bias - 1)/mass) throw std::runtime_error("unguarded product");

  Mpz ar, ai, as, br, bi, bs, pr, pi, ps;
  pack(ar, a.size(), [&](auto j) { return a[j].re; });
  pack(ai, a.size(), [&](auto j) { return a[j].im; });
  pack(br, b.size(), [&](auto j) { return b[j].re; });
  pack(bi, b.size(), [&](auto j) { return b[j].im; });
  __gmpz_add(&as.z, &ar.z, &ai.z);
  __gmpz_add(&bs.z, &br.z, &bi.z);
  __gmpz_mul(&pr.z, &ar.z, &br.z);
  __gmpz_mul(&pi.z, &ai.z, &bi.z);
  __gmpz_mul(&ps.z, &as.z, &bs.z);
  __gmpz_sub(&ps.z, &ps.z, &pr.z);
  __gmpz_sub(&ps.z, &ps.z, &pi.z);
  __gmpz_sub(&pr.z, &pr.z, &pi.z);

  const auto size = a.size() + b.size() - 1;
  if (start + count > size) throw std::runtime_error("output outside convolution");
  const auto real = guardAndExport(pr, size);
  const auto imag = guardAndExport(ps, size);
  const long double div = static_cast<long double>(scale) * scale;
  std::vector<C> result(count);
  for (std::size_t j = 0; j < count; ++j) {
    const auto offset = (start + j) * bytesPerField;
    result[j] = {static_cast<long double>(decode(real.data() + offset) - bias) / div,
                 static_cast<long double>(decode(imag.data() + offset) - bias) / div};
  }
  return result;
}

template<unsigned N>
std::array<long double, N> stencil(long double r) {
  constexpr int left = 1 - static_cast<int>(N / 2);
  static const auto inverseDenominators = [] {
    std::array<long double, N> values{};
    for (unsigned i = 0; i < N; ++i) {
      long double d = 1;
      for (unsigned j = 0; j < N; ++j) {
        if (j != i) d *= static_cast<int>(i) - static_cast<int>(j);
      }
      values[i] = 1 / d;
    }
    return values;
  }();
  std::array<long double, N> factors{}, weights{};
  long double product = 1;
  for (unsigned i = 0; i < N; ++i) {
    factors[i] = r - (left + static_cast<int>(i));
    if (factors[i] == 0) {
      weights[i] = 1;
      return weights;
    }
    product *= factors[i];
  }
  for (unsigned i = 0; i < N; ++i) weights[i] = product / factors[i] * inverseDenominators[i];
  return weights;
}

struct DirichletBand {
  std::vector<long double> logs;
  std::vector<long double> amplitudes;
  std::int64_t tickStart = 0;
  std::int64_t frequencyCount = 0;
  std::vector<C> grid;

  C direct(long double t) const {
    C out{};
    for (std::size_t j = 0; j < logs.size(); ++j) out += amplitudes[j] * phase(-t * logs[j]);
    return out;
  }

  C evaluate(long double t) const {
    const long double coordinate = t * ticksPerUnit;
    const auto tick = static_cast<std::int64_t>(std::floor(coordinate));
    const auto weights = stencil<timeNodes>(coordinate - tick);
    C value{};
    for (unsigned i = 0; i < timeNodes; ++i) {
      const auto sample = tick - tickStart + 1 - timeNodes/2 + i;
      value += weights[i] * grid.at(sample);
    }
    return value;
  }
};

long double bandBoundary(unsigned nu) { return 2 * pi * nu * nu; }

DirichletBand makeBand(unsigned nu) {
  const auto lower = bandBoundary(nu);
  const auto upper = bandBoundary(nu + 1);
  const auto leftTick = static_cast<std::int64_t>(std::floor(lower * ticksPerUnit)) - timeNodes / 2;
  const auto rightTick = static_cast<std::int64_t>(std::ceil(upper * ticksPerUnit)) + timeNodes / 2;
  const auto count = rightTick - leftTick + 1;
  const auto half = count / 2;
  const auto length = 4 * count;
  const long double anchor = static_cast<long double>(leftTick + half) / ticksPerUnit;
  const long double angleStep = 2 * pi / length;
  const int kMin = 1 - frequencyNodes / 2;
  const int kMax = static_cast<int>(std::floor(std::log(static_cast<long double>(nu)) /
    (ticksPerUnit * angleStep))) + frequencyNodes / 2;
  DirichletBand result;
  result.tickStart = leftTick;
  std::vector<C> dense(kMax - kMin + 1);
  for (unsigned j = 1; j <= nu; ++j) {
    const auto log = std::log(static_cast<long double>(j));
    const auto amplitude = 1 / std::sqrt(static_cast<long double>(j));
    result.logs.push_back(log);
    result.amplitudes.push_back(amplitude);
    const C a = amplitude * phase(-anchor * log);
    const long double frequency = log / (ticksPerUnit * angleStep);
    const int k = std::floor(frequency);
    const auto weights = stencil<frequencyNodes>(frequency - k);
    for (unsigned i = 0; i < frequencyNodes; ++i) dense.at(k + i) += a * weights[i];
  }

  auto chirp = [length, angleStep](std::int64_t j) {
    return phase(angleStep / 2 * (j * j % (2 * length)));
  };
  const auto freqCount = static_cast<std::int64_t>(dense.size());
  result.frequencyCount = freqCount;
  std::vector<Fixed> a(freqCount), b(freqCount + count - 1);
  for (std::int64_t j = 0; j < freqCount; ++j) {
    const auto shift = (half * j) % length;
    a[j] = fixed(dense[j] * phase(angleStep * shift) * std::conj(chirp(j)));
  }
  for (std::int64_t j = 0; j < static_cast<std::int64_t>(b.size()); ++j)
    b[j] = fixed(chirp(j - (freqCount - 1)));
  result.grid = convolution(a, b, freqCount - 1, count);
  for (std::int64_t j = 0; j < count; ++j)
    result.grid[j] *= std::conj(chirp(j)) * phase(-angleStep * (j - half) * kMin);
  return result;
}

std::uint32_t readRadius(std::istream& input) {
  unsigned char bytes[4];
  if (!input.read(reinterpret_cast<char*>(bytes), sizeof bytes)) throw std::runtime_error("missing radius");
  return std::uint32_t(bytes[0]) | (std::uint32_t(bytes[1]) << 8) |
    (std::uint32_t(bytes[2]) << 16) | (std::uint32_t(bytes[3]) << 24);
}

int measureAdaptiveBands(const char* ordinates, const char* widths) {
  const auto start = Clock::now();
  std::ifstream file(ordinates), radii(widths, std::ios::binary);
  if (!file || !radii) throw std::runtime_error("cannot open adaptive data");
  constexpr std::size_t rows = 2001050;
  DirichletBand band;
  unsigned cutoff = 0, bands = 0;
  std::size_t endpoints = 0, samples = 0, gridSamples = 0;
  long double bandTime = 0, sampledError = 0, last = 0;
  C checksum{};
  for (std::size_t i = 0; i < rows; ++i) {
    long double center;
    if (!(file >> center)) throw std::runtime_error("missing center");
    const long double radius = readRadius(radii) / 1e9L;
    if (radius <= 0 || center-radius <= last || center+radius > 1132490)
      throw std::runtime_error("invalid adaptive interval");
    last = center + radius;
    if (center < 2500) continue;
    for (long double t : {center-radius, center+radius}) {
      const auto nu = static_cast<unsigned>(std::sqrt(t/(2*pi)));
      if (nu != cutoff) {
        const auto t0 = Clock::now();
        band = makeBand(nu);
        bandTime += elapsed(t0);
        cutoff = nu;
        gridSamples += band.grid.size();
        ++bands;
      }
      const C value = band.evaluate(t);
      checksum += value;
      if (endpoints % 8191 == 0) {
        ++samples;
        sampledError = std::max(sampledError, std::abs(value - band.direct(t)));
      }
      ++endpoints;
    }
  }
  if (radii.peek() != std::char_traits<char>::eof()) throw std::runtime_error("unexpected extra radius data");
  std::cout << std::setprecision(12) << "rows=" << rows << " endpoints=" << endpoints
    << " bands=" << bands << " grid_samples=" << gridSamples << " generation_s=" << bandTime
    << " reference_tests=" << samples << " sampled_error=" << sampledError
    << " checksum=" << checksum << " total_s=" << elapsed(start) << '\n';
  return sampledError > 1e-7L ? 1 : 0;
}
} // namespace

int main(int argc, char** argv) try {
  if (argc == 4 && std::string_view(argv[1]) == "--adaptive")
    return measureAdaptiveBands(argv[2], argv[3]);
  if (argc != 4) throw std::runtime_error("usage: MertensBulkBand <ordinates> <RS cutoff> <half-width> or --adaptive <ordinates> <radii>");
  const auto nu = std::stoul(argv[2]);
  if (nu == 0 || nu > 425) throw std::runtime_error("RS cutoff outside 1–425");
  const long double lower = bandBoundary(nu);
  const long double upper = bandBoundary(nu+1);
  const long double radius = std::stold(argv[3]);
  if (!(0 < radius && radius <= 0.0001L)) throw std::runtime_error("invalid bracket half-width");
  const auto start = Clock::now();
  const auto band = makeBand(nu);
  const auto built = Clock::now();
  const auto generationTime = std::chrono::duration<long double>(built - start).count();
  std::cout << "grid=" << band.grid.size() << " frequencies=" << band.frequencyCount
    << " DFT_length=" << 4*band.grid.size() << '\n';

  long double meshError = 0;
  long double rootError = 0;
  std::size_t meshTests = 0;
  std::size_t rootTests = 0;
  for (std::size_t j = 0; j < band.grid.size(); j += 97) {
    const long double t = (band.tickStart + static_cast<std::int64_t>(j)) /
      static_cast<long double>(ticksPerUnit);
    meshError = std::max(meshError, std::abs(band.grid[j] - band.direct(t)));
    ++meshTests;
  }
  std::ifstream file(argv[1]);
  if (!file) throw std::runtime_error("cannot open ordinate file");
  for (long double t; file >> t && t < upper; ) {
    if (t <= lower) continue;
    for (auto endpoint : {t - radius, t + radius}) {
      rootError = std::max(rootError, std::abs(band.evaluate(endpoint) - band.direct(endpoint)));
      ++rootTests;
    }
  }
  if (rootTests == 0) throw std::runtime_error("no real roots in this band");
  std::cout << std::setprecision(12) << "cutoff=" << nu << " lower=" << lower << " upper=" << upper
    << " generation_s=" << generationTime << " mesh_tests=" << meshTests << " mesh_error=" << meshError
    << " endpoint_tests=" << rootTests << " endpoint_error=" << rootError << " total_s=" << elapsed(start) << '\n';
  return (meshError > 1e-7L || rootError > 1e-7L) ? 1 : 0;
} catch (const std::exception& e) {
  std::cerr << e.what() << '\n';
  return 1;
}
