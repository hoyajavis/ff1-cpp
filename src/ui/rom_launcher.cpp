#include "rom_launcher.hpp"
#include "pixel_surface.hpp"
#include "window_box.hpp"
#include "font.hpp"
#include "data/asset_resolver.hpp"
#include <SDL.h>
#include <SDL_syswm.h>
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <vector>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <commdlg.h>
#endif

namespace ff1 {

namespace {

constexpr int CANVAS_W = 480;
constexpr int CANVAS_H = 270;
constexpr int WINDOW_SCALE = 2;

struct ButtonRect {
    int x;
    int y;
    int w;
    int h;

    bool contains(int px, int py) const {
        return px >= x && px < (x + w) && py >= y && py < (y + h);
    }
};

constexpr ButtonRect BTN_BROWSE{120, 154, 240, 26};
constexpr ButtonRect BTN_EXIT{192, 190, 96, 24};

void fill_rect(PixelSurface& surface, int x, int y, int w, int h, uint32_t color) {
    for (int py = y; py < y + h; ++py) {
        for (int px = x; px < x + w; ++px) {
            surface.set_pixel(px, py, color);
        }
    }
}

void draw_rect_outline(PixelSurface& surface, int x, int y, int w, int h, uint32_t color) {
    for (int px = x; px < x + w; ++px) {
        surface.set_pixel(px, y, color);
        surface.set_pixel(px, y + h - 1, color);
    }
    for (int py = y; py < y + h; ++py) {
        surface.set_pixel(x, py, color);
        surface.set_pixel(x + w - 1, py, color);
    }
}

void draw_centered_text(PixelSurface& surface, int y, const std::string& text, uint32_t color) {
    int text_w = static_cast<int>(text.size()) * 8;
    int x = (CANVAS_W - text_w) / 2;
    if (x < 8) x = 8;
    Font::draw_string_px(surface, x, y, text, color);
}

std::string truncate_for_display(const std::string& text, size_t max_chars) {
    if (text.size() <= max_chars) return text;
    if (max_chars <= 3) return text.substr(0, max_chars);
    return "..." + text.substr(text.size() - (max_chars - 3));
}

std::string trim_whitespace(std::string s) {
    while (!s.empty() && (s.back() == '\r' || s.back() == '\n' || s.back() == ' ' || s.back() == '\t')) {
        s.pop_back();
    }
    size_t start = 0;
    while (start < s.size() && (s[start] == ' ' || s[start] == '\t' || s[start] == '\r' || s[start] == '\n')) {
        ++start;
    }
    return s.substr(start);
}

#ifdef _WIN32
std::string wide_to_utf8(const std::wstring& wstr) {
    if (wstr.empty()) return {};
    int needed = WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), -1, nullptr, 0, nullptr, nullptr);
    if (needed <= 1) return {};
    std::string out(static_cast<size_t>(needed - 1), '\0');
    WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), -1, out.data(), needed, nullptr, nullptr);
    return out;
}

std::string open_native_file_dialog(SDL_Window* window, bool& out_dialog_available) {
    out_dialog_available = true;
    HWND owner = nullptr;
    if (window) {
        SDL_SysWMinfo wm{};
        SDL_VERSION(&wm.version);
        if (SDL_GetWindowWMInfo(window, &wm)) {
            owner = wm.info.win.window;
        }
    }

    std::vector<wchar_t> file_buf(32768, L'\0');
    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = owner;
    ofn.lpstrFilter = L"NES ROMs (*.nes)\0*.nes\0All Files (*.*)\0*.*\0";
    ofn.lpstrFile = file_buf.data();
    ofn.nMaxFile = static_cast<DWORD>(file_buf.size());
    ofn.lpstrTitle = L"Select a 256 KB iNES (.nes) ROM";
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR | OFN_EXPLORER;

    if (GetOpenFileNameW(&ofn)) {
        return wide_to_utf8(std::wstring(file_buf.data()));
    }
    return {};
}
#else
std::string run_command_first_line(const char* cmd) {
    FILE* pipe = popen(cmd, "r");
    if (!pipe) return {};
    char buffer[4096];
    std::string result;
    while (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
        result += buffer;
    }
    int rc = pclose(pipe);
    if (rc != 0) return {};
    return trim_whitespace(result);
}

