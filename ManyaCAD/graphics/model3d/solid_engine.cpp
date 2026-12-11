#define NOMINMAX
#include "solid_engine.h"
#include <cmath>
#include <algorithm>
#include <cstdio>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

static Vec3D RotatePoint(Vec3D p, float yaw, float pitch) {
    double cy = std::cos(yaw), sy = std::sin(yaw);
    double x1 = p.x * cy + p.z * sy;
    double z1 = -p.x * sy + p.z * cy;
    double y1 = p.y;

    double cp = std::cos(pitch), sp = std::sin(pitch);
    double y2 = y1 * cp - z1 * sp;
    double z2 = y1 * sp + z1 * cp;
    return { x1, y2, z2 };
}

void Solid3DEngine::Clear() {
    isBuilt = false;
    refinedProfile.clear();
    features.clear();
    meshQuads.clear();
    volumeCm3 = 0.0;
    massKg = 0.0;
    stockRemovalPct = 0.0;
}

bool Solid3DEngine::BuildFromSketch(const std::vector<SketchPoint>& sketchPoints, const StockParams& stock) {
    Clear();
    if (sketchPoints.size() < 2) return false;

    for (size_t i = 0; i < sketchPoints.size(); ++i) {
        const auto& cur = sketchPoints[i];
        if (i > 0 && i + 1 < sketchPoints.size() && (cur.chamfer > 0.05 || cur.radius > 0.05)) {
            const auto& prev = sketchPoints[i - 1];
            const auto& next = sketchPoints[i + 1];

            double v1x = (prev.x - cur.x) * 0.5, v1z = prev.z - cur.z;
            double v2x = (next.x - cur.x) * 0.5, v2z = next.z - cur.z;
            double len1 = std::hypot(v1x, v1z);
            double len2 = std::hypot(v2x, v2z);

            double d = std::min({ cur.chamfer > 0.05 ? cur.chamfer : cur.radius, len1 * 0.45, len2 * 0.45 });
            if (d > 0.05 && len1 > 1e-4 && len2 > 1e-4) {
                double p1x = cur.x + (v1x / len1) * d * 2.0;
                double p1z = cur.z + (v1z / len1) * d;
                double p2x = cur.x + (v2x / len2) * d * 2.0;
                double p2z = cur.z + (v2z / len2) * d;

                if (cur.chamfer > 0.05) {
                    refinedProfile.push_back({ p1x, p1z, 0.0, 0.0 });
                    refinedProfile.push_back({ p2x, p2z, 0.0, 0.0 });
                }
                else {
                    for (int s = 0; s <= 5; ++s) {
                        double t = (double)s / 5.0;
                        double omt = 1.0 - t;
                        double bx = omt * omt * p1x + 2.0 * omt * t * cur.x + t * t * p2x;
                        double bz = omt * omt * p1z + 2.0 * omt * t * cur.z + t * t * p2z;
                        refinedProfile.push_back({ bx, bz, 0.0, 0.0 });
                    }
                }
                continue;
            }
        }
        refinedProfile.push_back(cur);
    }

    wchar_t fBuf[96];
    for (size_t i = 1; i < sketchPoints.size(); ++i) {
        const auto& a = sketchPoints[i - 1];
        const auto& b = sketchPoints[i];
        MachiningFeature feat;
        feat.startDiam = a.x;
        feat.endDiam = b.x;
        feat.startZ = a.z;
        feat.endZ = b.z;

        double dX = std::abs(b.x - a.x);
        double dZ = std::abs(b.z - a.z);

        if (dZ < 0.05 && dX > 0.05) {
            feat.kind = FeatureKind::FaceEnd;
            swprintf_s(fBuf, L"Торец Z%.1f (Ø%.1f → Ø%.1f)", b.z, a.x, b.x);
        }
        else if (dX < 0.05 && dZ > 0.05) {
            feat.kind = FeatureKind::CylinderOD;
            swprintf_s(fBuf, L"Цилиндр Ø%.1f (L%.1f мм)", b.x, dZ);
        }
        else {
            feat.kind = FeatureKind::TaperCone;
            swprintf_s(fBuf, L"Конус Ø%.1f → Ø%.1f (L%.1f)", a.x, b.x, dZ);
        }
        feat.label = fBuf;
        features.push_back(feat);

        if (b.chamfer > 0.05) {
            MachiningFeature ch;
            ch.kind = FeatureKind::Chamfer;
            ch.startDiam = b.x; ch.endDiam = b.x;
            ch.startZ = b.z; ch.endZ = b.z;
            ch.cornerParam = b.chamfer;
            swprintf_s(fBuf, L"Фаска C%.1f×45° на Ø%.1f", b.chamfer, b.x);
            ch.label = fBuf;
            features.push_back(ch);
        }
        else if (b.radius > 0.05) {
            MachiningFeature fl;
            fl.kind = FeatureKind::Fillet;
            fl.startDiam = b.x; fl.endDiam = b.x;
            fl.startZ = b.z; fl.endZ = b.z;
            fl.cornerParam = b.radius;
            swprintf_s(fBuf, L"Галтель R%.1f на Ø%.1f", b.radius, b.x);
            fl.label = fBuf;
            features.push_back(fl);
        }
    }

    double volMm3 = 0.0;
    for (size_t i = 1; i < refinedProfile.size(); ++i) {
        double r1 = refinedProfile[i - 1].x * 0.5;
        double r2 = refinedProfile[i].x * 0.5;
        double dz = std::abs(refinedProfile[i].z - refinedProfile[i - 1].z);
        volMm3 += (M_PI * dz / 3.0) * (r1 * r1 + r1 * r2 + r2 * r2);
    }
    volumeCm3 = volMm3 / 1000.0;
    massKg = volumeCm3 * 0.00785;

    double stockVolMm3 = M_PI * (stock.diameter * 0.5) * (stock.diameter * 0.5) * stock.overhang;
    if (stockVolMm3 > 1.0) {
        stockRemovalPct = std::max(0.0, std::min(99.0, (1.0 - volMm3 / stockVolMm3) * 100.0));
    }

    const int slices = 36;
    for (int s = 0; s < slices; ++s) {
        double a0 = (2.0 * M_PI * s) / slices;
        double a1 = (2.0 * M_PI * (s + 1)) / slices;
        double c0 = std::cos(a0), s0 = std::sin(a0);
        double c1 = std::cos(a1), s1 = std::sin(a1);

        for (size_t i = 1; i < refinedProfile.size(); ++i) {
            double rA = refinedProfile[i - 1].x * 0.5;
            double zA = refinedProfile[i - 1].z;
            double rB = refinedProfile[i].x * 0.5;
            double zB = refinedProfile[i].z;

            Quad3D q;
            q.v[0] = { rA * s0, rA * c0, zA };
            q.v[1] = { rA * s1, rA * c1, zA };
            q.v[2] = { rB * s1, rB * c1, zB };
            q.v[3] = { rB * s0, rB * c0, zB };
            q.isCap = false;
            meshQuads.push_back(q);
        }

        if (refinedProfile.front().x > 0.1) {
            double r0 = refinedProfile.front().x * 0.5;
            double z0 = refinedProfile.front().z;
            Quad3D capR;
            capR.v[0] = { 0.0, 0.0, z0 };
            capR.v[1] = { r0 * s0, r0 * c0, z0 };
            capR.v[2] = { r0 * s1, r0 * c1, z0 };
            capR.v[3] = { 0.0, 0.0, z0 };
            capR.isCap = true;
            meshQuads.push_back(capR);
        }
        if (refinedProfile.back().x > 0.1) {
            double rL = refinedProfile.back().x * 0.5;
            double zL = refinedProfile.back().z;
            Quad3D capL;
            capL.v[0] = { 0.0, 0.0, zL };
            capL.v[1] = { rL * s1, rL * c1, zL };
            capL.v[2] = { rL * s0, rL * c0, zL };
            capL.v[3] = { 0.0, 0.0, zL };
            capL.isCap = true;
            meshQuads.push_back(capL);
        }
    }

    isBuilt = true;
    return true;
}
void Solid3DEngine::Draw3D(HDC hdc, RECT vp, const AppState& state, float zoom, float panX, float panY) const {
    SaveDC(hdc);
    IntersectClipRect(hdc, vp.left, vp.top, vp.right, vp.bottom);
    SetBkMode(hdc, TRANSPARENT);

    int vpW = vp.right - vp.left;
    int vpH = vp.bottom - vp.top;
    float cx = (vp.left + vp.right) * 0.5f + panX;
    float cy = (vp.top + vp.bottom) * 0.5f + panY;
    float scale = std::max(1.2f, std::min(vpW, vpH) / 160.0f * zoom);

    HPEN gridPen = CreatePen(PS_SOLID, 1, state.isDarkTheme ? RGB(34, 42, 54) : RGB(226, 232, 240));
    HPEN oldPen = (HPEN)SelectObject(hdc, gridPen);
    for (int g = -60; g <= 60; g += 15) {
        Vec3D a1 = RotatePoint({ (double)g, -35.0, -90.0 }, yaw, pitch);
        Vec3D a2 = RotatePoint({ (double)g, -35.0,  30.0 }, yaw, pitch);
        MoveToEx(hdc, (int)(cx + a1.x * scale), (int)(cy - a1.y * scale), NULL);
        LineTo(hdc, (int)(cx + a2.x * scale), (int)(cy - a2.y * scale));
    }
    DeleteObject(gridPen);

    if (!isBuilt || meshQuads.empty()) {
        HFONT msgFont = CreateFontW(18, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
        HFONT oldF = (HFONT)SelectObject(hdc, msgFont);
        SetTextColor(hdc, state.isDarkTheme ? RGB(160, 175, 195) : RGB(80, 90, 105));
        DrawTextW(hdc, L"Постройте контур в режиме «2D Эскиз» и нажмите «1. Построить 3D-модель»", -1, &vp, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        SelectObject(hdc, oldF);
        DeleteObject(msgFont);
        SelectObject(hdc, oldPen);
        RestoreDC(hdc, -1);
        return;
    }

    struct RenderQuad {
        POINT pts[4];
        double depth;
        double light;
        bool isCap;
    };
    std::vector<RenderQuad> sorted;
    sorted.reserve(meshQuads.size());

    double zMid = -state.stock.overhang * 0.5;
    for (const auto& q : meshQuads) {
        Vec3D rv[4];
        int vCount = q.isCap ? 3 : 4;
        double avgZ = 0.0;
        for (int k = 0; k < 4; ++k) {
            Vec3D shifted = { q.v[k].x, q.v[k].y, q.v[k].z - zMid };
            rv[k] = RotatePoint(shifted, yaw, pitch);
            if (k < vCount) avgZ += rv[k].z;
        }
        avgZ /= (double)vCount;

        Vec3D e1 = { rv[1].x - rv[0].x, rv[1].y - rv[0].y, rv[1].z - rv[0].z };
        Vec3D e2 = { rv[2].x - rv[0].x, rv[2].y - rv[0].y, rv[2].z - rv[0].z };
        Vec3D n = { e1.y * e2.z - e1.z * e2.y, e1.z * e2.x - e1.x * e2.z, e1.x * e2.y - e1.y * e2.x };
        double nLen = std::hypot(std::hypot(n.x, n.y), n.z);
        double shade = 0.55;
        if (nLen > 1e-6) {
            if (n.z < -0.02) continue;
            double ndotl = (-0.4 * n.x + 0.7 * n.y + 0.6 * n.z) / nLen;
            shade = std::max(0.30, std::min(1.0, 0.55 + 0.45 * ndotl));
        }

        RenderQuad rq;
        rq.depth = avgZ;
        rq.light = shade;
        rq.isCap = q.isCap;
        for (int k = 0; k < 4; ++k) {
            rq.pts[k].x = (LONG)(cx + rv[k].x * scale);
            rq.pts[k].y = (LONG)(cy - rv[k].y * scale);
        }
        sorted.push_back(rq);
    }

    std::sort(sorted.begin(), sorted.end(), [](const RenderQuad& a, const RenderQuad& b) {
        return a.depth < b.depth;
        });

    for (const auto& rq : sorted) {
        int r = rq.isCap ? (int)(55 * rq.light) : (int)(48 * rq.light);
        int g = rq.isCap ? (int)(175 * rq.light) : (int)(210 * rq.light);
        int b = rq.isCap ? (int)(220 * rq.light) : (int)(145 * rq.light);

        COLORREF fillCol = RGB(r, g, b);
        COLORREF edgeCol = rq.isCap ? fillCol : RGB((int)(r * 0.78), (int)(g * 0.78), (int)(b * 0.78));

        HBRUSH faceBr = CreateSolidBrush(fillCol);
        HPEN edgePn = CreatePen(PS_SOLID, 1, edgeCol);
        SelectObject(hdc, edgePn);
        HBRUSH oldB = (HBRUSH)SelectObject(hdc, faceBr);
        Polygon(hdc, rq.pts, rq.isCap ? 3 : 4);
        SelectObject(hdc, oldB);
        DeleteObject(faceBr);
        DeleteObject(edgePn);
    }

    HPEN stockPen = CreatePen(PS_DOT, 1, state.isDarkTheme ? RGB(105, 145, 190) : RGB(90, 125, 170));
    SelectObject(hdc, stockPen);
    double sr = state.stock.diameter * 0.5;
    for (int s = 0; s < 24; ++s) {
        double a0 = (2.0 * M_PI * s) / 24.0;
        double a1 = (2.0 * M_PI * (s + 1)) / 24.0;
        Vec3D pR0 = RotatePoint({ sr * std::sin(a0), sr * std::cos(a0), 0.0 - zMid }, yaw, pitch);
        Vec3D pR1 = RotatePoint({ sr * std::sin(a1), sr * std::cos(a1), 0.0 - zMid }, yaw, pitch);
        MoveToEx(hdc, (int)(cx + pR0.x * scale), (int)(cy - pR0.y * scale), NULL);
        LineTo(hdc, (int)(cx + pR1.x * scale), (int)(cy - pR1.y * scale));

        Vec3D pL0 = RotatePoint({ sr * std::sin(a0), sr * std::cos(a0), -state.stock.overhang - zMid }, yaw, pitch);
        Vec3D pL1 = RotatePoint({ sr * std::sin(a1), sr * std::cos(a1), -state.stock.overhang - zMid }, yaw, pitch);
        MoveToEx(hdc, (int)(cx + pL0.x * scale), (int)(cy - pL0.y * scale), NULL);
        LineTo(hdc, (int)(cx + pL1.x * scale), (int)(cy - pL1.y * scale));
    }
    DeleteObject(stockPen);

    Vec3D o0 = RotatePoint({ 0.0, 0.0, 0.0 - zMid }, yaw, pitch);
    Vec3D ox = RotatePoint({ 0.0, 26.0, 0.0 - zMid }, yaw, pitch);
    Vec3D oz = RotatePoint({ 0.0, 0.0, 26.0 - zMid }, yaw, pitch);
    int ox0 = (int)(cx + o0.x * scale), oy0 = (int)(cy - o0.y * scale);

    HPEN px = CreatePen(PS_SOLID, 2, RGB(46, 213, 115));
    SelectObject(hdc, px);
    MoveToEx(hdc, ox0, oy0, NULL); LineTo(hdc, (int)(cx + ox.x * scale), (int)(cy - ox.y * scale));
    DeleteObject(px);

    HPEN pz = CreatePen(PS_SOLID, 2, RGB(55, 160, 255));
    SelectObject(hdc, pz);
    MoveToEx(hdc, ox0, oy0, NULL); LineTo(hdc, (int)(cx + oz.x * scale), (int)(cy - oz.y * scale));
    DeleteObject(pz);

    HFONT hdrF = CreateFontW(14, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
    HFONT txtF = CreateFontW(13, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
    HFONT oldF = (HFONT)SelectObject(hdc, hdrF);

    int cardH = std::min(340, 86 + (int)features.size() * 20);
    RECT infoRc = { vp.left + 14, vp.top + 14, vp.left + 295, vp.top + 14 + cardH };
    HBRUSH cBr = CreateSolidBrush(state.isDarkTheme ? RGB(16, 21, 29) : RGB(242, 246, 252));
    HPEN cPn = CreatePen(PS_SOLID, 1, RGB(46, 213, 115));
    SelectObject(hdc, cPn);
    HBRUSH oldCB = (HBRUSH)SelectObject(hdc, cBr);
    RoundRect(hdc, infoRc.left, infoRc.top, infoRc.right, infoRc.bottom, 8, 8);
    SelectObject(hdc, oldCB);
    DeleteObject(cBr);
    DeleteObject(cPn);

    SetTextColor(hdc, RGB(46, 213, 115));
    TextOutW(hdc, infoRc.left + 12, infoRc.top + 10, L"3D ТВЕРДОТЕЛЬНАЯ МОДЕЛЬ", 23);

    SelectObject(hdc, txtF);
    wchar_t buf[128];
    swprintf_s(buf, L"Объём: %.2f см³ | Масса: %.3f кг", volumeCm3, massKg);
    SetTextColor(hdc, state.isDarkTheme ? RGB(220, 230, 245) : RGB(30, 40, 55));
    TextOutW(hdc, infoRc.left + 12, infoRc.top + 32, buf, (int)wcslen(buf));

    swprintf_s(buf, L"Съём припуска: %.1f%% (Элементов: %d)", stockRemovalPct, (int)features.size());
    SetTextColor(hdc, state.isDarkTheme ? RGB(150, 175, 200) : RGB(75, 90, 110));
    TextOutW(hdc, infoRc.left + 12, infoRc.top + 50, buf, (int)wcslen(buf));

    int fy = infoRc.top + 74;
    for (size_t i = 0; i < features.size() && fy < infoRc.bottom - 18; ++i) {
        swprintf_s(buf, L"• %s", features[i].label.c_str());
        SetTextColor(hdc, state.isDarkTheme ? RGB(195, 215, 235) : RGB(35, 45, 60));
        TextOutW(hdc, infoRc.left + 12, fy, buf, (int)wcslen(buf));
        fy += 20;
    }

    RECT hintRc = { vp.right - 290, vp.bottom - 34, vp.right - 14, vp.bottom - 10 };
    HBRUSH hBr = CreateSolidBrush(state.isDarkTheme ? RGB(18, 23, 31) : RGB(236, 242, 248));
    FillRect(hdc, &hintRc, hBr);
    DeleteObject(hBr);
    SetTextColor(hdc, state.isDarkTheme ? RGB(165, 178, 198) : RGB(65, 75, 90));
    DrawTextW(hdc, L"ЛКМ + движение: вращать 3D | Колесо: зум", -1, &hintRc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    SelectObject(hdc, oldF);
    DeleteObject(hdrF);
    DeleteObject(txtF);
    SelectObject(hdc, oldPen);
    RestoreDC(hdc, -1);
}
