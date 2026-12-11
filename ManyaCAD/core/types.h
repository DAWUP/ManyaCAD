#pragma once
#include <windows.h>
#include <vector>
#include <string>

enum class MoveType {
    Rapid = 0,
    Linear = 1,
    ArcCW = 2,
    ArcCCW = 3
};

struct ToolPath {
    double x1, z1;
    double x2, z2;
    bool isRapid;
    MoveType moveType = MoveType::Linear;
};

struct ToolData {
    std::vector<ToolPath> paths;
    double minX = 1e9, maxX = -1e9;
    double minZ = 1e9, maxZ = -1e9;
    bool isValid() const { return !paths.empty(); }
};

struct StockParams {
    double diameter = 60.0;
    double overhang = 80.0;
    int ustanov = 1;          // 1 = G54, 2 = G55, 3 = G56
    std::wstring progNum = L"0001";
};

struct AppState {
    int currentLang = 0;      // 0 = RU, 1 = EN, 2 = ZH
    bool isDarkTheme = true;
    int currentScreen = 0;    // 0 = Home, 1 = Workspace, 2 = Settings
    int activeTab = 0;        // 0 = Черчение, 1 = Инструмент, 2 = Постпроцессор, 3 = Карта
    double snapStep = 1.0;    // Шаг сетки в CAD (0.5 / 1.0 / 2.0 / 5.0 мм)
    int controllerType = 0;   // 0 = Fanuc ISO, 1 = Mazatrol / ISO
    bool useCoolant = true;   // СОЖ M8/M9 по умолчанию
    StockParams stock;
};
