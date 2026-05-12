#pragma once

#include "../oof.h"
#include "../third_party/s9w.h"

#include <cmath>
#include <string>
#include <vector>
#include <optional>
#include <chrono>

#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>
#include <cstdio>


// macOS Terminal always supports ANSI/VT sequences — no setup needed.
inline auto enable_vt_mode() -> void {}


// Convert wchar_t (UTF-32 on macOS) to UTF-8, then write to stdout.
inline auto fast_print(const std::wstring& ws) -> void {
    std::string utf8;
    utf8.reserve(ws.size() * 3);
    for (wchar_t wc : ws) {
        auto cp = static_cast<uint32_t>(wc);
        if (cp < 0x80u) {
            utf8 += static_cast<char>(cp);
        } else if (cp < 0x800u) {
            utf8 += static_cast<char>(0xC0u | (cp >> 6));
            utf8 += static_cast<char>(0x80u | (cp & 0x3Fu));
        } else if (cp < 0x10000u) {
            utf8 += static_cast<char>(0xE0u | (cp >> 12));
            utf8 += static_cast<char>(0x80u | ((cp >> 6) & 0x3Fu));
            utf8 += static_cast<char>(0x80u | (cp & 0x3Fu));
        } else {
            utf8 += static_cast<char>(0xF0u | (cp >> 18));
            utf8 += static_cast<char>(0x80u | ((cp >> 12) & 0x3Fu));
            utf8 += static_cast<char>(0x80u | ((cp >> 6) & 0x3Fu));
            utf8 += static_cast<char>(0x80u | (cp & 0x3Fu));
        }
    }
    write(STDOUT_FILENO, utf8.data(), utf8.size());
}

inline auto fast_print(const std::string& s) -> void {
    write(STDOUT_FILENO, s.data(), s.size());
}


// Returns terminal width and height in cells.
inline auto get_screen_cell_dimensions() -> s9w::ivec2 {
    struct winsize ws{};
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == 0 && ws.ws_col > 0 && ws.ws_row > 0)
        return {ws.ws_col, ws.ws_row};
    return {80, 24};  // safe fallback
}


// Returns cursor position (0-based column, row). Uses ANSI DSR query.
// Temporarily sets raw/non-canonical mode to read the response.
inline auto get_cursor_pos_xy() -> s9w::ivec2 {
    struct termios old{}, raw{};
    tcgetattr(STDIN_FILENO, &old);
    raw = old;
    raw.c_lflag &= ~static_cast<tcflag_t>(ICANON | ECHO);
    raw.c_cc[VMIN] = 1;
    raw.c_cc[VTIME] = 1;
    tcsetattr(STDIN_FILENO, TCSANOW, &raw);

    write(STDOUT_FILENO, "\033[6n", 4);

    char buf[32]{};
    int pos = 0;
    char c = 0;
    while (pos < 31) {
        if (read(STDIN_FILENO, &c, 1) != 1) break;
        buf[pos++] = c;
        if (c == 'R') break;
    }

    tcsetattr(STDIN_FILENO, TCSANOW, &old);

    int row = 0, col = 0;
    sscanf(buf, "\033[%d;%dR", &row, &col);
    return {col - 1, row - 1};
}


// Returns approximate font cell size in pixels using terminal pixel dimensions.
// Falls back to common defaults if the terminal doesn't report pixel size.
inline auto get_font_width_height() -> s9w::ivec2 {
    struct winsize ws{};
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == 0
        && ws.ws_col > 0 && ws.ws_row > 0
        && ws.ws_xpixel > 0 && ws.ws_ypixel > 0) {
        return {
            static_cast<int>(ws.ws_xpixel / ws.ws_col),
            static_cast<int>(ws.ws_ypixel / ws.ws_row)
        };
    }
    return {8, 16};
}


// Set terminal window title via OSC escape sequence.
inline auto set_window_title(const std::string& title) -> void {
    std::string seq = "\033]0;" + title + "\007";
    write(STDOUT_FILENO, seq.data(), seq.size());
}


// ===== Utilities (unchanged from original) =====

template<typename return_type = int>
auto get_int(const double in) -> return_type {
    return static_cast<return_type>(std::round(in));
}

