#pragma once
#include <cstdint>
#include <cmath>
#include <numbers>
#include <vector>
#include <limits>
#include <algorithm>
#include <array>
#include <bit>

namespace s9w {

// ===== Integer 2D vector =====

struct ivec2 {
    int x{}, y{};

    constexpr ivec2() = default;
    constexpr ivec2(int x, int y) : x(x), y(y) {}

    constexpr int& operator[](int i) noexcept { return i == 0 ? x : y; }
    constexpr const int& operator[](int i) const noexcept { return i == 0 ? x : y; }

    constexpr ivec2 operator+(const ivec2& o) const { return {x+o.x, y+o.y}; }
    constexpr ivec2 operator-(const ivec2& o) const { return {x-o.x, y-o.y}; }
    constexpr ivec2 operator*(const ivec2& o) const { return {x*o.x, y*o.y}; }
    constexpr ivec2 operator/(const ivec2& o) const { return {x/o.x, y/o.y}; }
    constexpr bool operator==(const ivec2&) const = default;
    constexpr bool operator!=(const ivec2&) const = default;
};

// ===== Floating-point 2D vector =====

struct dvec2 {
    double x{}, y{};

    constexpr dvec2() = default;
    // Broadcast: dvec2{0.5} → {0.5, 0.5}
    constexpr explicit dvec2(double v) : x(v), y(v) {}
    constexpr dvec2(double x, double y) : x(x), y(y) {}
    constexpr dvec2(int x, int y) : x(static_cast<double>(x)), y(static_cast<double>(y)) {}
    constexpr explicit dvec2(const ivec2& v) : x(static_cast<double>(v.x)), y(static_cast<double>(v.y)) {}

    constexpr double& operator[](int i) noexcept { return i == 0 ? x : y; }
    constexpr const double& operator[](int i) const noexcept { return i == 0 ? x : y; }

    constexpr dvec2 operator+(const dvec2& o) const { return {x+o.x, y+o.y}; }
    constexpr dvec2 operator-(const dvec2& o) const { return {x-o.x, y-o.y}; }
    constexpr dvec2 operator*(const dvec2& o) const { return {x*o.x, y*o.y}; }
    constexpr dvec2 operator/(const dvec2& o) const { return {x/o.x, y/o.y}; }
    constexpr dvec2 operator*(double s) const { return {x*s, y*s}; }
    constexpr dvec2 operator/(double s) const { return {x/s, y/s}; }
    constexpr dvec2& operator+=(const dvec2& o) { x+=o.x; y+=o.y; return *this; }
    constexpr dvec2& operator-=(const dvec2& o) { x-=o.x; y-=o.y; return *this; }
};

constexpr dvec2 operator*(double s, const dvec2& v) { return {s*v.x, s*v.y}; }

// ===== Color types =====

struct srgb_u {
    uint8_t r{}, g{}, b{};

    constexpr srgb_u() = default;
    constexpr srgb_u(int r, int g, int b)
        : r(static_cast<uint8_t>(r)), g(static_cast<uint8_t>(g)), b(static_cast<uint8_t>(b)) {}
};

// double * srgb_u: scale each channel (used for brush intensity)
inline srgb_u operator*(double s, const srgb_u& c) {
    return {
        static_cast<int>(std::clamp(s * c.r, 0.0, 255.0)),
        static_cast<int>(std::clamp(s * c.g, 0.0, 255.0)),
        static_cast<int>(std::clamp(s * c.b, 0.0, 255.0))
    };
}

struct srgba_u {
    uint8_t r{}, g{}, b{}, a{};

