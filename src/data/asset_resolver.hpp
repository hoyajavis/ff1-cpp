#ifndef ASSET_RESOLVER_HPP
#define ASSET_RESOLVER_HPP

#include <string>
#include <vector>
#include <cstdint>

namespace ff1 {

class AssetResolver {
public:
    static bool load_rom(const std::string& rom_path);
    static bool load_rom_from_memory(const uint8_t* data, size_t size, const std::string& source_label = "<memory>");
    static bool auto_discover_rom(const std::string& explicit_path = "");
    static bool is_rom_loaded();
    static std::string get_loaded_rom_path();
    static void unload_rom();

    static std::string resolve_asset_path(const std::string& base_path, const std::string& filename);
    static std::vector<uint8_t> read_binary_file(const std::string& base_path, const std::string& filename);
};

} // namespace ff1

#endif // ASSET_RESOLVER_HPP