std::string open_native_file_dialog(SDL_Window* window, bool& out_dialog_available) {
    (void)window;
    if (std::system("command -v zenity >/dev/null 2>&1") == 0) {
        out_dialog_available = true;
        return run_command_first_line(
            "zenity --file-selection --title=\"Select a 256 KB iNES (.nes) ROM\" "
            "--file-filter=\"NES ROMs | *.nes *.NES\" --file-filter=\"All Files | *\" 2>/dev/null"
        );
    }
    if (std::system("command -v kdialog >/dev/null 2>&1") == 0) {
        out_dialog_available = true;
        return run_command_first_line(
            "kdialog --getopenfilename . \"*.nes *.NES | NES ROMs\" 2>/dev/null"
        );
    }
    out_dialog_available = false;
    return {};
}
#endif

void draw_button(PixelSurface& surface, const ButtonRect& btn, const std::string& label, bool selected, bool hovered) {
    uint32_t bg = (selected || hovered) ? 0xFF1F4C99 : 0xFF0E1D3D;
    uint32_t border = selected ? 0xFFFFD866 : (hovered ? 0xFF9AC8FF : 0xFFB0C0D8);
    uint32_t text_col = selected ? 0xFFFFF4B8 : 0xFFFFFFFF;

    fill_rect(surface, btn.x, btn.y, btn.w, btn.h, bg);
    draw_rect_outline(surface, btn.x, btn.y, btn.w, btn.h, border);
    if (selected) {
        draw_rect_outline(surface, btn.x + 2, btn.y + 2, btn.w - 4, btn.h - 4, 0xFF6B98E8);
    }

    std::string rendered = selected ? ("> " + label + " <") : label;
    int tx = btn.x + (btn.w - static_cast<int>(rendered.size()) * 8) / 2;
    int ty = btn.y + (btn.h - 8) / 2;
    Font::draw_string_px(surface, tx, ty, rendered, text_col);
}

void render_launcher(PixelSurface& surface,
                     int selected_btn,
                     int hovered_btn,
                     const std::string& status_msg,
                     bool status_is_error,
                     bool dragging_over,
                     uint64_t tick) {
    // Classic deep-blue vertical gradient backdrop
    for (int y = 0; y < CANVAS_H; ++y) {
        int t = (y * 28) / CANVAS_H;
        uint32_t r = static_cast<uint32_t>(8 + t / 4);
        uint32_t g = static_cast<uint32_t>(16 + t / 2);
        uint32_t b = static_cast<uint32_t>(48 + t * 2);
        uint32_t col = 0xFF000000u | (r << 16) | (g << 8) | b;
        for (int x = 0; x < CANVAS_W; ++x) {
            surface.set_pixel(x, y, col);
        }
    }

    // Outer NES-style dialog panel (52 x 28 tiles centered on 60 x 33.75 canvas)
    WindowBox::draw_box(surface, 4, 2, 52, 29);

    draw_centered_text(surface, 30, "FF1 C++ ENGINE", 0xFFFFD866);
    draw_centered_text(surface, 44, "BRING-YOUR-OWN-ROM LAUNCHER", 0xFF9AC8FF);

    // Subtle divider line
    fill_rect(surface, 56, 60, CANVAS_W - 112, 1, 0xFF4060A0);

    draw_centered_text(surface, 74, "NO COPYRIGHTED GAME ASSETS ARE INCLUDED.", 0xFFD8E0F0);
    draw_centered_text(surface, 88, "SELECT A LEGALLY DUMPED 256 KB .NES ROM", 0xFFD8E0F0);
    draw_centered_text(surface, 102, "(16 PRG BANKS, CHR-RAM / INES FORMAT)", 0xFF90A4C4);

    // Drag-and-drop highlight box
    uint32_t drop_bg = dragging_over ? 0xFF1A3A6E : 0xFF0A1228;
    uint32_t drop_border = dragging_over
        ? (((tick / 15) % 2 == 0) ? 0xFFFFD866 : 0xFF9AC8FF)
        : 0xFF335080;
    fill_rect(surface, 64, 118, CANVAS_W - 128, 24, drop_bg);
    draw_rect_outline(surface, 64, 118, CANVAS_W - 128, 24, drop_border);
    draw_centered_text(surface, 126,
                       dragging_over ? "RELEASE TO LOAD ROM" : "DRAG & DROP A .NES FILE HERE",
                       dragging_over ? 0xFFFFF4B8 : 0xFF7FA4D8);

    // Action buttons
    draw_button(surface, BTN_BROWSE, "BROWSE FOR ROM...", selected_btn == 0, hovered_btn == 0);
    draw_button(surface, BTN_EXIT, "EXIT", selected_btn == 1, hovered_btn == 1);

    // Status message line
    if (!status_msg.empty()) {
        uint32_t scol = status_is_error ? 0xFFFF7A7A : 0xFF88E89A;
        draw_centered_text(surface, 224, truncate_for_display(status_msg, 48), scol);
    }

    draw_centered_text(surface, 240, "ENTER: SELECT  ESC: QUIT", 0xFF708098);
}