    constexpr srgba_u() = default;
    constexpr srgba_u(int r, int g, int b, int a)
        : r(static_cast<uint8_t>(r)), g(static_cast<uint8_t>(g)),
          b(static_cast<uint8_t>(b)), a(static_cast<uint8_t>(a)) {}
};

struct oklab_d {
    double L{}, a{}, b{};
};

struct hsluv_d {
    double h{}, s{}, l{};
};

// ===== Vector math =====

inline double get_length(const dvec2& v) {
    return std::sqrt(v.x*v.x + v.y*v.y);
}

inline dvec2 get_normalized(const dvec2& v) {
    double len = get_length(v);
    if (len < 1e-10) return dvec2{0.0, 0.0};
    return {v.x/len, v.y/len};
}

inline dvec2 rotate(const dvec2& v, double angle_rad) {
    double c = std::cos(angle_rad);
    double s = std::sin(angle_rad);
    return {c*v.x - s*v.y, s*v.x + c*v.y};
}

inline bool equal(double a, double b, double tol) {
    return std::abs(a - b) <= tol;
}

// ===== Random number generator (PCG32) =====

struct rng_state {
    uint64_t state{};
    uint64_t inc{};

    explicit rng_state(unsigned int seed) : state(0), inc((static_cast<uint64_t>(seed) << 1u) | 1u) {
        next_u32();
        state += seed;
        next_u32();
    }

    int get_int(int min, int max) {
        if (min > max) std::swap(min, max);
        uint32_t range = static_cast<uint32_t>(max - min + 1);
        return min + static_cast<int>(next_u32() % range);
    }

    double get_real(double min, double max) {
        double t = static_cast<double>(next_u32()) / static_cast<double>(0xFFFFFFFFu);
        return min + t * (max - min);
    }

    bool get_flip(double prob) {
        return get_real(0.0, 1.0) < prob;
    }

