#include "core/game_app.hpp"
#include "data/asset_resolver.hpp"
#include "ui/rom_launcher.hpp"
#include <SDL.h>
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <iostream>
#include <string>

namespace {

bool is_headless() {
#ifdef _MSC_VER
    char* buf = nullptr;
    size_t len = 0;
    if (_dupenv_s(&buf, &len, "SDL_VIDEODRIVER") == 0 && buf != nullptr) {
        std::string drv(buf);
        std::free(buf);
        return drv == "dummy";
    }
    return false;
#else
    const char* drv = std::getenv("SDL_VIDEODRIVER");
    return drv != nullptr && std::string(drv) == "dummy";
#endif
}

bool ends_with_nes(const std::string& path) {
    if (path.size() < 4) return false;
    std::string ext = path.substr(path.size() - 4);
    std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return ext == ".nes";
}

void show_error_dialog(const char* title, const std::string& message) {
    if (!is_headless()) {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, title, message.c_str(), nullptr);
    }
}

void print_usage(const char* exe) {
    std::cout << "FF1 C++ Engine (Bring-Your-Own-ROM)\n"
              << "Usage: " << (exe ? exe : "ff1_cpp") << " [options] [path/to/rom.nes]\n"
              << "\n"
              << "Options:\n"
              << "  -r, --rom <path>   Path to a legally dumped 256 KB iNES (.nes) ROM\n"
              << "  --choose-rom       Open the GUI ROM selector even if a ROM is saved\n"
              << "  -h, --help         Show this help message and exit\n"
              << "\n"
              << "When no ROM is found, an interactive ROM picker window opens automatically.\n"
              << "The selected ROM path is remembered in ff1_rom.path.\n";
}

} // namespace

int main(int argc, char* argv[]) {
    std::string rom_path;
    bool force_choose_rom = false;
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "-h" || arg == "--help") {
            print_usage(argc > 0 ? argv[0] : "ff1_cpp");
            return 0;
        } else if (arg == "--choose-rom") {
            force_choose_rom = true;
        } else if ((arg == "-r" || arg == "--rom") && i + 1 < argc) {
            rom_path = argv[++i];
        } else if (arg.rfind("--rom=", 0) == 0) {
            rom_path = arg.substr(6);
        } else if (ends_with_nes(arg)) {
            rom_path = arg;
        } else {
            std::cerr << "Unknown argument: " << arg << "\n";
            print_usage(argc > 0 ? argv[0] : "ff1_cpp");
            return 1;
        }
    }

    std::string launcher_status;
    if (force_choose_rom) {
        if (is_headless()) {
            std::cerr << "Cannot open GUI ROM selector in headless mode." << std::endl;
            return 1;
        }
        std::string chosen;
        if (!ff1::RomLauncher::run(chosen)) {
            return 0;
        }
    } else if (!rom_path.empty()) {
        if (!ff1::AssetResolver::load_rom(rom_path)) {
            std::string msg = "Failed to load ROM from:\n" + rom_path +
                              "\n\nExpected a valid 256 KB iNES (.nes) ROM (16 PRG banks, CHR-RAM).";
            std::cerr << msg << std::endl;
            show_error_dialog("FF1 C++ Engine - ROM Error", msg);
            return 1;
        }
        ff1::RomLauncher::save_rom_path(rom_path);
    } else {
        // Check remembered ROM path from previous GUI selection first
        std::string saved_path = ff1::RomLauncher::load_saved_rom_path();
        if (!saved_path.empty()) {
            if (!ff1::AssetResolver::load_rom(saved_path)) {
                launcher_status = "SAVED ROM NOT FOUND - PLEASE RE-SELECT";
            }
        }

        if (!ff1::AssetResolver::is_rom_loaded()) {
            ff1::AssetResolver::auto_discover_rom();
        }

        if (!ff1::AssetResolver::is_rom_loaded() &&
            ff1::AssetResolver::resolve_asset_path("", "0C_8000_weapondata.bin").empty()) {
            if (is_headless()) {
                std::string msg =
                    "No game ROM found.\n\n"
                    "FF1 C++ Engine does not include copyrighted game assets.\n"
                    "Please supply your own legally dumped 256 KB iNES (.nes) ROM using one of:\n"
                    "  1. Launch normally to open the GUI ROM picker\n"
                    "  2. Pass --rom <path/to/rom.nes> on the command line\n"
                    "  3. Set the FF1_ROM_PATH environment variable\n"
                    "  4. Place the .nes file next to ff1_cpp.exe (or in ./rom/)";
                std::cerr << msg << std::endl;
                return 1;
            }
            std::string chosen;
            if (!ff1::RomLauncher::run(chosen, launcher_status)) {
                return 0;
            }
        }
    }

    std::cout << "Launching FF1 C++ Engine..." << std::endl;

    ff1::GameApp app;
    if (!app.init()) {
        std::cerr << "Failed to initialize GameApp." << std::endl;
        return 1;
    }

    app.run();

    std::cout << "Exiting FF1 C++ Engine." << std::endl;
    return 0;
}
