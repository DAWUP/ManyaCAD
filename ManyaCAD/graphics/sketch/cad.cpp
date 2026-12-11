#define NOMINMAX
#include "cad.h"
#include "../fixtures.h"
#include <cmath>
#include <algorithm>
#include <cstdio>

static void ComputeTransform(RECT vp, const StockParams& stock, float zoom, float panX, float panY,
    float& outScale, float& outOffsetZ, float& outOffsetX) {
    double stockD = std::max(stock.diameter, 10.0);
    double widthZ = std::max(stock.overhang + 20.0, 20.0);
    double heightR = std::max(stockD / 2.0 + 10.0, 10.0);

    int vpW = vp.right - vp.left;
    int vpH = vp.bottom - vp.top;

    float scaleZ = (float)(vpW - 220) / (float)widthZ;
    float scaleX = (float)(vpH - 150) / (float)(heightR * 2.0);
    outScale = std::max(0.2f, std::min(scaleZ, scaleX) * zoom);

    float centerZ = (float)(-stock.overhang / 2.0);
    outOffsetZ = (vp.left + vp.right) / 2.0f - centerZ * outScale + panX;
    outOffsetX = (vp.top + vp.bottom) / 2.0f + panY;
}

static bool SnapToFeature(POINT pt, RECT vp, const StockParams& stock, float zoom, float panX, float panY,
    const std::vector<SketchPoint>& points, const std::vector<GuideLine>& guides,
    double step, double& outX, double& outZ, bool& outSnappedNode) {
    float scale, offsetZ, offsetX;
    ComputeTransform(vp, stock, zoom, panX, panY, scale, offsetZ, offsetX);

    double rawZ = (pt.x - offsetZ) / scale;
    double rawX = ((offsetX - pt.y) / scale) * 2.0;

    outZ = std::round(rawZ / step) * step;
    outX = std::max(0.0, std::round(rawX / step) * step);
    outSnappedNode = false;

    double bestDist = 14.0;

    auto tryNode = [&](double nx, double nz) {
        int px = (int)(nz * scale + offsetZ);
        int py = (int)(offsetX - (nx / 2.0) * scale);
        double d = std::hypot(pt.x - px, pt.y - py);
        if (d < bestDist) {
            bestDist = d;
            outX = nx;
            outZ = nz;
            outSnappedNode = true;
        }
        };

    tryNode(0.0, 0.0);
    tryNode(stock.diameter, 0.0);
    tryNode(stock.diameter, -stock.overhang);
    for (const auto& p : points) {
        tryNode(p.x, p.z);
    }

    if (outSnappedNode) return true;

    for (const auto& g : guides) {
        if (g.isHorizontalX) {
            int gy = (int)(offsetX - (g.value / 2.0) * scale);
            if (std::abs(pt.y - gy) < 10) {
                outX = g.value;
                outSnappedNode = true;
            }
        }
        else {
            int gx = (int)(g.value * scale + offsetZ);
            if (std::abs(pt.x - gx) < 10) {
                outZ = g.value;
                outSnappedNode = true;
            }
        }
    }
    return true;
}

void CadEngine::Clear() {
    points.clear();
    guides.clear();
}

void CadEngine::Undo() {
    if (!points.empty()) points.pop_back();
    else if (!guides.empty()) guides.pop_back();
}

void CadEngine::UpdateHover(POINT pt, RECT vp, const StockParams& stock, float zoom, float panX, float panY) {
    if (!PtInRect(&vp, pt)) {
        hasHover = false;
        snappedToNode = false;
        return;
    }
    hasHover = SnapToFeature(pt, vp, stock, zoom, panX, panY, points, guides, snapStep, hoverX, hoverZ, snappedToNode);
}

