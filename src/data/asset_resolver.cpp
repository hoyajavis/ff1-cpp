#include "asset_resolver.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>

namespace ff1 {

std::string AssetResolver::resolve_asset_path(const std::string& base_path, const std::string& filename) {
    std::vector<std::string> candidates;
    if (!base_path.empty()) {
        candidates.push_back(base_path + "/" + filename);
    }
    // Standalone distribution bundle paths
    candidates.push_back("data/" + filename);
    candidates.push_back("./data/" + filename);
    candidates.push_back("../data/" + filename);
    candidates.push_back("../../data/" + filename);

    candidates.push_back("../FinalFantasyDisassembly_v1_0/Final Fantasy Disassembly/bin/" + filename);
    candidates.push_back("../../FinalFantasyDisassembly_v1_0/Final Fantasy Disassembly/bin/" + filename);
    candidates.push_back("../../../FinalFantasyDisassembly_v1_0/Final Fantasy Disassembly/bin/" + filename);
    candidates.push_back("FinalFantasyDisassembly_v1_0/Final Fantasy Disassembly/bin/" + filename);

    // Support cloned Entroper/FF1Disassembly repository paths
    candidates.push_back("../FF1Disassembly/Final Fantasy Disassembly/bin/" + filename);
    candidates.push_back("../../FF1Disassembly/Final Fantasy Disassembly/bin/" + filename);
    candidates.push_back("../../../FF1Disassembly/Final Fantasy Disassembly/bin/" + filename);
    candidates.push_back("FF1Disassembly/Final Fantasy Disassembly/bin/" + filename);
    candidates.push_back("../FF1Disassembly/Final Fantasy Disassembly/" + filename);
    candidates.push_back("../../FF1Disassembly/Final Fantasy Disassembly/" + filename);
    candidates.push_back("../../../FF1Disassembly/Final Fantasy Disassembly/" + filename);
    candidates.push_back("FF1Disassembly/Final Fantasy Disassembly/" + filename);

    try {
        std::filesystem::path cur = std::filesystem::current_path();
        for (int i = 0; i < 5; ++i) {
            candidates.push_back((cur / "FinalFantasyDisassembly_v1_0/Final Fantasy Disassembly/bin" / filename).string());
            candidates.push_back((cur / "FinalFantasyDisassembly_v1_0/Final Fantasy Disassembly" / filename).string());
            candidates.push_back((cur / "FF1Disassembly/Final Fantasy Disassembly/bin" / filename).string());
            candidates.push_back((cur / "FF1Disassembly/Final Fantasy Disassembly" / filename).string());
            if (cur.has_parent_path() && cur.parent_path() != cur) {
                cur = cur.parent_path();
            } else {
                break;
            }
        }
    } catch (...) {}

    for (const auto& path : candidates) {
        if (std::filesystem::exists(path)) {
            return path;
        }
    }
    return "";
}

std::vector<uint8_t> AssetResolver::read_binary_file(const std::string& base_path, const std::string& filename) {
    std::string resolved = resolve_asset_path(base_path, filename);
    if (resolved.empty()) {
        std::cerr << "AssetResolver: Failed to find file '" << filename << "' in search paths." << std::endl;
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
