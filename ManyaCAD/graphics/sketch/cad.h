#pragma once
#include <windows.h>
#include <vector>
#include <string>
#include "sketch_types.h"
#include "../../core/types.h"

class CadEngine {
public:
    std::vector<SketchPoint> points;
    std::vector<GuideLine> guides;
    CadToolMode mode = CadToolMode::AutoLine;

    double filletRadius = 2.0;
    double chamferSize = 2.0;
    double snapStep = 1.0;

    bool hasHover = false;
    bool snappedToNode = false;
    double hoverX = 0.0;
    double hoverZ = 0.0;

    void Clear();
    void Undo();
    bool HandleClick(POINT pt, RECT vp, const StockParams& stock, float zoom, float panX, float panY);
    void UpdateHover(POINT pt, RECT vp, const StockParams& stock, float zoom, float panX, float panY);
    void Draw(HDC hdc, RECT vp, const AppState& state, float zoom, float panX, float panY) const;
};
