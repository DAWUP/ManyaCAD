#pragma once
#include <string>
#include <vector>

enum class ToolCategory {
    RoughOD = 0,
    FinishOD = 1,
    Grooving = 2,
    Threading = 3,
    Drilling = 4,
    LiveMill = 5
};

struct CncTool {
    int slot = 1;
    int offset = 1;
    ToolCategory category = ToolCategory::RoughOD;
    std::wstring name;
    double noseRadius = 0.8;
    double feedRate = 0.25;
    int spindleRpm = 1400;
    bool dirM04 = true;
    bool enabled = true;
};

class ToolLibrary {
public:
    std::vector<CncTool> tools;
    int selectedIndex = 0;

    ToolLibrary();
    const CncTool* GetFirstEnabled(ToolCategory cat) const;
};
