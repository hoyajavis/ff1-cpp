#ifndef ROM_LAUNCHER_HPP
#define ROM_LAUNCHER_HPP

#include <string>

namespace ff1 {

class RomLauncher {
public:
    static constexpr const char* DEFAULT_ROM_PATH_FILE = "ff1_rom.path";

    // Persist and retrieve the last successfully loaded ROM path.
    static bool save_rom_path(const std::string& rom_path, const std::string& config_file = DEFAULT_ROM_PATH_FILE);
    static std::string load_saved_rom_path(const std::string& config_file = DEFAULT_ROM_PATH_FILE);

    // Show the interactive SDL2 ROM selection window (Browse button + drag-and-drop).
    // If a valid ROM is chosen, it is loaded into AssetResolver and saved to config_file.
    // Returns true if a valid ROM is loaded, false if the user exited or GUI could not initialize.
    static bool run(std::string& out_rom_path,
                    const std::string& initial_status = "",
                    const std::string& config_file = DEFAULT_ROM_PATH_FILE);
};

} // namespace ff1

#endif // ROM_LAUNCHER_HPP
