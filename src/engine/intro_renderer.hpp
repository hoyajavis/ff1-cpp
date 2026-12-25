#ifndef INTRO_RENDERER_HPP
#define INTRO_RENDERER_HPP

#include "ui/pixel_surface.hpp"
#include <cstdint>

namespace ff1 {

class IntroEngine;
class DataLoader;
struct QoLSettings;

class IntroRenderer {
public:
    static void draw_intro_story(PixelSurface& surface, uint64_t frame_counter, const IntroEngine& intro, const DataLoader* loader = nullptr);
    static void draw_title_screen(PixelSurface& surface, const IntroEngine& intro, bool has_save_file, bool has_suspend_save = false, const DataLoader* loader = nullptr);
    static void draw_preset_selection(PixelSurface& surface, const IntroEngine& intro);
    static void draw_custom_config(PixelSurface& surface, const IntroEngine& intro, const QoLSettings* qol);
    static void draw_party_creation(PixelSurface& surface, uint64_t frame_counter, const IntroEngine& intro, const DataLoader& loader);
    static void draw_name_input_screen(PixelSurface& surface, const IntroEngine& intro);
};

} // namespace ff1

#endif // INTRO_RENDERER_HPP
