#ifndef CUTSCENE_RENDERER_HPP
#define CUTSCENE_RENDERER_HPP

#include "ui/pixel_surface.hpp"
#include <cstdint>

namespace ff1 {

class CutsceneEngine;
class MiniGameEngine;
class DataLoader;

class CutsceneRenderer {
public:
    static void draw_cutscene(PixelSurface& surface, const CutsceneEngine& cutscene, const DataLoader& loader);
    static void draw_puzzle(PixelSurface& surface, const MiniGameEngine& minigame, const DataLoader& loader);
};

} // namespace ff1

#endif // CUTSCENE_RENDERER_HPP