void window_to_canvas(SDL_Window* window, int wx, int wy, int& cx, int& cy) {
    int win_w = CANVAS_W * WINDOW_SCALE;
    int win_h = CANVAS_H * WINDOW_SCALE;
    if (window) {
        SDL_GetWindowSize(window, &win_w, &win_h);
    }
    if (win_w <= 0) win_w = CANVAS_W;
    if (win_h <= 0) win_h = CANVAS_H;
    cx = (wx * CANVAS_W) / win_w;
    cy = (wy * CANVAS_H) / win_h;
}

} // namespace

bool RomLauncher::save_rom_path(const std::string& rom_path, const std::string& config_file) {
    if (rom_path.empty() || config_file.empty()) {
        return false;
    }
    std::ofstream out(config_file, std::ios::trunc);
    if (!out) {
        return false;
    }
    out << rom_path << "\n";
    return out.good();
}

std::string RomLauncher::load_saved_rom_path(const std::string& config_file) {
    if (config_file.empty()) {
        return {};
    }
    std::error_code ec;
    if (!std::filesystem::exists(config_file, ec) || !std::filesystem::is_regular_file(config_file, ec)) {
        return {};
    }
    std::ifstream in(config_file);
    if (!in) {
        return {};
    }
    std::string line;
    std::getline(in, line);
    return trim_whitespace(line);
}

