#pragma once
#include <windows.h>
#include <vector>
#include "types.h"

class Renderer {
public:
    static void DrawGrid(HDC hdc, RECT rect, float zoom, float panX, float panY, bool isDarkTheme);
    static void DrawToolpath(HDC hdc, RECT rect, const std::vector<ToolPath>& paths, float zoom, float panX, float panY, bool isDarkTheme);
};
