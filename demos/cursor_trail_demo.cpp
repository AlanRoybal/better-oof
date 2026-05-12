#include "cursor_trail_demo.h"

#include <cmath>
#include <csignal>
#include <cstdio>
#include <algorithm>

#include "tools.h"


namespace {

s9w::rng_state rng{static_cast<unsigned int>(std::chrono::system_clock::now().time_since_epoch().count())};

// Terminal cleanup state — restored on SIGINT.
static struct termios g_saved_term{};
static bool g_raw_mode = false;

static void restore_terminal() {
    if (!g_raw_mode) return;
    // Disable any-event mouse tracking + SGR extension
    write(STDOUT_FILENO, "\033[?1003l\033[?1006l", 17);
    tcsetattr(STDIN_FILENO, TCSANOW, &g_saved_term);
    g_raw_mode = false;
}

static void sigint_handler(int) {
    restore_terminal();
    _exit(0);
}


auto get_sdf_intensity(double sdf) -> double {
    return std::clamp(-sdf + 0.5, 0.0, 1.0);
}

auto get_max_color(const s9w::srgb_u& a, const s9w::srgb_u& b) -> s9w::srgb_u {
    return s9w::srgb_u{
        std::max(a.r, b.r),
        std::max(a.g, b.g),
        std::max(a.b, b.b)
    };
}

// Dims colour in OKLab so lightness fades perceptually correctly.
auto get_faded_color(const oof::color& col, double fade_amount) -> oof::color {
    if (col == oof::color{}) return oof::color{};
    s9w::oklab_d okl = s9w::convert_color<s9w::oklab_d>(std::bit_cast<s9w::srgb_u>(col));
    okl.L = std::clamp(okl.L - fade_amount, 0.0, 1.0);
    return std::bit_cast<oof::color>(s9w::convert_color<s9w::srgb_u>(okl));
}

auto get_draw_color(double time) -> s9w::srgb_u {
    const double hue = std::fmod(50.0 * time, 360.0);
    return s9w::convert_color<s9w::srgb_u>(s9w::hsluv_d{hue, 100.0, 50.0});
}

} // namespace


auto cursor_trail_demo() -> void
{
    // Save terminal state and enter raw mode.
    tcgetattr(STDIN_FILENO, &g_saved_term);
    struct termios raw = g_saved_term;
    raw.c_lflag &= ~(ICANON | ECHO);
    raw.c_cc[VMIN]  = 0;
    raw.c_cc[VTIME] = 0;
    tcsetattr(STDIN_FILENO, TCSANOW, &raw);
    g_raw_mode = true;
    std::signal(SIGINT, sigint_handler);

    // Enable any-event mouse reporting (SGR extended format).
    write(STDOUT_FILENO, "\033[?1003h\033[?1006h", 17);

    const s9w::ivec2 dim = get_screen_cell_dimensions();
    // pixel_screen uses half-lines: 2 per terminal row.
    oof::pixel_screen canvas(dim[0], 2 * dim[1]);

    timer timer_obj;
    double fade_amount = 0.0;
    std::wstring string_buffer;
    double dt{};
    // Start off-screen so we show the "move mouse" prompt until first event.
    s9w::dvec2 cursor_half_pos{-100.0};

    while (true) {
        // Read pending input — non-blocking (VMIN=0, VTIME=0).
        char buf[256];
        ssize_t n = read(STDIN_FILENO, buf, sizeof(buf) - 1);
        for (ssize_t i = 0; i < n; ) {
            // SGR mouse event: ESC [ < btn ; col ; row M (press/move) or m (release)
            if (i + 2 < n && buf[i] == '\033' && buf[i+1] == '[' && buf[i+2] == '<') {
                int btn = 0, col = 0, row = 0;
                char fin = 0;
                int parsed = sscanf(buf + i + 3, "%d;%d;%d%c", &btn, &col, &row, &fin);
                if (parsed == 4) {
                    // Map terminal cell (1-based) → half-line canvas coords.
                    cursor_half_pos[0] = static_cast<double>(col - 1);
                    cursor_half_pos[1] = static_cast<double>((row - 1) * 2);
                }
                // Advance past the sequence (find M or m terminator).
                while (i < n && buf[i] != 'M' && buf[i] != 'm') ++i;
                if (i < n) ++i;
            } else {
                // 'q' to quit.
                if (i < n && buf[i] == 'q') {
                    restore_terminal();
                    return;
                }
                ++i;
            }
        }

        // Fade existing canvas content toward black.
        fade_amount += 0.5 * dt;
        if (fade_amount >= 0.01) {
            for (oof::color& col : canvas)
                col = get_faded_color(col, fade_amount);
            fade_amount = 0.0;
        }

        const s9w::srgb_u draw_color = get_draw_color(timer_obj.get_seconds_since_start());

        if (cursor_half_pos[0] < -5.0 || cursor_half_pos[0] > canvas.get_width() ||
            cursor_half_pos[1] < -5.0 || cursor_half_pos[1] > canvas.get_halfline_height()) {
            string_buffer = std::wstring(oof::position(10, 10))
                          + std::wstring(oof::reset_formatting())
                          + L"MOVE MOUSE INSIDE TERMINAL WINDOW";
        } else {
            for (int halfline = 0; halfline < canvas.get_halfline_height(); ++halfline) {
                for (int column = 0; column < canvas.get_width(); ++column) {
                    const s9w::dvec2 cell_pos = s9w::dvec2{column, halfline} + s9w::dvec2{0.5};

                    constexpr double circle_radius = 5.0;
                    const double circle_sdf = s9w::get_length(cell_pos - cursor_half_pos) - circle_radius;

                    const s9w::srgb_u brush = get_sdf_intensity(circle_sdf) * draw_color;
                    const s9w::srgb_u current = std::bit_cast<s9w::srgb_u>(canvas.get_color(column, halfline));
                    canvas.get_color(column, halfline) = std::bit_cast<oof::color>(get_max_color(current, brush));
                }
            }
            canvas.get_string(string_buffer);
        }

        dt = timer_obj.mark_frame();
        fast_print(string_buffer);

        if (const auto fps = timer_obj.get_fps(); fps.has_value())
            set_window_title("FPS: " + std::to_string(*fps));
    }
}
