#define NOMINMAX
#include "fixtures.h"
#include <algorithm>

void Fixtures::DrawChuck(HDC hdc, int centerY, int chuckFaceX, double stockD, float scale, bool isDarkTheme) {
    double rStock = std::max(10.0, stockD / 2.0);
    int rStockPx = (int)(rStock * scale);
    int bodyRadiusPx = std::max(rStockPx + (int)(18.0 * scale), 36);
    int bodyWidthPx = std::max((int)(32.0 * scale), 28);
    int jawWidthPx = std::max((int)(14.0 * scale), 12);
    int jawStepPx = std::max((int)(8.0 * scale), 6);

    int chuckRight = chuckFaceX - jawWidthPx;
    int chuckLeft = chuckRight - bodyWidthPx;
    int chuckTop = centerY - bodyRadiusPx;
    int chuckBottom = centerY + bodyRadiusPx;

    HBRUSH bodyBrush = CreateSolidBrush(isDarkTheme ? RGB(48, 54, 64) : RGB(195, 202, 212));
    HBRUSH jawBrush = CreateSolidBrush(isDarkTheme ? RGB(72, 82, 96) : RGB(160, 170, 184));
    HPEN borderPen = CreatePen(PS_SOLID, 1, isDarkTheme ? RGB(105, 118, 136) : RGB(110, 120, 134));

    HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, bodyBrush);
    HPEN oldPen = (HPEN)SelectObject(hdc, borderPen);

    Rectangle(hdc, chuckLeft, chuckTop, chuckRight, chuckBottom);

    SelectObject(hdc, jawBrush);
    int topJawTop = centerY - rStockPx - jawStepPx * 2;
    int topJawBottom = centerY - rStockPx;
    Rectangle(hdc, chuckRight, topJawTop, chuckFaceX, topJawBottom);
    Rectangle(hdc, chuckRight, topJawTop - jawStepPx, chuckRight + jawWidthPx / 2, topJawTop);

    int botJawTop = centerY + rStockPx;
    int botJawBottom = centerY + rStockPx + jawStepPx * 2;
    Rectangle(hdc, chuckRight, botJawTop, chuckFaceX, botJawBottom);
    Rectangle(hdc, chuckRight, botJawBottom, chuckRight + jawWidthPx / 2, botJawBottom + jawStepPx);

    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);
    DeleteObject(bodyBrush);
    DeleteObject(jawBrush);
    DeleteObject(borderPen);
}
