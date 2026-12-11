#define NOMINMAX
#include "parser.h"
#include <fstream>
#include <sstream>
#include <cmath>
#include <algorithm>
#include <vector>
#include <map>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

static void AppendSegment(ToolData& out, double x1, double z1, double x2, double z2, MoveType type) {
    if (std::abs(x1 - x2) < 1e-5 && std::abs(z1 - z2) < 1e-5) return;
    ToolPath tp;
    tp.x1 = x1; tp.z1 = z1;
    tp.x2 = x2; tp.z2 = z2;
    tp.isRapid = (type == MoveType::Rapid);
    tp.moveType = type;
    out.paths.push_back(tp);

    out.minX = std::min({ out.minX, x1, x2 });
    out.maxX = std::max({ out.maxX, x1, x2 });
    out.minZ = std::min({ out.minZ, z1, z2 });
    out.maxZ = std::max({ out.maxZ, z1, z2 });
}

static void TessellateArcG18(ToolData& out, double startX_diam, double startZ, double endX_diam, double endZ,
    bool hasI, double iVal, bool hasK, double kVal, bool hasR, double rVal, MoveType type) {
    double s1 = startZ;
    double s2 = startX_diam / 2.0;
    double e1 = endZ;
    double e2 = endX_diam / 2.0;
    double c1 = s1, c2 = s2, radius = 0.0;

    if (hasI || hasK) {
        c1 = s1 + (hasK ? kVal : 0.0);
        c2 = s2 + (hasI ? iVal : 0.0);
        radius = std::hypot(s1 - c1, s2 - c2);
    }
    else if (hasR) {
        double d1 = e1 - s1, d2 = e2 - s2;
        double chordSq = d1 * d1 + d2 * d2;
        double chord = std::sqrt(chordSq);
        radius = std::abs(rVal);
        if (chord < 1e-6 || chord > 2.0 * radius + 1e-4) {
            AppendSegment(out, startX_diam, startZ, endX_diam, endZ, type);
            return;
        }
        double h = std::sqrt(std::max(0.0, radius * radius - chordSq / 4.0));
        double mid1 = (s1 + e1) / 2.0, mid2 = (s2 + e2) / 2.0;
        double nx = -d2 / chord, ny = d1 / chord;
        double sign = ((type == MoveType::ArcCCW) ^ (rVal < 0.0)) ? 1.0 : -1.0;
        c1 = mid1 + sign * h * nx;
        c2 = mid2 + sign * h * ny;
    }
    else {
        AppendSegment(out, startX_diam, startZ, endX_diam, endZ, type);
        return;
    }

    if (radius < 1e-5) { AppendSegment(out, startX_diam, startZ, endX_diam, endZ, type); return; }

    double thetaStart = std::atan2(s2 - c2, s1 - c1);
    double thetaEnd = std::atan2(e2 - c2, e1 - c1);
    double deltaTheta = thetaEnd - thetaStart;
    if (type == MoveType::ArcCW && deltaTheta >= 0.0) deltaTheta -= 2.0 * M_PI;
    if (type == MoveType::ArcCCW && deltaTheta <= 0.0) deltaTheta += 2.0 * M_PI;

    double chordTol = 0.015;
    double arg = std::max(-1.0, std::min(1.0, 1.0 - chordTol / std::max(radius, chordTol)));
    double maxStep = std::max(0.02, 2.0 * std::acos(arg));
    int numSeg = std::max(6, (int)std::ceil(std::abs(deltaTheta) / maxStep));

    double prevX = startX_diam, prevZ = startZ;
    for (int i = 1; i <= numSeg; ++i) {
        double t = (double)i / (double)numSeg;
        double th = thetaStart + t * deltaTheta;
        double curZ = (i == numSeg) ? endZ : (c1 + radius * std::cos(th));
        double curX = (i == numSeg) ? endX_diam : ((c2 + radius * std::sin(th)) * 2.0);
        AppendSegment(out, prevX, prevZ, curX, curZ, type);
        prevX = curX; prevZ = curZ;
    }
}
static ToolData ParseStream(std::wistream& stream, const StockParams& stock) {
    ToolData result;

    // Безопасная точка старта / смены инструмента (Tool Home) справа сверху над деталью
    double homeX = stock.diameter + 70.0; // В диаметре (например X130 при заготовке D60)
    double homeZ = 65.0;                  // Z = +65 мм справа от торца
    double curX = homeX;
    double curZ = homeZ;

    MoveType modalMotion = MoveType::Rapid;
    bool isIncremental = false;
    bool firstG28Skipped = false;

    std::wstring line;
    while (std::getline(stream, line)) {
        size_t c1 = line.find(L'(');
        while (c1 != std::wstring::npos) {
            size_t c2 = line.find(L')', c1);
            if (c2 != std::wstring::npos) line.erase(c1, c2 - c1 + 1);
            else { line.erase(c1); break; }
            c1 = line.find(L'(');
        }
        size_t semi = line.find(L';');
        if (semi != std::wstring::npos) line.erase(semi);
        if (line.empty()) continue;

        double targetX = curX, targetZ = curZ;
        double uVal = 0.0, wVal = 0.0;
        double iVal = 0.0, kVal = 0.0, rVal = 0.0;
        bool hasX = false, hasZ = false, hasU = false, hasW = false;
        bool hasI = false, hasK = false, hasR = false;
        bool isG28 = false;
        int gCycle = -1;

        for (size_t i = 0; i < line.size(); ) {
            wchar_t ch = towupper(line[i]);
            if (iswalpha(ch)) {
                size_t j = i + 1;
                while (j < line.size() && (iswdigit(line[j]) || line[j] == L'.' || line[j] == L'-' || line[j] == L'+')) j++;
                if (j > i + 1) {
                    double val = std::wcstod(line.substr(i + 1, j - i - 1).c_str(), nullptr);
                    int ival = (int)std::round(val);
                    if (ch == L'G') {
                        if (ival == 0) modalMotion = MoveType::Rapid;
                        else if (ival == 1) modalMotion = MoveType::Linear;
                        else if (ival == 2) modalMotion = MoveType::ArcCW;
                        else if (ival == 3) modalMotion = MoveType::ArcCCW;
                        else if (ival == 28) isG28 = true;
                        else if (ival == 70 || ival == 71 || ival == 72) gCycle = ival;
                        else if (ival == 90) isIncremental = false;
                        else if (ival == 91) isIncremental = true;
                    }
                    else if (ch == L'X') { targetX = isIncremental ? (curX + val) : val; hasX = true; }
                    else if (ch == L'Z') { targetZ = isIncremental ? (curZ + val) : val; hasZ = true; }
                    else if (ch == L'U') { uVal = val; hasU = true; }
                    else if (ch == L'W') { wVal = val; hasW = true; }
                    else if (ch == L'I') { iVal = val; hasI = true; }
                    else if (ch == L'K') { kVal = val; hasK = true; }
                    else if (ch == L'R') { rVal = val; hasR = true; }
                }
                i = j;
            }
            else {
                i++;
            }
        }

        // Строка самого заголовка цикла G71/G72/G70 не является перемещением координат
        if (gCycle != -1) continue;

        // Команда G28 U0. W0. возвращает револьверную головку в стартовую позицию Tool Home
        if (isG28) {
            if (!firstG28Skipped && std::abs(curX - homeX) < 1e-3 && std::abs(curZ - homeZ) < 1e-3) {
                firstG28Skipped = true;
                continue;
            }
            AppendSegment(result, curX, curZ, homeX, homeZ, MoveType::Rapid);
            curX = homeX;
            curZ = homeZ;
            continue;
        }

        if (hasU) { targetX = curX + uVal; hasX = true; }
        if (hasW) { targetZ = curZ + wVal; hasZ = true; }

        if (hasX || hasZ) {
            if (modalMotion == MoveType::ArcCW || modalMotion == MoveType::ArcCCW) {
                TessellateArcG18(result, curX, curZ, targetX, targetZ, hasI, iVal, hasK, kVal, hasR, rVal, modalMotion);
            }
            else {
                AppendSegment(result, curX, curZ, targetX, targetZ, modalMotion);
            }
            curX = targetX;
            curZ = targetZ;
        }
    }
    return result;
}

std::wstring GCodeParser::LoadRawText(const std::wstring& filePath) {
    std::ifstream file(filePath, std::ios::binary);
    if (!file.is_open()) return L"";
    std::string bytes((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    if (bytes.empty()) return L"";
    int len = MultiByteToWideChar(CP_UTF8, 0, bytes.c_str(), (int)bytes.size(), NULL, 0);
    std::wstring res(len, 0);
    MultiByteToWideChar(CP_UTF8, 0, bytes.c_str(), (int)bytes.size(), &res[0], len);
    return res;
}

ToolData GCodeParser::ParseFile(const std::wstring& filePath, const StockParams& stock) {
    std::wifstream file(filePath);
    if (!file.is_open()) return ToolData();
    return ParseStream(file, stock);
}

ToolData GCodeParser::ParseString(const std::wstring& gcodeText, const StockParams& stock) {
    std::wstringstream stream(gcodeText);
    return ParseStream(stream, stock);
}
