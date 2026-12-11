#pragma once
#include <string>
#include <vector>
#include "types.h"
#include "tools.h"
#include "../graphics/model3d/solid_engine.h"

struct PostSettings {
    int controller = 0;       // 0 = Fanuc ISO, 1 = Mazatrol / ISO
    bool useCSS_G96 = false;  // false = G97 (об/мин), true = G96 (м/мин + G50)
    int spindleSpeed = 1400;  // S (об/мин или м/мин)
    int maxRpmG50 = 2500;     // Ограничение оборотов G50 при G96
    bool useCyclesG71 = true; // true = циклы G72/G71/G70, false = линейный чистовой контур
    bool useCoolant = true;   // M8 / M9
};

class PostProcessor {
public:
    static std::wstring GenerateFrom3D(const Solid3DEngine& model, const StockParams& stock, const PostSettings& cfg, const ToolLibrary& lib);
};
