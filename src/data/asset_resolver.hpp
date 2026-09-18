#ifndef ASSET_RESOLVER_HPP
#define ASSET_RESOLVER_HPP

#include <string>
#include <vector>
#include <cstdint>

namespace ff1 {

class AssetResolver {
public:
    static std::string resolve_asset_path(const std::string& base_path, const std::string& filename);
    static std::vector<uint8_t> read_binary_file(const std::string& base_path, const std::string& filename);
};

} // namespace ff1

#endif // ASSET_RESOLVER_HPP