bool CadEngine::HandleClick(POINT pt, RECT vp, const StockParams& stock, float zoom, float panX, float panY) {
    double x = 0.0, z = 0.0;
    bool snap = false;
    SnapToFeature(pt, vp, stock, zoom, panX, panY, points, guides, snapStep, x, z, snap);

    if (mode == CadToolMode::GuideX) {
        guides.push_back({ true, x });
        return true;
    }
    if (mode == CadToolMode::GuideZ) {
        guides.push_back({ false, z });
        return true;
    }

    float scale, offsetZ, offsetX;
    ComputeTransform(vp, stock, zoom, panX, panY, scale, offsetZ, offsetX);

    if (mode == CadToolMode::FilletR || mode == CadToolMode::ChamferC) {
        int bestIdx = -1;
        double bestD = 18.0;
        for (int i = 0; i < (int)points.size(); ++i) {
            int px = (int)(points[i].z * scale + offsetZ);
            int py = (int)(offsetX - (points[i].x / 2.0) * scale);
            double d = std::hypot(pt.x - px, pt.y - py);
            if (d < bestD) { bestD = d; bestIdx = i; }
        }
        if (bestIdx >= 0) {
            if (mode == CadToolMode::FilletR) {
                points[bestIdx].radius = filletRadius;
                points[bestIdx].chamfer = 0.0;
            }
            else {
                points[bestIdx].chamfer = chamferSize;
                points[bestIdx].radius = 0.0;
            }
            return true;
        }
        return false;
    }

    if (!points.empty()) {
        const auto& last = points.back();
        if (std::abs(last.x - x) < 1e-4 && std::abs(last.z - z) < 1e-4) return false;
    }
    points.push_back({ x, z, 0.0, 0.0 });
    return true;
}
void CadEngine::Draw(HDC hdc, RECT vp, const AppState& state, float zoom, float panX, float panY) const {
    SaveDC(hdc);
    IntersectClipRect(hdc, vp.left, vp.top, vp.right, vp.bottom);
    SetBkMode(hdc, TRANSPARENT);

    float scale, offsetZ, offsetX;
    ComputeTransform(vp, state.stock, zoom, panX, panY, scale, offsetZ, offsetX);

    HPEN hGridPen = CreatePen(PS_SOLID, 1, state.isDarkTheme ? RGB(36, 44, 56) : RGB(228, 234, 242));
    HPEN oldPen = (HPEN)SelectObject(hdc, hGridPen);
    for (int i = -40; i <= 40; i++) {
        int gx = (int)(offsetZ + (i * 10) * scale);
        if (gx >= vp.left && gx <= vp.right) { MoveToEx(hdc, gx, vp.top, NULL); LineTo(hdc, gx, vp.bottom); }
        int gy = (int)(offsetX - (i * 10) * scale);
        if (gy >= vp.top && gy <= vp.bottom) { MoveToEx(hdc, vp.left, gy, NULL); LineTo(hdc, vp.right, gy); }
    }
    DeleteObject(hGridPen);

    int stLeft = (int)(-state.stock.overhang * scale + offsetZ);
    int stRight = (int)(offsetZ);
    int stTop = (int)(offsetX - (state.stock.diameter / 2.0) * scale);
    int stBottom = (int)(offsetX + (state.stock.diameter / 2.0) * scale);

    HPEN hStockPen = CreatePen(PS_SOLID, 1, state.isDarkTheme ? RGB(95, 130, 165) : RGB(110, 145, 185));
    SelectObject(hdc, hStockPen);
    HBRUSH oldBr = (HBRUSH)SelectObject(hdc, GetStockObject(NULL_BRUSH));
    Rectangle(hdc, stLeft, stTop, stRight, stBottom);
    SelectObject(hdc, oldBr);
    DeleteObject(hStockPen);

    HPEN hAxisPen = CreatePen(PS_DASHDOT, 1, state.isDarkTheme ? RGB(130, 145, 165) : RGB(100, 112, 128));
    SelectObject(hdc, hAxisPen);
    MoveToEx(hdc, vp.left, (int)offsetX, NULL); LineTo(hdc, vp.right, (int)offsetX);
    DeleteObject(hAxisPen);

    Fixtures::DrawChuck(hdc, (int)offsetX, stLeft, state.stock.diameter, scale, state.isDarkTheme);

    HPEN hGuidePen = CreatePen(PS_DASH, 1, RGB(65, 175, 255));
    SelectObject(hdc, hGuidePen);
    for (const auto& g : guides) {
        if (g.isHorizontalX) {
            int gy = (int)(offsetX - (g.value / 2.0) * scale);
            MoveToEx(hdc, vp.left, gy, NULL); LineTo(hdc, vp.right, gy);
        }
        else {
            int gx = (int)(g.value * scale + offsetZ);
            MoveToEx(hdc, gx, vp.top, NULL); LineTo(hdc, gx, vp.bottom);
        }
    }
    DeleteObject(hGuidePen);

    HFONT dimFont = CreateFontW(13, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
    HFONT oldFont = (HFONT)SelectObject(hdc, dimFont);

    if (points.size() >= 2) {
        std::vector<POINT> poly;
        poly.push_back({ (int)(points.front().z * scale + offsetZ), (int)offsetX });
        for (const auto& p : points) {
            poly.push_back({ (int)(p.z * scale + offsetZ), (int)(offsetX - (p.x / 2.0) * scale) });
        }
        poly.push_back({ (int)(points.back().z * scale + offsetZ), (int)offsetX });

        HBRUSH hatchBr = CreateHatchBrush(HS_BDIAGONAL, state.isDarkTheme ? RGB(38, 95, 72) : RGB(175, 225, 200));
        HPEN nullPen = CreatePen(PS_NULL, 0, 0);
        HPEN pOld = (HPEN)SelectObject(hdc, nullPen);
        HBRUSH bOld = (HBRUSH)SelectObject(hdc, hatchBr);
        SetBkColor(hdc, state.isDarkTheme ? RGB(26, 32, 40) : RGB(255, 255, 255));
        Polygon(hdc, poly.data(), (int)poly.size());
        SelectObject(hdc, bOld);
        SelectObject(hdc, pOld);
        DeleteObject(hatchBr);
        DeleteObject(nullPen);
    }

    HPEN hContPen = CreatePen(PS_SOLID, 2, RGB(46, 230, 125));
    HPEN hMirPen = CreatePen(PS_DOT, 1, state.isDarkTheme ? RGB(45, 130, 88) : RGB(115, 175, 145));
    wchar_t dimBuf[64];

    for (size_t i = 0; i < points.size(); ++i) {
        int px = (int)(points[i].z * scale + offsetZ);
        int py = (int)(offsetX - (points[i].x / 2.0) * scale);

        if (i > 0) {
            int prevPx = (int)(points[i - 1].z * scale + offsetZ);
            int prevPy = (int)(offsetX - (points[i - 1].x / 2.0) * scale);

            SelectObject(hdc, hContPen);
            MoveToEx(hdc, prevPx, prevPy, NULL);
            LineTo(hdc, px, py);

            int mPrevY = (int)(offsetX + (points[i - 1].x / 2.0) * scale);
            int mCurY = (int)(offsetX + (points[i].x / 2.0) * scale);
            SelectObject(hdc, hMirPen);
            MoveToEx(hdc, prevPx, mPrevY, NULL);
            LineTo(hdc, px, mCurY);

            double dX = std::abs(points[i].x - points[i - 1].x);
            double dZ = std::abs(points[i].z - points[i - 1].z);
            int midX = (prevPx + px) / 2;
            int midY = (prevPy + py) / 2 - 20;

            if (dX < 0.01 && dZ > 0.1) {
                swprintf_s(dimBuf, L"L%.1f (Ø%.1f)", dZ, points[i].x);
                midX -= 22;
            }
            else if (dZ < 0.01 && dX > 0.1) {
                swprintf_s(dimBuf, L"Ø%.1f", points[i].x);
                midX += 8; midY += 12;
            }
            else {
                double len = std::hypot(dX / 2.0, dZ);
                swprintf_s(dimBuf, L"L%.1f", len);
            }
            SetTextColor(hdc, state.isDarkTheme ? RGB(165, 225, 195) : RGB(20, 110, 65));
            TextOutW(hdc, midX, midY, dimBuf, (int)wcslen(dimBuf));
        }

        HBRUSH nodeBr = CreateSolidBrush(RGB(46, 230, 125));
        RECT nRc = { px - 4, py - 4, px + 4, py + 4 };
        FillRect(hdc, &nRc, nodeBr);
        DeleteObject(nodeBr);

        if (points[i].radius > 0.05 || points[i].chamfer > 0.05) {
            swprintf_s(dimBuf, points[i].radius > 0.05 ? L"R%.1f" : L"C%.1f",
                points[i].radius > 0.05 ? points[i].radius : points[i].chamfer);
            SetTextColor(hdc, RGB(255, 195, 65));
            TextOutW(hdc, px - 14, py - 34, dimBuf, (int)wcslen(dimBuf));
        }
    }
    DeleteObject(hContPen);
    DeleteObject(hMirPen);

    int zeroX = (int)offsetZ;
    int zeroY = (int)offsetX;
    HPEN penAxisX = CreatePen(PS_SOLID, 2, RGB(46, 213, 115));
    HPEN penAxisZ = CreatePen(PS_SOLID, 2, RGB(55, 160, 255));
    SelectObject(hdc, penAxisX);
    MoveToEx(hdc, zeroX, zeroY, NULL); LineTo(hdc, zeroX, zeroY - 34);
    MoveToEx(hdc, zeroX - 4, zeroY - 28, NULL); LineTo(hdc, zeroX, zeroY - 34); LineTo(hdc, zeroX + 4, zeroY - 28);
    SelectObject(hdc, penAxisZ);
    MoveToEx(hdc, zeroX, zeroY, NULL); LineTo(hdc, zeroX + 34, zeroY);
    MoveToEx(hdc, zeroX + 28, zeroY - 4, NULL); LineTo(hdc, zeroX + 34, zeroY); LineTo(hdc, zeroX + 28, zeroY + 4);
    DeleteObject(penAxisX);
    DeleteObject(penAxisZ);

    SetTextColor(hdc, RGB(46, 213, 115)); TextOutW(hdc, zeroX + 5, zeroY - 38, L"X", 1);
    SetTextColor(hdc, RGB(55, 160, 255)); TextOutW(hdc, zeroX + 38, zeroY - 8, L"Z", 1);
    SetTextColor(hdc, state.isDarkTheme ? RGB(200, 210, 225) : RGB(50, 60, 75));
    TextOutW(hdc, zeroX + 6, zeroY + 6, L"X0 Z0", 5);

    if (hasHover) {
        int hx = (int)(hoverZ * scale + offsetZ);
        int hy = (int)(offsetX - (hoverX / 2.0) * scale);

        if (mode == CadToolMode::AutoLine && !points.empty()) {
            int lx = (int)(points.back().z * scale + offsetZ);
            int ly = (int)(offsetX - (points.back().x / 2.0) * scale);
            HPEN prevPen = CreatePen(PS_DASH, 1, RGB(255, 200, 80));
            SelectObject(hdc, prevPen);
            MoveToEx(hdc, lx, ly, NULL);
            LineTo(hdc, hx, hy);
            DeleteObject(prevPen);
        }

        HPEN snapPen = CreatePen(PS_SOLID, 2, snappedToNode ? RGB(255, 195, 50) : RGB(80, 190, 255));
        SelectObject(hdc, snapPen);
        HBRUSH nullB = (HBRUSH)SelectObject(hdc, GetStockObject(NULL_BRUSH));
        int rad = snappedToNode ? 7 : 5;
        Ellipse(hdc, hx - rad, hy - rad, hx + rad, hy + rad);
        SelectObject(hdc, nullB);
        DeleteObject(snapPen);

        RECT hudRc = { hx + 14, hy - 26, hx + 158, hy - 4 };
        HBRUSH hudBr = CreateSolidBrush(state.isDarkTheme ? RGB(15, 20, 28) : RGB(240, 245, 252));
        HPEN hudPen = CreatePen(PS_SOLID, 1, snappedToNode ? RGB(255, 195, 50) : RGB(70, 85, 105));
        SelectObject(hdc, hudPen);
        HBRUSH oldHB = (HBRUSH)SelectObject(hdc, hudBr);
        RoundRect(hdc, hudRc.left, hudRc.top, hudRc.right, hudRc.bottom, 6, 6);
        SelectObject(hdc, oldHB);
        DeleteObject(hudBr);
        DeleteObject(hudPen);

        swprintf_s(dimBuf, L"X: %.2f  Z: %.2f", hoverX, hoverZ);
        SetTextColor(hdc, state.isDarkTheme ? RGB(240, 245, 252) : RGB(20, 25, 35));
        DrawTextW(hdc, dimBuf, -1, &hudRc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }

    RECT badgeRc = { vp.right - 220, vp.bottom - 34, vp.right - 14, vp.bottom - 10 };
    HBRUSH bdgBr = CreateSolidBrush(state.isDarkTheme ? RGB(18, 23, 31) : RGB(236, 242, 248));
    FillRect(hdc, &badgeRc, bdgBr);
    DeleteObject(bdgBr);
    swprintf_s(dimBuf, L"Шаг: %.1f мм | Зум: %.0f%%", snapStep, zoom * 100.0f);
    SetTextColor(hdc, state.isDarkTheme ? RGB(165, 178, 198) : RGB(65, 75, 90));
    DrawTextW(hdc, dimBuf, -1, &badgeRc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    SelectObject(hdc, oldFont);
    SelectObject(hdc, oldPen);
    DeleteObject(dimFont);
    RestoreDC(hdc, -1);
}
