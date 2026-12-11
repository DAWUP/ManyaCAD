#pragma once
#include <string>
#include "types.h"

class GCodeParser {
public:
    static std::wstring LoadRawText(const std::wstring& filePath);
    static ToolData ParseFile(const std::wstring& filePath, const StockParams& stock = StockParams());
    static ToolData ParseString(const std::wstring& gcodeText, const StockParams& stock = StockParams());
};