    template<typename T>
    T& choice(std::vector<T>& vec) {
        return vec[next_u32() % static_cast<uint32_t>(vec.size())];
    }

private:
    uint32_t next_u32() {
        uint64_t old = state;
        state = old * 6364136223846793005ULL + inc;
        uint32_t xorshifted = static_cast<uint32_t>(((old >> 18u) ^ old) >> 27u);
        uint32_t rot = static_cast<uint32_t>(old >> 59u);
        return (xorshifted >> rot) | (xorshifted << ((-rot) & 31u));
    }
};

// ===== Color operations =====

inline srgb_u mix(const srgb_u& a, const srgb_u& b, double t) {
    return {
        static_cast<int>(a.r + t * (static_cast<double>(b.r) - a.r)),
        static_cast<int>(a.g + t * (static_cast<double>(b.g) - a.g)),
        static_cast<int>(a.b + t * (static_cast<double>(b.b) - a.b))
    };
}

// Alpha-composite fg (with alpha) over bg
inline srgb_u blend(const srgb_u& bg, const srgba_u& fg) {
    double alpha = fg.a / 255.0;
    return {
        static_cast<int>(fg.r * alpha + bg.r * (1.0 - alpha) + 0.5),
        static_cast<int>(fg.g * alpha + bg.g * (1.0 - alpha) + 0.5),
        static_cast<int>(fg.b * alpha + bg.b * (1.0 - alpha) + 0.5)
    };
}

// ===== Color space conversion internals =====

namespace detail {

// sRGB gamma
inline double srgb_byte_to_linear(int c) {
    double v = c / 255.0;
    return v <= 0.04045 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4);
}

inline uint8_t linear_to_srgb_byte(double c) {
    c = std::clamp(c, 0.0, 1.0);
    double s = c <= 0.0031308 ? 12.92 * c : 1.055 * std::pow(c, 1.0 / 2.4) - 0.055;
    return static_cast<uint8_t>(static_cast<int>(std::round(std::clamp(s * 255.0, 0.0, 255.0))));
}

// ---- OKLab (Björn Ottosson) ----

inline oklab_d srgb_to_oklab(const srgb_u& c) {
    double r = srgb_byte_to_linear(c.r);
    double g = srgb_byte_to_linear(c.g);
    double b = srgb_byte_to_linear(c.b);

    double l = 0.4122214708*r + 0.5363325363*g + 0.0514459929*b;
    double m = 0.2119034982*r + 0.6806995451*g + 0.1073969566*b;
    double s = 0.0883024619*r + 0.2817188376*g + 0.6299787005*b;

    double l_ = std::cbrt(l), m_ = std::cbrt(m), s_ = std::cbrt(s);

    return {
        0.2104542553*l_ + 0.7936177850*m_ - 0.0040720468*s_,
        1.9779984951*l_ - 2.4285922050*m_ + 0.4505937099*s_,
        0.0259040371*l_ + 0.7827717662*m_ - 0.8086757660*s_
    };
}

inline srgb_u oklab_to_srgb(const oklab_d& lab) {
    double l_ = lab.L + 0.3963377774*lab.a + 0.2158037573*lab.b;
    double m_ = lab.L - 0.1055613458*lab.a - 0.0638541728*lab.b;
    double s_ = lab.L - 0.0894841775*lab.a - 1.2914855480*lab.b;

    double l = l_*l_*l_, m = m_*m_*m_, s = s_*s_*s_;

    double r =  4.0767416621*l - 3.3077115913*m + 0.2309699292*s;
    double g = -1.2684380046*l + 2.6097574011*m - 0.3413193965*s;
    double b = -0.0041960863*l - 0.7034186147*m + 1.7076147010*s;

    return { linear_to_srgb_byte(r), linear_to_srgb_byte(g), linear_to_srgb_byte(b) };
}

// ---- HSLuv (hsluv.org reference algorithm) ----

// XYZ ↔ linear sRGB matrices (D65 illuminant)
static constexpr double M[3][3] = {
    { 3.240969941904521,  -1.5373831775700939, -0.4986107602930034  },
    {-0.9692436362808796,  1.8759675015077202,  0.041555057407175612 },
    { 0.055630079696993609, -0.20397695888897654, 1.0569715142428786 }
};
static constexpr double Minv[3][3] = {
    { 0.41239079926595948, 0.35758433938387796, 0.18048078840183429  },
    { 0.21263900587151027, 0.71516867876775593, 0.072192315360733715 },
    { 0.019330818715591851, 0.11919477979462598, 0.95053215224966058 }
};

static constexpr double kappa   = 903.2962962962963;
static constexpr double epsilon = 0.0088564516790356;
static constexpr double ref_u   = 0.19783000664283678;
static constexpr double ref_v   = 0.46831999493879100;

inline std::array<double, 3> srgb_to_xyz(const srgb_u& c) {
    double r = srgb_byte_to_linear(c.r);
    double g = srgb_byte_to_linear(c.g);
    double b = srgb_byte_to_linear(c.b);
    return {
        Minv[0][0]*r + Minv[0][1]*g + Minv[0][2]*b,
        Minv[1][0]*r + Minv[1][1]*g + Minv[1][2]*b,
        Minv[2][0]*r + Minv[2][1]*g + Minv[2][2]*b
    };
}

inline srgb_u xyz_to_srgb(double X, double Y, double Z) {
    double r = M[0][0]*X + M[0][1]*Y + M[0][2]*Z;
    double g = M[1][0]*X + M[1][1]*Y + M[1][2]*Z;
    double b = M[2][0]*X + M[2][1]*Y + M[2][2]*Z;
    return { linear_to_srgb_byte(r), linear_to_srgb_byte(g), linear_to_srgb_byte(b) };
}

struct luv_t { double L, u, v; };
struct lch_t { double L, C, H; };

inline luv_t xyz_to_luv(double X, double Y, double Z) {
    if (Y == 0.0) return {0.0, 0.0, 0.0};
    double denom = X + 15.0*Y + 3.0*Z;
    double u = (denom == 0.0) ? 0.0 : 4.0*X / denom;
    double v = (denom == 0.0) ? 0.0 : 9.0*Y / denom;
    double L = Y <= epsilon ? kappa * Y : 116.0 * std::cbrt(Y) - 16.0;
    return {L, 13.0*L*(u - ref_u), 13.0*L*(v - ref_v)};
}

inline std::array<double, 3> luv_to_xyz(const luv_t& luv) {
    if (luv.L == 0.0) return {0.0, 0.0, 0.0};
    double Y = luv.L <= 8.0 ? luv.L / kappa : std::pow((luv.L + 16.0) / 116.0, 3.0);
    double u_hat = luv.u / (13.0 * luv.L) + ref_u;
    double v_hat = luv.v / (13.0 * luv.L) + ref_v;
    double X = Y * 9.0 * u_hat / (4.0 * v_hat);
    double Z = Y * (12.0 - 3.0*u_hat - 20.0*v_hat) / (4.0 * v_hat);
    return {X, Y, Z};
}

inline lch_t luv_to_lch(const luv_t& luv) {
    double C = std::sqrt(luv.u*luv.u + luv.v*luv.v);
    double H = std::atan2(luv.v, luv.u) * 180.0 / std::numbers::pi_v<double>;
    if (H < 0.0) H += 360.0;
    return {luv.L, C, H};
}

// HSLuv chroma bounds for a given L
struct bound_t { double a, b; };

inline std::array<bound_t, 6> get_bounds(double L) {
    std::array<bound_t, 6> bounds{};
    double sub1 = std::pow(L + 16.0, 3.0) / 1560896.0;
    double sub2 = sub1 > epsilon ? sub1 : L / kappa;
    for (int c = 0; c < 3; ++c) {
        double m1 = M[c][0], m2 = M[c][1], m3 = M[c][2];
        for (int t = 0; t < 2; ++t) {
            double top1   = (284517.0*m1 - 94839.0*m3) * sub2;
            double top2   = (838422.0*m3 + 769860.0*m2 + 731718.0*m1) * L * sub2 - 769860.0*t*L;
            double bottom = (632260.0*m3 - 126452.0*m2) * sub2 + 126452.0*t;
            bounds[c*2+t] = {top1 / bottom, top2 / bottom};
        }
    }
    return bounds;
}

inline double max_chroma_for_LH(double L, double H) {
    double h_rad = H * std::numbers::pi_v<double> / 180.0;
    auto bounds = get_bounds(L);
    double min_len = std::numeric_limits<double>::infinity();
    for (const auto& bnd : bounds) {
        double denom = std::sin(h_rad) - bnd.a * std::cos(h_rad);
        if (std::abs(denom) < 1e-10) continue;
        double len = bnd.b / denom;
        if (len > 0.0) min_len = std::min(min_len, len);
    }
    return min_len;
}

inline srgb_u hsluv_to_srgb(const hsluv_d& col) {
    if (col.l > 99.9999999) return {255, 255, 255};
    if (col.l < 0.0000001)  return {0, 0, 0};
    double C = max_chroma_for_LH(col.l, col.h) * col.s / 100.0;
    double h_rad = col.h * std::numbers::pi_v<double> / 180.0;
    luv_t luv{col.l, C * std::cos(h_rad), C * std::sin(h_rad)};
    auto [X, Y, Z] = luv_to_xyz(luv);
    return xyz_to_srgb(X, Y, Z);
}

inline hsluv_d srgb_to_hsluv(const srgb_u& c) {
    auto [X, Y, Z] = srgb_to_xyz(c);
    auto luv = xyz_to_luv(X, Y, Z);
    auto lch = luv_to_lch(luv);
    if (lch.L > 99.9999999) return {lch.H, 0.0, 100.0};
    if (lch.L < 0.0000001)  return {lch.H, 0.0, 0.0};
    double max_C = max_chroma_for_LH(lch.L, lch.H);
    double S = (max_C == 0.0) ? 0.0 : lch.C / max_C * 100.0;
    return {lch.H, S, lch.L};
}

} // namespace detail

// ===== Color conversion dispatch =====

template<typename To, typename From>
To convert_color(const From& from);

template<> inline oklab_d convert_color<oklab_d, srgb_u>(const srgb_u& c)   { return detail::srgb_to_oklab(c); }
template<> inline srgb_u  convert_color<srgb_u,  oklab_d>(const oklab_d& c) { return detail::oklab_to_srgb(c); }
template<> inline srgb_u  convert_color<srgb_u,  hsluv_d>(const hsluv_d& c) { return detail::hsluv_to_srgb(c); }
template<> inline hsluv_d convert_color<hsluv_d, srgb_u>(const srgb_u& c)   { return detail::srgb_to_hsluv(c); }

} // namespace s9w
