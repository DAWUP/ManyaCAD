#include "tools.h"

ToolLibrary::ToolLibrary() {
    tools = {
        { 1, 1, ToolCategory::RoughOD,   L"CNMG 120408 (Черновой 80°)",  0.8, 0.25, 1400, true,  true },
        { 2, 2, ToolCategory::FinishOD,  L"DNMG 150604 (Чистовой 55°)",  0.4, 0.15, 1800, true,  true },
        { 3, 3, ToolCategory::Grooving,  L"MGMN 300 (Канавочный 3мм)",   0.2, 0.08,  900, true,  false },
        { 4, 4, ToolCategory::Threading, L"16ER AG60 (Резьбовой 60°)",    0.1, 1.50,  800, false, false },
        { 5, 5, ToolCategory::Drilling,  L"DRILL D16.0 (Сверло тв.спл)", 8.0, 0.12, 1100, false, false },
        { 6, 6, ToolCategory::LiveMill,  L"ENDMILL D10.0 (Фреза XZC)",   5.0, 350.0,2800, false, false }
    };
}

const CncTool* ToolLibrary::GetFirstEnabled(ToolCategory cat) const {
    for (const auto& t : tools) {
        if (t.enabled && t.category == cat) return &t;
    }
    return nullptr;
}
