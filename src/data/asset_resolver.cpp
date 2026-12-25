#include "asset_resolver.hpp"
#include <algorithm>
#include <array>
#include <cctype>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <mutex>

namespace ff1 {

namespace {

constexpr size_t INES_HEADER_SIZE = 16;
constexpr uint8_t EXPECTED_PRG_BANKS = 16;
constexpr size_t PRG_BANK_SIZE = 0x4000;
constexpr size_t EXPECTED_PRG_SIZE = EXPECTED_PRG_BANKS * PRG_BANK_SIZE; // 262,144 bytes

struct RomSlice {
    const char* name;
    uint8_t bank;
    uint16_t offset;
    uint16_t length;
};

constexpr std::array<RomSlice, 43> ROM_SLICES = {{
    // Full PRG banks (16 KB each) and 8 KB data halves
    {"bank_00.dat",                   0x00, 0x0000, 0x4000},
    {"bank_01.bin",                   0x01, 0x0000, 0x4000},
    {"bank_01_data.bin",              0x01, 0x0000, 8192},
    {"bank_02.dat",                   0x02, 0x0000, 0x4000},
    {"bank_03.dat",                   0x03, 0x0000, 0x4000},
    {"bank_04.dat",                   0x04, 0x0000, 0x4000},
    {"bank_05.dat",                   0x05, 0x0000, 0x4000},
    {"bank_06.dat",                   0x06, 0x0000, 0x4000},
    {"bank_07.dat",                   0x07, 0x0000, 0x4000},
    {"bank_08.dat",                   0x08, 0x0000, 0x4000},
    {"bank_09.bin",                   0x09, 0x0000, 0x4000},
    {"bank_09.dat",                   0x09, 0x0000, 0x4000},
    {"bank_09_data.bin",              0x09, 0x0000, 8192},
    {"bank_0A.dat",                   0x0A, 0x0000, 0x4000},
    {"bank_0A.bin",                   0x0A, 0x0000, 0x4000},
    {"bank_0B.bin",                   0x0B, 0x0000, 0x4000},
    {"bank_0C.bin",                   0x0C, 0x0000, 0x4000},
    {"bank_0D.bin",                   0x0D, 0x0000, 0x4000},
    {"bank_0D_data.bin",              0x0D, 0x0000, 0x4000},
    {"bank_0E.bin",                   0x0E, 0x0000, 0x4000},
    {"bank_0F.bin",                   0x0F, 0x0000, 0x4000},

    // Bank 09 minimap slices
    {"minimap_nt.nam",                0x09, 0x3000, 1024},
    {"minimap_decor.chr",             0x09, 0x3400, 768},
    {"minimap_title.chr",             0x09, 0x3700, 640},
    {"minimap_sprite.chr",            0x09, 0x3F00, 32},

    // Bank 0B slices
    {"0B_8000_battledomains.bin",     0x0B, 0x0000, 1024},
    {"0B_8000_unknown.bin",           0x0B, 0x0000, 1024},
    {"0B_8400_battleformations.bin",  0x0B, 0x0400, 2048},
    {"0B_8C00_mapencounterrates.bin", 0x0B, 0x0C00, 64},
    {"0B_92E0_fiendtsa.bin",          0x0B, 0x12E0, 320},
    {"0B_9420_chaostsa.bin",          0x0B, 0x1420, 192},
    {"0B_94E0_enemynames.bin",        0x0B, 0x14E0, 1136},
    {"0B_A800_endingbridge_chrnt.bin",0x0B, 0x2800, 6144},

    // Bank 0C slices
    {"0C_8000_weapondata.bin",        0x0C, 0x0000, 320},
    {"0C_8140_armordata.bin",         0x0C, 0x0140, 160},
    {"0C_81E0_magicdata.bin",         0x0C, 0x01E0, 736},
    {"0C_8520_enemydata.bin",         0x0C, 0x0520, 2560},
    {"0C_8F20_battlepalettes.bin",    0x0C, 0x0F20, 256},
    {"0C_9020_aidata.bin",            0x0C, 0x1020, 704},

    // Bank 0D slices
    {"0D_8000_scoredata.bin",         0x0D, 0x0000, 7584},
    {"0D_9E00_puzzle_1bpp.chr",       0x0D, 0x1E00, 512},
    {"0D_A000_theenddrawdata.bin",    0x0D, 0x2000, 1024},
    {"0D_A681_theendluts.bin",        0x0D, 0x2681, 248},
}};

constexpr std::array<RomSlice, 3> ROM_SLICES_EXTRA = {{
    {"0D_BF20_introtext.bin",         0x0D, 0x3F20, 224},
    {"0E_8300_shopdata.bin",          0x0E, 0x0300, 384},
    {"0E_95D5_objectdata.bin",        0x0E, 0x15D5, 832},
}};

const RomSlice* find_rom_slice(const std::string& filename) {
    for (const auto& s : ROM_SLICES) {
        if (filename == s.name) {
            return &s;
        }
    }
    for (const auto& s : ROM_SLICES_EXTRA) {
        if (filename == s.name) {
            return &s;
        }
    }
    return nullptr;
}

std::string get_env_var(const char* name) {
#ifdef _MSC_VER
    char* buf = nullptr;
    size_t len = 0;
    if (_dupenv_s(&buf, &len, name) == 0 && buf != nullptr) {
        std::string val(buf);
        std::free(buf);
        return val;
    }
    return {};
#else
    const char* val = std::getenv(name);
    return val ? std::string(val) : std::string{};
#endif
}

bool has_nes_extension(const std::filesystem::path& path) {
    std::string ext = path.extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return ext == ".nes";
}

std::mutex g_rom_mutex;
std::vector<uint8_t> g_prg_rom;
std::string g_loaded_rom_path;
bool g_auto_discover_attempted = false;

bool load_rom_locked(const std::string& rom_path) {
    std::ifstream file(rom_path, std::ios::binary | std::ios::ate);
    if (!file) {
        return false;
    }
    std::streampos file_size = file.tellg();
    if (file_size < static_cast<std::streampos>(INES_HEADER_SIZE + EXPECTED_PRG_SIZE)) {
        return false;
    }
    file.seekg(0, std::ios::beg);

    std::vector<uint8_t> buffer(static_cast<size_t>(file_size));
    if (!file.read(reinterpret_cast<char*>(buffer.data()), file_size)) {
        return false;
    }

    if (buffer[0] != 'N' || buffer[1] != 'E' || buffer[2] != 'S' || buffer[3] != 0x1A) {
        return false;
    }
    if (buffer[4] != EXPECTED_PRG_BANKS || buffer[5] != 0) {
        return false;
    }

    g_prg_rom.assign(buffer.begin() + INES_HEADER_SIZE,
                     buffer.begin() + INES_HEADER_SIZE + EXPECTED_PRG_SIZE);
    g_loaded_rom_path = rom_path;
    g_auto_discover_attempted = true;
    return true;
}

bool auto_discover_rom_locked(const std::string& explicit_path) {
    g_auto_discover_attempted = true;

    if (!explicit_path.empty()) {
        if (load_rom_locked(explicit_path)) {
            return true;
        }
    }

    std::string env_rom = get_env_var("FF1_ROM_PATH");
    if (!env_rom.empty()) {
        if (load_rom_locked(env_rom)) {
            return true;
        }
    }

    const std::array<std::string, 4> scan_dirs = {".", "./rom", "./data", ".."};
    for (const auto& dir : scan_dirs) {
        std::error_code ec;
        if (!std::filesystem::exists(dir, ec) || !std::filesystem::is_directory(dir, ec)) {
            continue;
        }
        std::vector<std::filesystem::path> candidates;
        for (const auto& entry : std::filesystem::directory_iterator(dir, ec)) {
            if (ec) break;
            std::error_code entry_ec;
            if (entry.is_regular_file(entry_ec) && has_nes_extension(entry.path())) {
                candidates.push_back(entry.path());
            }
        }
        std::sort(candidates.begin(), candidates.end());
        for (const auto& candidate : candidates) {
            if (load_rom_locked(candidate.string())) {
                return true;
            }
        }
    }

    return false;
}

std::string resolve_loose_file(const std::string& base_path, const std::string& filename) {
    std::vector<std::string> candidates;
    if (!base_path.empty()) {
        candidates.push_back(base_path + "/" + filename);
        candidates.push_back(base_path + "/bin/" + filename);
    }

    std::string asset_dir = get_env_var("FF1_ASSET_DIR");
    if (!asset_dir.empty()) {
        candidates.push_back(asset_dir + "/" + filename);
        candidates.push_back(asset_dir + "/bin/" + filename);
    }

    candidates.push_back("data/" + filename);
    candidates.push_back("./data/" + filename);
    candidates.push_back("../data/" + filename);
    candidates.push_back("../../data/" + filename);

    for (const auto& path : candidates) {
        std::error_code ec;
        if (std::filesystem::exists(path, ec) && std::filesystem::is_regular_file(path, ec)) {
            return path;
        }
    }
    return "";
}

} // namespace

bool AssetResolver::load_rom(const std::string& rom_path) {
    std::lock_guard<std::mutex> lock(g_rom_mutex);
    return load_rom_locked(rom_path);
}

bool AssetResolver::load_rom_from_memory(const uint8_t* data, size_t size, const std::string& source_label) {
    if (!data || size < INES_HEADER_SIZE + EXPECTED_PRG_SIZE) {
        return false;
    }
    if (data[0] != 'N' || data[1] != 'E' || data[2] != 'S' || data[3] != 0x1A) {
        return false;
    }
    if (data[4] != EXPECTED_PRG_BANKS || data[5] != 0) {
        return false;
    }

    std::lock_guard<std::mutex> lock(g_rom_mutex);
    g_prg_rom.assign(data + INES_HEADER_SIZE, data + INES_HEADER_SIZE + EXPECTED_PRG_SIZE);
    g_loaded_rom_path = source_label;
    g_auto_discover_attempted = true;
    return true;
}

bool AssetResolver::auto_discover_rom(const std::string& explicit_path) {
    std::lock_guard<std::mutex> lock(g_rom_mutex);
    return auto_discover_rom_locked(explicit_path);
}

bool AssetResolver::is_rom_loaded() {
    std::lock_guard<std::mutex> lock(g_rom_mutex);
    return g_prg_rom.size() == EXPECTED_PRG_SIZE;
}

std::string AssetResolver::get_loaded_rom_path() {
    std::lock_guard<std::mutex> lock(g_rom_mutex);
    return g_loaded_rom_path;
}

void AssetResolver::unload_rom() {
    std::lock_guard<std::mutex> lock(g_rom_mutex);
    g_prg_rom.clear();
    g_loaded_rom_path.clear();
    g_auto_discover_attempted = true;
}

std::string AssetResolver::resolve_asset_path(const std::string& base_path, const std::string& filename) {
    {
        std::lock_guard<std::mutex> lock(g_rom_mutex);
        if (g_prg_rom.size() != EXPECTED_PRG_SIZE && !g_auto_discover_attempted) {
            auto_discover_rom_locked("");
        }
        if (g_prg_rom.size() == EXPECTED_PRG_SIZE && find_rom_slice(filename) != nullptr) {
            return "rom://" + filename;
        }
    }

    return resolve_loose_file(base_path, filename);
}

std::vector<uint8_t> AssetResolver::read_binary_file(const std::string& base_path, const std::string& filename) {
    {
        std::lock_guard<std::mutex> lock(g_rom_mutex);
        if (g_prg_rom.size() != EXPECTED_PRG_SIZE && !g_auto_discover_attempted) {
            auto_discover_rom_locked("");
        }
        if (g_prg_rom.size() == EXPECTED_PRG_SIZE) {
            if (const RomSlice* slice = find_rom_slice(filename)) {
                size_t start = static_cast<size_t>(slice->bank) * PRG_BANK_SIZE + slice->offset;
                if (start + slice->length <= g_prg_rom.size()) {
                    return std::vector<uint8_t>(g_prg_rom.begin() + static_cast<std::ptrdiff_t>(start),
                                                g_prg_rom.begin() + static_cast<std::ptrdiff_t>(start + slice->length));
                }
            }
        }
    }

    std::string resolved = resolve_loose_file(base_path, filename);
    if (resolved.empty()) {
        std::cerr << "AssetResolver: Failed to find file '" << filename << "' in ROM or search paths." << std::endl;
        return {};
    }

    std::ifstream file(resolved, std::ios::binary);
    if (!file) {
        std::cerr << "AssetResolver: Failed to open file " << resolved << std::endl;
        return {};
    }

    file.seekg(0, std::ios::end);
    std::streampos file_size = file.tellg();
    if (file_size < 0) {
        std::cerr << "AssetResolver: Failed to determine size of file " << resolved << std::endl;
        return {};
    }
    file.seekg(0, std::ios::beg);

    std::vector<uint8_t> buffer(static_cast<size_t>(file_size));
    if (!file.read(reinterpret_cast<char*>(buffer.data()), file_size)) {
        std::cerr << "AssetResolver: Failed to read content from file " << resolved << std::endl;
        return {};
    }

    return buffer;
}

} // namespace ff1
