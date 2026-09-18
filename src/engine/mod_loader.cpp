#include "mod_loader.hpp"
#include <filesystem>
#include <iostream>

namespace ff1 {

ModLoader::ModLoader(const std::string& mods_directory) : mods_dir_(mods_directory) {}

bool ModLoader::scan_mod_directory() {
    active_mods_count_ = 0;
    has_hd_textures_ = false;
    has_custom_audio_ = false;
    texture_overrides_.clear();
    audio_overrides_.clear();

    try {
        if (std::filesystem::exists(mods_dir_) && std::filesystem::is_directory(mods_dir_)) {
            for (const auto& entry : std::filesystem::recursive_directory_iterator(mods_dir_)) {
                if (entry.is_regular_file()) {
                    auto path = entry.path();
                    auto ext = path.extension().string();
                    auto stem = path.stem().string();

                    if (ext == ".png") {
                        has_hd_textures_ = true;
                        active_mods_count_++;
                        texture_overrides_[stem] = path.string();
                    } else if (ext == ".wav" || ext == ".ogg") {
                        has_custom_audio_ = true;
                        active_mods_count_++;
                        audio_overrides_[stem] = path.string();
                    }
                }
            }
        }
    } catch (...) {
        std::cerr << "ModLoader: Error scanning mods directory " << mods_dir_ << std::endl;
    }

    std::cout << "ModLoader: Scanned " << active_mods_count_ << " active HD mod override files in '" << mods_dir_ << "'." << std::endl;
    return true;
}

std::string ModLoader::get_texture_override_path(const std::string& texture_name) const {
    auto it = texture_overrides_.find(texture_name);
    return (it != texture_overrides_.end()) ? it->second : "";
}

std::string ModLoader::get_audio_override_path(const std::string& track_name) const {
    auto it = audio_overrides_.find(track_name);
    return (it != audio_overrides_.end()) ? it->second : "";
}

} // namespace ff1