template<class T>
void append_moved(std::vector<T>& dst, std::vector<T>&& src) {
    if (dst.empty())
        dst = std::move(src);
    else {
        dst.reserve(dst.size() + src.size());
        std::move(std::begin(src), std::end(src), std::back_inserter(dst));
        src.clear();
    }
}

template<typename T, typename pred_type>
auto remove_from_vector(std::vector<T>& container, const pred_type& pred) -> void {
    container.erase(
        std::remove_if(container.begin(), container.end(), pred),
        container.end()
    );
}

inline auto get_random_color(s9w::rng_state& rng) -> oof::color {
    return oof::color{
        rng.get_int(0, 255),
        rng.get_int(0, 255),
        rng.get_int(0, 255)
    };
}


// Partitions a [min, max] double range into labelled zones.
struct ranger {
    std::vector<double> m_borders;

    template<typename... border_types>
    explicit ranger(const border_types&... borders) {
        static_assert((std::same_as<border_types, double> && ...), "All borders must be double");
        static_assert(sizeof...(borders) >= 2, "Needs at least two borders");
        ((m_borders.emplace_back(borders)), ...);
        for (int i = 1; i < static_cast<int>(m_borders.size()); ++i) {
            if (!(m_borders[i-1] < m_borders[i]))
                std::terminate();
        }
    }

    auto is_in(double value) const -> bool {
        return !(value < m_borders.front() || value > m_borders.back());
    }

    auto get_zone(double value) const -> std::optional<size_t> {
        if (!is_in(value)) return std::nullopt;
        return get_zone_direct(value);
    }

    auto get_progress(double value) const -> std::optional<double> {
        if (!is_in(value)) return std::nullopt;
        double zmin = get_zone_min(value), zmax = get_zone_max(value);
        return (value - zmin) / (zmax - zmin);
    }

private:
    auto get_zone_min(double value) const -> double { return m_borders[get_zone_direct(value)]; }
    auto get_zone_max(double value) const -> double {
        if (value == m_borders.back()) return m_borders.back();
        return m_borders[get_zone_direct(value) + 1];
    }
    auto get_zone_direct(double value) const -> size_t {
        if (value == m_borders.back()) return m_borders.size() - 2;
        for (size_t i = 0; i < m_borders.size(); ++i)
            if (value < m_borders[i]) return i - 1;
        std::terminate();
    }
};


struct timer {
private:
    std::chrono::high_resolution_clock::time_point m_start_time;
    std::chrono::high_resolution_clock::time_point m_last_tick_time;
    std::chrono::high_resolution_clock::time_point m_last_fps_time;
    int m_fps_frame_count = 0;
    std::string m_description;

public:
    explicit timer(std::string description)
        : m_start_time(std::chrono::high_resolution_clock::now())
        , m_last_tick_time(std::chrono::high_resolution_clock::now())
        , m_last_fps_time(std::chrono::high_resolution_clock::now())
        , m_description(std::move(description)) {}

    timer() : timer("") {}

    auto mark_frame() -> double {
        ++m_fps_frame_count;
        auto now = std::chrono::high_resolution_clock::now();
        auto dt = std::chrono::duration_cast<std::chrono::microseconds>(now - m_last_tick_time).count() / 1'000'000.0;
        m_last_tick_time = now;
        return dt;
    }

    auto get_seconds_since_start() const -> double {
        auto now = std::chrono::high_resolution_clock::now();
        return std::chrono::duration_cast<std::chrono::milliseconds>(now - m_start_time).count() / 1000.0;
    }

    auto get_fps() -> std::optional<double> {
        auto now = std::chrono::high_resolution_clock::now();
        auto seconds = std::chrono::duration_cast<std::chrono::microseconds>(now - m_last_fps_time).count() / 1'000'000.0;
        if (seconds < 1.0) return std::nullopt;
        double fps = m_fps_frame_count / seconds;
        m_fps_frame_count = 0;
        m_last_fps_time = now;
        return fps;
    }

    auto get_total_ms() const -> std::string {
        auto now = std::chrono::high_resolution_clock::now();
        auto ms = std::chrono::duration_cast<std::chrono::microseconds>(now - m_start_time).count() / 1000.0;
        return m_description + ": " + std::to_string(ms) + " ms";
    }
};