bool RomLauncher::run(std::string& out_rom_path,
                      const std::string& initial_status,
                      const std::string& config_file) {
    out_rom_path.clear();

    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        std::cerr << "RomLauncher: SDL_Init failed: " << SDL_GetError() << std::endl;
        return false;
    }

    SDL_Window* window = SDL_CreateWindow(
        "FF1 C++ Engine - Select ROM",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        CANVAS_W * WINDOW_SCALE,
        CANVAS_H * WINDOW_SCALE,
        SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE
    );
    if (!window) {
        std::cerr << "RomLauncher: SDL_CreateWindow failed: " << SDL_GetError() << std::endl;
        SDL_Quit();
        return false;
    }

    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!renderer) {
        renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
    }
    if (!renderer) {
        std::cerr << "RomLauncher: SDL_CreateRenderer failed: " << SDL_GetError() << std::endl;
        SDL_DestroyWindow(window);
        SDL_Quit();
        return false;
    }

    SDL_Texture* texture = SDL_CreateTexture(
        renderer,
        SDL_PIXELFORMAT_ARGB8888,
        SDL_TEXTUREACCESS_STREAMING,
        CANVAS_W,
        CANVAS_H
    );
    if (!texture) {
        std::cerr << "RomLauncher: SDL_CreateTexture failed: " << SDL_GetError() << std::endl;
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return false;
    }

    SDL_EventState(SDL_DROPFILE, SDL_ENABLE);

    std::vector<uint32_t> framebuffer(static_cast<size_t>(CANVAS_W * CANVAS_H), 0xFF000000);
    PixelSurface surface(framebuffer.data(), framebuffer.size(), CANVAS_W, CANVAS_H);

    int selected_btn = 0; // 0 = Browse, 1 = Exit
    int hovered_btn = -1;
    bool dragging_over = false;
    std::string status_msg = initial_status;
    bool status_is_error = !initial_status.empty();
    bool done = false;
    bool loaded_ok = false;
    uint64_t tick = 0;

    auto try_load_candidate = [&](const std::string& path) {
        if (path.empty()) return;
        if (AssetResolver::load_rom(path)) {
            save_rom_path(path, config_file);
            out_rom_path = path;
            loaded_ok = true;
            done = true;
        } else {
            status_msg = "INVALID ROM: NEED 256 KB INES (.NES)";
            status_is_error = true;
        }
    };

    auto trigger_browse = [&]() {
        bool dialog_available = true;
        std::string chosen = open_native_file_dialog(window, dialog_available);
        if (!dialog_available) {
            status_msg = "NO FILE DIALOG FOUND - DRAG & DROP .NES";
            status_is_error = true;
            return;
        }
        if (!chosen.empty()) {
            try_load_candidate(chosen);
        }
    };

    while (!done) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            switch (ev.type) {
                case SDL_QUIT:
                    done = true;
                    break;
                case SDL_DROPBEGIN:
                    dragging_over = true;
                    break;
                case SDL_DROPCOMPLETE:
                    dragging_over = false;
                    break;
                case SDL_DROPFILE: {
                    dragging_over = false;
                    if (ev.drop.file) {
                        std::string dropped(ev.drop.file);
                        SDL_free(ev.drop.file);
                        try_load_candidate(dropped);
                    }
                    break;
                }
                case SDL_MOUSEMOTION: {
                    int cx = 0;
                    int cy = 0;
                    window_to_canvas(window, ev.motion.x, ev.motion.y, cx, cy);
                    if (BTN_BROWSE.contains(cx, cy)) {
                        hovered_btn = 0;
                        selected_btn = 0;
                    } else if (BTN_EXIT.contains(cx, cy)) {
                        hovered_btn = 1;
                        selected_btn = 1;
                    } else {
                        hovered_btn = -1;
                    }
                    break;
                }
                case SDL_MOUSEBUTTONDOWN: {
                    if (ev.button.button == SDL_BUTTON_LEFT) {
                        int cx = 0;
                        int cy = 0;
                        window_to_canvas(window, ev.button.x, ev.button.y, cx, cy);
                        if (BTN_BROWSE.contains(cx, cy)) {
                            selected_btn = 0;
                            trigger_browse();
                        } else if (BTN_EXIT.contains(cx, cy)) {
                            selected_btn = 1;
                            done = true;
                        }
                    }
                    break;
                }
                case SDL_KEYDOWN: {
                    SDL_Scancode sc = ev.key.keysym.scancode;
                    if (sc == SDL_SCANCODE_ESCAPE) {
                        done = true;
                    } else if (sc == SDL_SCANCODE_UP || sc == SDL_SCANCODE_DOWN ||
                               sc == SDL_SCANCODE_LEFT || sc == SDL_SCANCODE_RIGHT ||
                               sc == SDL_SCANCODE_TAB || sc == SDL_SCANCODE_W || sc == SDL_SCANCODE_S) {
                        selected_btn ^= 1;
                    } else if (sc == SDL_SCANCODE_RETURN || sc == SDL_SCANCODE_KP_ENTER ||
                               sc == SDL_SCANCODE_SPACE) {
                        if (selected_btn == 0) {
                            trigger_browse();
                        } else {
                            done = true;
                        }
                    }
                    break;
                }
                default:
                    break;
            }
        }

        if (done) break;

        render_launcher(surface, selected_btn, hovered_btn, status_msg, status_is_error, dragging_over, tick++);
        SDL_UpdateTexture(texture, nullptr, framebuffer.data(), CANVAS_W * static_cast<int>(sizeof(uint32_t)));
        SDL_RenderClear(renderer);
        SDL_RenderCopy(renderer, texture, nullptr, nullptr);
        SDL_RenderPresent(renderer);
        SDL_Delay(16);
    }

    SDL_DestroyTexture(texture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return loaded_ok;
}

} // namespace ff1
