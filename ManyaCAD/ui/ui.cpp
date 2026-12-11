#define NOMINMAX
#include "ui.h"
#include "fixtures.h"
#include "i18n.h"
#include <algorithm>
#include <cmath>
#include <string>
#include <cstdio>

HFONT UI::GetFont(int size, bool bold) {
    const wchar_t* fontName = L"Segoe UI";
    if (GetFileAttributesW(L"C:\\Windows\\Fonts\\msyh.ttc") != INVALID_FILE_ATTRIBUTES) {
        fontName = L"Microsoft YaHei";
    }
    return CreateFontW(size, 0, 0, 0, bold ? FW_BOLD : FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, fontName);
}

void UI::DrawTopBar(HDC hdc, RECT rect, const AppState& state, UIHitboxes& outRects) {
    HBRUSH bgBrush = CreateSolidBrush(state.isDarkTheme ? RGB(18, 22, 28) : RGB(242, 245, 249));
    RECT topRect = { 0, 0, rect.right, 56 };
    FillRect(hdc, &topRect, bgBrush);
    DeleteObject(bgBrush);

    HPEN hPen = CreatePen(PS_SOLID, 1, state.isDarkTheme ? RGB(45, 54, 68) : RGB(205, 212, 222));
    HPEN oldLinePen = (HPEN)SelectObject(hdc, hPen);
    MoveToEx(hdc, 0, 56, NULL);
    LineTo(hdc, rect.right, 56);
    SelectObject(hdc, oldLinePen);
    DeleteObject(hPen);

    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, state.isDarkTheme ? RGB(46, 213, 115) : RGB(16, 145, 72));
    HFONT titleFont = GetFont(22, true);
    HFONT hOldFont = (HFONT)SelectObject(hdc, titleFont);
    TextOutW(hdc, 20, 16, L"Manya CAD/CAM", 13);

    int navX = 210, navY = 13, navSize = 30;
    outRects.backBtn = { navX, navY, navX + navSize, navY + navSize };
    outRects.forwardBtn = { navX + navSize + 6, navY, navX + navSize * 2 + 6, navY + navSize };

    HFONT navFont = GetFont(18, true);
    SelectObject(hdc, navFont);
    SetTextColor(hdc, state.isDarkTheme ? RGB(210, 218, 230) : RGB(45, 52, 64));

    HBRUSH btnBg = CreateSolidBrush(state.isDarkTheme ? RGB(28, 34, 44) : RGB(255, 255, 255));
    HPEN btnPen = CreatePen(PS_SOLID, 1, state.isDarkTheme ? RGB(60, 72, 90) : RGB(190, 198, 210));
    HPEN hOldPen = (HPEN)SelectObject(hdc, btnPen);
    HBRUSH hOldBrush = (HBRUSH)SelectObject(hdc, btnBg);
    RoundRect(hdc, outRects.backBtn.left, outRects.backBtn.top, outRects.backBtn.right, outRects.backBtn.bottom, 6, 6);
    RoundRect(hdc, outRects.forwardBtn.left, outRects.forwardBtn.top, outRects.forwardBtn.right, outRects.forwardBtn.bottom, 6, 6);
    SelectObject(hdc, hOldBrush);
    SelectObject(hdc, hOldPen);
    DeleteObject(btnBg);
    DeleteObject(btnPen);

    DrawTextW(hdc, L"<", 1, &outRects.backBtn, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    DrawTextW(hdc, L">", 1, &outRects.forwardBtn, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    SelectObject(hdc, hOldFont);
    DeleteObject(titleFont);
    DeleteObject(navFont);
}
void UI::DrawHomeScreen(HDC hdc, RECT rect, const AppState& state, UIHitboxes& outRects) {
    HBRUSH bgBrush = CreateSolidBrush(state.isDarkTheme ? RGB(24, 29, 37) : RGB(248, 250, 252));
    RECT workRect = { 0, 56, rect.right, rect.bottom };
    FillRect(hdc, &workRect, bgBrush);
    DeleteObject(bgBrush);

    SetBkMode(hdc, TRANSPARENT);
    HFONT hdrFont = GetFont(30, true);
    HFONT subFont = GetFont(15, false);
    HFONT cardTitleFont = GetFont(19, true);
    HFONT cardDescFont = GetFont(14, false);

    HFONT hOldFont = (HFONT)SelectObject(hdc, hdrFont);
    SetTextColor(hdc, state.isDarkTheme ? RGB(240, 244, 250) : RGB(20, 25, 34));
    const wchar_t* title = I18n::Tr(state.currentLang, "home_title");
    TextOutW(hdc, 44, 78, title, (int)wcslen(title));

    SelectObject(hdc, subFont);
    SetTextColor(hdc, state.isDarkTheme ? RGB(150, 162, 180) : RGB(95, 106, 122));
    const wchar_t* sub = I18n::Tr(state.currentLang, "home_sub");
    TextOutW(hdc, 44, 116, sub, (int)wcslen(sub));

    int margin = 44, gap = 20;
    int availW = std::max(720, (int)(rect.right - margin * 2));
    int cardW = (availW - gap * 2) / 3;
    int cardH = 165, startY = 156;

    const char* tKeys[3] = { "card_new", "card_open", "card_cfg" };
    const char* dKeys[3] = { "card_new_d", "card_open_d", "card_cfg_d" };
    COLORREF accents[3] = { RGB(46, 213, 115), RGB(55, 160, 255), RGB(255, 175, 64) };

    for (int i = 0; i < 3; i++) {
        int cx = margin + i * (cardW + gap);
        RECT r = { cx, startY, cx + cardW, startY + cardH };
        if (i == 0) outRects.newProject = r;
        if (i == 1) outRects.openFile = r;
        if (i == 2) outRects.settings = r;

        HBRUSH cardBrush = CreateSolidBrush(state.isDarkTheme ? RGB(33, 40, 52) : RGB(255, 255, 255));
        HPEN cardPen = CreatePen(PS_SOLID, 1, state.isDarkTheme ? RGB(58, 68, 86) : RGB(210, 218, 228));
        HPEN hOldPen = (HPEN)SelectObject(hdc, cardPen);
        HBRUSH hOldBrush = (HBRUSH)SelectObject(hdc, cardBrush);
        RoundRect(hdc, cx, startY, cx + cardW, startY + cardH, 12, 12);
        SelectObject(hdc, hOldBrush);
        SelectObject(hdc, hOldPen);
        DeleteObject(cardBrush);
        DeleteObject(cardPen);

        HBRUSH accBrush = CreateSolidBrush(accents[i]);
        RECT accRect = { cx + 18, startY + 18, cx + 54, startY + 23 };
        FillRect(hdc, &accRect, accBrush);
        DeleteObject(accBrush);

        SelectObject(hdc, cardTitleFont);
        SetTextColor(hdc, state.isDarkTheme ? RGB(242, 246, 252) : RGB(22, 28, 38));
        const wchar_t* ct = I18n::Tr(state.currentLang, tKeys[i]);
        TextOutW(hdc, cx + 18, startY + 36, ct, (int)wcslen(ct));

        SelectObject(hdc, cardDescFont);
        SetTextColor(hdc, state.isDarkTheme ? RGB(160, 172, 190) : RGB(90, 100, 116));
        RECT descRect = { cx + 18, startY + 72, cx + cardW - 18, startY + cardH - 16 };
        DrawTextW(hdc, I18n::Tr(state.currentLang, dKeys[i]), -1, &descRect, DT_LEFT | DT_WORDBREAK);
    }

    int infoY = startY + cardH + 24;
    int infoH = std::max(140, (int)(rect.bottom - infoY - 36));
    RECT infoRect = { margin, infoY, margin + availW, infoY + infoH };
    HBRUSH infoBrush = CreateSolidBrush(state.isDarkTheme ? RGB(30, 36, 46) : RGB(255, 255, 255));
    HPEN infoPen = CreatePen(PS_SOLID, 1, state.isDarkTheme ? RGB(54, 64, 80) : RGB(210, 218, 228));
    HPEN oldIP = (HPEN)SelectObject(hdc, infoPen);
    HBRUSH oldIB = (HBRUSH)SelectObject(hdc, infoBrush);
    RoundRect(hdc, infoRect.left, infoRect.top, infoRect.right, infoRect.bottom, 12, 12);
    SelectObject(hdc, oldIB);
    SelectObject(hdc, oldIP);
    DeleteObject(infoBrush);
    DeleteObject(infoPen);

    SelectObject(hdc, cardTitleFont);
    SetTextColor(hdc, state.isDarkTheme ? RGB(46, 213, 115) : RGB(16, 145, 72));
    TextOutW(hdc, margin + 22, infoY + 18, L"Fanuc ISO (0i-TF / 31i-B)  •  Mazatrol / ISO  •  Turn-Mill XZC", 63);

    SelectObject(hdc, cardDescFont);
    SetTextColor(hdc, state.isDarkTheme ? RGB(175, 186, 204) : RGB(80, 90, 106));
    RECT specRc = { margin + 22, infoY + 52, margin + availW - 22, infoY + infoH - 16 };
    DrawTextW(hdc, I18n::Tr(state.currentLang, "home_specs"), -1, &specRc, DT_LEFT | DT_WORDBREAK);

    SelectObject(hdc, hOldFont);
    DeleteObject(hdrFont);
    DeleteObject(subFont);
    DeleteObject(cardTitleFont);
    DeleteObject(cardDescFont);
}
void UI::DrawSettingsScreen(HDC hdc, RECT rect, const AppState& state, bool autoCheckUpd, const std::wstring& updStatus, bool updReady, UIHitboxes& outRects) {
    HBRUSH bgBrush = CreateSolidBrush(state.isDarkTheme ? RGB(24, 29, 37) : RGB(248, 250, 252));
    RECT workRect = { 0, 56, rect.right, rect.bottom };
    FillRect(hdc, &workRect, bgBrush);
    DeleteObject(bgBrush);

    SetBkMode(hdc, TRANSPARENT);
    HFONT hdrFont = GetFont(28, true);
    HFONT subFont = GetFont(15, false);
    HFONT secFont = GetFont(18, true);
    HFONT txtFont = GetFont(14, false);

    HFONT hOldFont = (HFONT)SelectObject(hdc, hdrFont);
    SetTextColor(hdc, state.isDarkTheme ? RGB(240, 244, 250) : RGB(20, 25, 34));
    const wchar_t* title = I18n::Tr(state.currentLang, "cfg_title");
    TextOutW(hdc, 44, 76, title, (int)wcslen(title));

    SelectObject(hdc, subFont);
    SetTextColor(hdc, state.isDarkTheme ? RGB(150, 162, 180) : RGB(95, 106, 122));
    const wchar_t* sub = I18n::Tr(state.currentLang, "cfg_sub");
    TextOutW(hdc, 44, 112, sub, (int)wcslen(sub));

    outRects.cfgBackHome = { rect.right - 240, 78, rect.right - 44, 114 };
    HBRUSH backBr = CreateSolidBrush(state.isDarkTheme ? RGB(38, 47, 60) : RGB(224, 230, 240));
    FillRect(hdc, &outRects.cfgBackHome, backBr);
    DeleteObject(backBr);
    SelectObject(hdc, txtFont);
    SetTextColor(hdc, state.isDarkTheme ? RGB(235, 240, 248) : RGB(20, 25, 35));
    DrawTextW(hdc, I18n::Tr(state.currentLang, "cfg_back"), -1, &outRects.cfgBackHome, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    int margin = 44, gap = 20;
    int availW = std::max(780, (int)(rect.right - margin * 2));
    int cardW = (availW - gap * 2) / 3;
    int cardH = 265, startY = 152;

    const char* secKeys[3] = { "cfg_sec_ui", "cfg_sec_cad", "cfg_sec_cnc" };
    for (int i = 0; i < 3; i++) {
        int cx = margin + i * (cardW + gap);
        HBRUSH cardBrush = CreateSolidBrush(state.isDarkTheme ? RGB(33, 40, 52) : RGB(255, 255, 255));
        HPEN cardPen = CreatePen(PS_SOLID, 1, state.isDarkTheme ? RGB(58, 68, 86) : RGB(210, 218, 228));
        HPEN oldP = (HPEN)SelectObject(hdc, cardPen);
        HBRUSH oldB = (HBRUSH)SelectObject(hdc, cardBrush);
        RoundRect(hdc, cx, startY, cx + cardW, startY + cardH, 12, 12);
        SelectObject(hdc, oldB);
        SelectObject(hdc, oldP);
        DeleteObject(cardBrush);
        DeleteObject(cardPen);

        SelectObject(hdc, secFont);
        SetTextColor(hdc, state.isDarkTheme ? RGB(46, 213, 115) : RGB(16, 145, 72));
        const wchar_t* st = I18n::Tr(state.currentLang, secKeys[i]);
        TextOutW(hdc, cx + 20, startY + 18, st, (int)wcslen(st));
    }

    auto drawBtn = [&](RECT r, const wchar_t* txt, bool active) {
        HBRUSH br = CreateSolidBrush(active
            ? RGB(32, 175, 92)
            : (state.isDarkTheme ? RGB(44, 54, 68) : RGB(226, 232, 240)));
        FillRect(hdc, &r, br);
        DeleteObject(br);
        SetTextColor(hdc, active ? RGB(255, 255, 255) : (state.isDarkTheme ? RGB(230, 236, 246) : RGB(25, 30, 40)));
        DrawTextW(hdc, txt, -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        };

    SelectObject(hdc, txtFont);
    COLORREF lblCol = state.isDarkTheme ? RGB(175, 186, 204) : RGB(75, 85, 100);

    int c1 = margin + 20, w1 = cardW - 40;
    SetTextColor(hdc, lblCol);
    TextOutW(hdc, c1, startY + 58, I18n::Tr(state.currentLang, "cfg_theme"), (int)wcslen(I18n::Tr(state.currentLang, "cfg_theme")));
    outRects.cfgThemeDark = { c1, startY + 82, c1 + w1 / 2 - 4, startY + 114 };
    outRects.cfgThemeLight = { c1 + w1 / 2 + 4, startY + 82, c1 + w1, startY + 114 };
    drawBtn(outRects.cfgThemeDark, I18n::Tr(state.currentLang, "cfg_dark"), state.isDarkTheme);
    drawBtn(outRects.cfgThemeLight, I18n::Tr(state.currentLang, "cfg_light"), !state.isDarkTheme);

    SetTextColor(hdc, lblCol);
    TextOutW(hdc, c1, startY + 132, I18n::Tr(state.currentLang, "cfg_lang"), (int)wcslen(I18n::Tr(state.currentLang, "cfg_lang")));
    int lw = (w1 - 12) / 3;
    outRects.cfgLangRu = { c1, startY + 156, c1 + lw, startY + 188 };
    outRects.cfgLangEn = { c1 + lw + 6, startY + 156, c1 + lw * 2 + 6, startY + 188 };
    outRects.cfgLangZh = { c1 + (lw + 6) * 2, startY + 156, c1 + w1, startY + 188 };
    drawBtn(outRects.cfgLangRu, L"Русский", state.currentLang == 0);
    drawBtn(outRects.cfgLangEn, L"English", state.currentLang == 1);
    drawBtn(outRects.cfgLangZh, L"中文", state.currentLang == 2);

    int c2 = margin + cardW + gap + 20, w2 = cardW - 40;
    wchar_t buf[64];

    SetTextColor(hdc, lblCol);
    TextOutW(hdc, c2, startY + 58, I18n::Tr(state.currentLang, "cfg_stock_d"), (int)wcslen(I18n::Tr(state.currentLang, "cfg_stock_d")));
    outRects.cfgDMinus = { c2, startY + 82, c2 + 38, startY + 112 };
    outRects.cfgDPlus = { c2 + w2 - 38, startY + 82, c2 + w2, startY + 112 };
    drawBtn(outRects.cfgDMinus, L"-", false);
    drawBtn(outRects.cfgDPlus, L"+", false);
    RECT dValRc = { c2 + 42, startY + 82, c2 + w2 - 42, startY + 112 };
    SetTextColor(hdc, state.isDarkTheme ? RGB(240, 244, 250) : RGB(20, 25, 34));
    swprintf_s(buf, L"%.1f mm", state.stock.diameter);
    DrawTextW(hdc, buf, -1, &dValRc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    SetTextColor(hdc, lblCol);
    TextOutW(hdc, c2, startY + 124, I18n::Tr(state.currentLang, "cfg_stock_l"), (int)wcslen(I18n::Tr(state.currentLang, "cfg_stock_l")));
    outRects.cfgLMinus = { c2, startY + 148, c2 + 38, startY + 178 };
    outRects.cfgLPlus = { c2 + w2 - 38, startY + 148, c2 + w2, startY + 178 };
    drawBtn(outRects.cfgLMinus, L"-", false);
    drawBtn(outRects.cfgLPlus, L"+", false);
    RECT lValRc = { c2 + 42, startY + 148, c2 + w2 - 42, startY + 178 };
    SetTextColor(hdc, state.isDarkTheme ? RGB(240, 244, 250) : RGB(20, 25, 34));
    swprintf_s(buf, L"%.1f mm", state.stock.overhang);
    DrawTextW(hdc, buf, -1, &lValRc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    SetTextColor(hdc, lblCol);
    TextOutW(hdc, c2, startY + 190, I18n::Tr(state.currentLang, "cfg_snap"), (int)wcslen(I18n::Tr(state.currentLang, "cfg_snap")));
    outRects.cfgSnapStep = { c2, startY + 214, c2 + w2, startY + 244 };
    swprintf_s(buf, L"%.1f mm", state.snapStep);
    drawBtn(outRects.cfgSnapStep, buf, false);

    int c3 = margin + (cardW + gap) * 2 + 20, w3 = cardW - 40;
    SetTextColor(hdc, lblCol);
    TextOutW(hdc, c3, startY + 58, I18n::Tr(state.currentLang, "cfg_ctrl"), (int)wcslen(I18n::Tr(state.currentLang, "cfg_ctrl")));
    outRects.cfgCtrlFanuc = { c3, startY + 82, c3 + w3 / 2 - 4, startY + 114 };
    outRects.cfgCtrlMazak = { c3 + w3 / 2 + 4, startY + 82, c3 + w3, startY + 114 };
    drawBtn(outRects.cfgCtrlFanuc, L"Fanuc ISO", state.controllerType == 0);
    drawBtn(outRects.cfgCtrlMazak, L"Mazatrol", state.controllerType == 1);

    SetTextColor(hdc, lblCol);
    TextOutW(hdc, c3, startY + 128, I18n::Tr(state.currentLang, "cfg_wcs"), (int)wcslen(I18n::Tr(state.currentLang, "cfg_wcs")));
    outRects.cfgWcsCycle = { c3, startY + 152, c3 + w3, startY + 182 };
    swprintf_s(buf, L"G%d", 53 + state.stock.ustanov);
    drawBtn(outRects.cfgWcsCycle, buf, false);

    SetTextColor(hdc, lblCol);
    TextOutW(hdc, c3, startY + 192, I18n::Tr(state.currentLang, "cfg_coolant"), (int)wcslen(I18n::Tr(state.currentLang, "cfg_coolant")));
    outRects.cfgCoolantToggle = { c3, startY + 216, c3 + w3, startY + 246 };
    drawBtn(outRects.cfgCoolantToggle, I18n::Tr(state.currentLang, state.useCoolant ? "cfg_on" : "cfg_off"), state.useCoolant);

    SelectObject(hdc, hOldFont);
    DeleteObject(hdrFont);
    DeleteObject(subFont);
    DeleteObject(secFont);
    DeleteObject(txtFont);
}
static void DrawStyledBtn(HDC hdc, RECT r, const wchar_t* text, int style, bool isDark, COLORREF customFill = RGB(32, 175, 92)) {
    COLORREF bg = isDark ? RGB(36, 44, 56) : RGB(226, 232, 240);
    if (style == 1) bg = isDark ? RGB(28, 42, 46) : RGB(232, 246, 238);
    if (style == 2) bg = customFill;

    HBRUSH br = CreateSolidBrush(bg);
    FillRect(hdc, &r, br);
    DeleteObject(br);

    if (style == 1) {
        HPEN borderPen = CreatePen(PS_SOLID, 1, RGB(46, 213, 115));
        HPEN oldP = (HPEN)SelectObject(hdc, borderPen);
        HBRUSH oldB = (HBRUSH)SelectObject(hdc, GetStockObject(NULL_BRUSH));
        Rectangle(hdc, r.left, r.top, r.right, r.bottom);
        SelectObject(hdc, oldB);
        SelectObject(hdc, oldP);
        DeleteObject(borderPen);

        HBRUSH stripe = CreateSolidBrush(RGB(46, 213, 115));
        RECT stRc = { r.left, r.top, r.left + 4, r.bottom };
        FillRect(hdc, &stRc, stripe);
        DeleteObject(stripe);
    }

    SetTextColor(hdc, style == 2 ? RGB(255, 255, 255)
        : (style == 1 ? (isDark ? RGB(120, 245, 175) : RGB(15, 130, 65))
            : (isDark ? RGB(225, 232, 244) : RGB(25, 30, 40))));
    DrawTextW(hdc, text, -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

void UI::DrawWorkspace(HDC hdc, RECT rect, const AppState& state, int activeCadTool, double cadParamVal,
    bool is3DView, bool has3DModel, bool splitPreviewOpen, double cursorX, double cursorZ, float zoom,
    const PostSettings& postCfg, const ToolLibrary& toolLib, UIHitboxes& outRects) {
    HBRUSH bgBrush = CreateSolidBrush(state.isDarkTheme ? RGB(24, 29, 37) : RGB(242, 245, 249));
    RECT workRect = { 0, 56, rect.right, rect.bottom };
    FillRect(hdc, &workRect, bgBrush);
    DeleteObject(bgBrush);

    int tabY = 56, tabW = 165, tabH = 34;
    const char* tabKeys[4] = { "tab_cad", "tab_tools", "tab_post", "tab_setup" };

    SetBkMode(hdc, TRANSPARENT);
    HFONT tabFont = GetFont(14, true);
    HFONT oldTabFont = (HFONT)SelectObject(hdc, tabFont);
    for (int i = 0; i < 4; i++) {
        RECT r = { i * tabW, tabY, (i + 1) * tabW, tabY + tabH };
        outRects.tabs[i] = r;
        bool isActive = (state.activeTab == i);
        HBRUSH tabBrush = CreateSolidBrush(isActive
            ? (state.isDarkTheme ? RGB(42, 50, 64) : RGB(255, 255, 255))
            : (state.isDarkTheme ? RGB(22, 27, 35) : RGB(232, 236, 242)));
        FillRect(hdc, &r, tabBrush);
        DeleteObject(tabBrush);

        if (isActive) {
            HBRUSH lineBr = CreateSolidBrush(RGB(46, 213, 115));
            RECT lineRc = { r.left, r.bottom - 3, r.right, r.bottom };
            FillRect(hdc, &lineRc, lineBr);
            DeleteObject(lineBr);
        }

        SetTextColor(hdc, isActive
            ? (state.isDarkTheme ? RGB(255, 255, 255) : RGB(15, 20, 30))
            : (state.isDarkTheme ? RGB(145, 155, 170) : RGB(95, 105, 120)));
        DrawTextW(hdc, I18n::Tr(state.currentLang, tabKeys[i]), -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }

    if (state.activeTab == 0) {
        int rx = rect.right - 10;
        outRects.btnToggleSplit = { rx - 130, tabY + 3, rx, tabY + tabH - 3 };
        DrawStyledBtn(hdc, outRects.btnToggleSplit, splitPreviewOpen ? L"УП (G-код) >>" : L"<< УП (G-код)",
            splitPreviewOpen ? 1 : 0, state.isDarkTheme);
        rx -= 138;

        outRects.btnView3D = { rx - 105, tabY + 3, rx, tabY + tabH - 3 };
        DrawStyledBtn(hdc, outRects.btnView3D, has3DModel ? L"3D Модель ●" : L"3D Модель",
            is3DView ? 1 : 0, state.isDarkTheme);
        rx -= 111;

        outRects.btnView2D = { rx - 95, tabY + 3, rx, tabY + tabH - 3 };
        DrawStyledBtn(hdc, outRects.btnView2D, L"2D Эскиз", !is3DView ? 1 : 0, state.isDarkTheme);
    }
    else {
        outRects.btnToggleSplit = { 0, 0, 0, 0 };
        outRects.btnView2D = { 0, 0, 0, 0 };
        outRects.btnView3D = { 0, 0, 0, 0 };
    }

    SelectObject(hdc, oldTabFont);
    DeleteObject(tabFont);

    int statusHeight = 30;
    int panelTop = tabY + tabH;
    int leftWidth = 264;

    RECT leftPanel = { 0, panelTop, leftWidth, rect.bottom - statusHeight };
    HBRUSH leftBrush = CreateSolidBrush(state.isDarkTheme ? RGB(19, 24, 31) : RGB(250, 252, 255));
    FillRect(hdc, &leftPanel, leftBrush);
    DeleteObject(leftBrush);

    HPEN sepPen = CreatePen(PS_SOLID, 1, state.isDarkTheme ? RGB(42, 50, 64) : RGB(210, 218, 228));
    HPEN oldSep = (HPEN)SelectObject(hdc, sepPen);
    MoveToEx(hdc, leftWidth, panelTop, NULL);
    LineTo(hdc, leftWidth, rect.bottom - statusHeight);
    SelectObject(hdc, oldSep);
    DeleteObject(sepPen);

    HFONT hdrFont = GetFont(15, true);
    HFONT txtFont = GetFont(13, false);
    HFONT oldF = (HFONT)SelectObject(hdc, hdrFont);

    int y = panelTop + 12;
    int h = 30;
    int gap = 6;
    int halfW = (leftWidth - 28 - gap) / 2;
    wchar_t buf[96];
    if (state.activeTab == 1) {
        outRects.viewportArea = { 0, 0, 0, 0 };
        outRects.editorArea = { 0, 0, 0, 0 };

        SetTextColor(hdc, state.isDarkTheme ? RGB(230, 236, 245) : RGB(25, 30, 40));
        TextOutW(hdc, 14, y, I18n::Tr(state.currentLang, "tools_hdr"), (int)wcslen(I18n::Tr(state.currentLang, "tools_hdr")));
        y += 28;

        SelectObject(hdc, txtFont);
        for (int i = 0; i < (int)toolLib.tools.size() && i < 8; ++i) {
            outRects.toolRows[i] = { 14, y, leftWidth - 14, y + 32 };
            swprintf_s(buf, L"T%02d%02d  %s", toolLib.tools[i].slot, toolLib.tools[i].offset,
                toolLib.tools[i].enabled ? L"[ВКЛ]" : L"[ВЫКЛ]");
            DrawStyledBtn(hdc, outRects.toolRows[i], buf, (toolLib.selectedIndex == i) ? 1 : 0, state.isDarkTheme);
            y += 38;
        }

        int idx = std::max(0, std::min((int)toolLib.tools.size() - 1, toolLib.selectedIndex));
        const CncTool& t = toolLib.tools[idx];
        int rx = leftWidth + 28, ry = panelTop + 24, rw = std::min(560, (int)(rect.right - rx - 28));

        HBRUSH cBr = CreateSolidBrush(state.isDarkTheme ? RGB(30, 37, 48) : RGB(255, 255, 255));
        HPEN cPn = CreatePen(PS_SOLID, 1, state.isDarkTheme ? RGB(56, 66, 84) : RGB(210, 218, 228));
        SelectObject(hdc, cPn);
        HBRUSH oldCB = (HBRUSH)SelectObject(hdc, cBr);
        RoundRect(hdc, rx, ry, rx + rw, ry + 320, 12, 12);
        SelectObject(hdc, oldCB);
        DeleteObject(cBr);
        DeleteObject(cPn);

        SelectObject(hdc, hdrFont);
        SetTextColor(hdc, RGB(46, 213, 115));
        swprintf_s(buf, L"T%02d%02d — %s", t.slot, t.offset, t.name.c_str());
        TextOutW(hdc, rx + 22, ry + 20, buf, (int)wcslen(buf));

        SelectObject(hdc, txtFont);
        int rowY = ry + 64;
        SetTextColor(hdc, state.isDarkTheme ? RGB(180, 190, 205) : RGB(70, 80, 95));
        TextOutW(hdc, rx + 22, rowY + 6, I18n::Tr(state.currentLang, "tools_rad"), (int)wcslen(I18n::Tr(state.currentLang, "tools_rad")));
        outRects.toolRadMinus = { rx + 220, rowY, rx + 258, rowY + 30 };
        outRects.toolRadPlus = { rx + 390, rowY, rx + 428, rowY + 30 };
        DrawStyledBtn(hdc, outRects.toolRadMinus, L"-", 0, state.isDarkTheme);
        DrawStyledBtn(hdc, outRects.toolRadPlus, L"+", 0, state.isDarkTheme);
        RECT rVal = { rx + 262, rowY, rx + 386, rowY + 30 };
        SetTextColor(hdc, state.isDarkTheme ? RGB(240, 245, 252) : RGB(20, 25, 35));
        swprintf_s(buf, L"%.2f mm", t.noseRadius);
        DrawTextW(hdc, buf, -1, &rVal, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        rowY += 44;

        SetTextColor(hdc, state.isDarkTheme ? RGB(180, 190, 205) : RGB(70, 80, 95));
        TextOutW(hdc, rx + 22, rowY + 6, I18n::Tr(state.currentLang, "tools_feed"), (int)wcslen(I18n::Tr(state.currentLang, "tools_feed")));
        outRects.toolFeedMinus = { rx + 220, rowY, rx + 258, rowY + 30 };
        outRects.toolFeedPlus = { rx + 390, rowY, rx + 428, rowY + 30 };
        DrawStyledBtn(hdc, outRects.toolFeedMinus, L"-", 0, state.isDarkTheme);
        DrawStyledBtn(hdc, outRects.toolFeedPlus, L"+", 0, state.isDarkTheme);
        RECT fVal = { rx + 262, rowY, rx + 386, rowY + 30 };
        SetTextColor(hdc, state.isDarkTheme ? RGB(240, 245, 252) : RGB(20, 25, 35));
        swprintf_s(buf, L"F %.2f", t.feedRate);
        DrawTextW(hdc, buf, -1, &fVal, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        rowY += 44;

        SetTextColor(hdc, state.isDarkTheme ? RGB(180, 190, 205) : RGB(70, 80, 95));
        TextOutW(hdc, rx + 22, rowY + 6, I18n::Tr(state.currentLang, "tools_rpm"), (int)wcslen(I18n::Tr(state.currentLang, "tools_rpm")));
        outRects.toolRpmMinus = { rx + 220, rowY, rx + 258, rowY + 30 };
        outRects.toolRpmPlus = { rx + 390, rowY, rx + 428, rowY + 30 };
        DrawStyledBtn(hdc, outRects.toolRpmMinus, L"-", 0, state.isDarkTheme);
        DrawStyledBtn(hdc, outRects.toolRpmPlus, L"+", 0, state.isDarkTheme);
        RECT sVal = { rx + 262, rowY, rx + 386, rowY + 30 };
        SetTextColor(hdc, state.isDarkTheme ? RGB(240, 245, 252) : RGB(20, 25, 35));
        swprintf_s(buf, L"S %d", t.spindleRpm);
        DrawTextW(hdc, buf, -1, &sVal, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        rowY += 50;

        outRects.toolDirToggle = { rx + 22, rowY, rx + 210, rowY + 34 };
        DrawStyledBtn(hdc, outRects.toolDirToggle, t.dirM04 ? L"Шпиндель: M04" : L"Шпиндель: M03", 0, state.isDarkTheme);

        outRects.toolEnableToggle = { rx + 224, rowY, rx + 428, rowY + 34 };
        DrawStyledBtn(hdc, outRects.toolEnableToggle,
            I18n::Tr(state.currentLang, t.enabled ? "tools_active" : "tools_off"),
            t.enabled ? 2 : 0, state.isDarkTheme);
    }
    else if (state.activeTab == 2) {
        outRects.viewportArea = { 0, 0, 0, 0 };
        outRects.editorArea = { leftWidth, panelTop, rect.right, rect.bottom - statusHeight };

        SetTextColor(hdc, state.isDarkTheme ? RGB(230, 236, 245) : RGB(25, 30, 40));
        const wchar_t* pHdr = I18n::Tr(state.currentLang, "post_hdr");
        TextOutW(hdc, 14, y, pHdr, (int)wcslen(pHdr));
        y += 28;

        SelectObject(hdc, txtFont);
        outRects.postCtrlFanuc = { 14, y, 14 + halfW, y + h };
        outRects.postCtrlMazak = { 14 + halfW + gap, y, leftWidth - 14, y + h };
        DrawStyledBtn(hdc, outRects.postCtrlFanuc, L"Fanuc ISO", postCfg.controller == 0 ? 1 : 0, state.isDarkTheme);
        DrawStyledBtn(hdc, outRects.postCtrlMazak, L"Mazatrol", postCfg.controller == 1 ? 1 : 0, state.isDarkTheme);
        y += h + gap + 6;

        SetTextColor(hdc, state.isDarkTheme ? RGB(175, 185, 200) : RGB(65, 75, 90));
        const wchar_t* mLbl = I18n::Tr(state.currentLang, "post_mode");
        TextOutW(hdc, 14, y, mLbl, (int)wcslen(mLbl));
        y += 20;

        outRects.postModeG97 = { 14, y, 14 + halfW, y + h };
        outRects.postModeG96 = { 14 + halfW + gap, y, leftWidth - 14, y + h };
        DrawStyledBtn(hdc, outRects.postModeG97, L"G97 (RPM)", !postCfg.useCSS_G96 ? 1 : 0, state.isDarkTheme);
        DrawStyledBtn(hdc, outRects.postModeG96, L"G96 (CSS)", postCfg.useCSS_G96 ? 1 : 0, state.isDarkTheme);
        y += h + gap;

        outRects.postSpdMinus = { 14, y, 48, y + h };
        outRects.postSpdPlus = { leftWidth - 48, y, leftWidth - 14, y + h };
        DrawStyledBtn(hdc, outRects.postSpdMinus, L"-", 0, state.isDarkTheme);
        DrawStyledBtn(hdc, outRects.postSpdPlus, L"+", 0, state.isDarkTheme);
        RECT spdRc = { 52, y, leftWidth - 52, y + h };
        SetTextColor(hdc, state.isDarkTheme ? RGB(230, 236, 245) : RGB(25, 30, 40));
        swprintf_s(buf, L"S = %d", postCfg.spindleSpeed);
        DrawTextW(hdc, buf, -1, &spdRc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        y += h + gap + 6;

        outRects.postCyclesToggle = { 14, y, leftWidth - 14, y + h };
        DrawStyledBtn(hdc, outRects.postCyclesToggle,
            I18n::Tr(state.currentLang, postCfg.useCyclesG71 ? "post_cycles" : "post_linear"),
            postCfg.useCyclesG71 ? 1 : 0, state.isDarkTheme);
        y += h + gap + 12;

        outRects.postRegenNC = { 14, y, leftWidth - 14, y + h + 2 };
        DrawStyledBtn(hdc, outRects.postRegenNC, I18n::Tr(state.currentLang, "post_regen"), 2, state.isDarkTheme);
        y += h + gap + 6;

        outRects.postSaveNC = { 14, y, leftWidth - 14, y + h };
        DrawStyledBtn(hdc, outRects.postSaveNC, I18n::Tr(state.currentLang, "post_save"), 0, state.isDarkTheme);
        y += h + gap;

        outRects.btnOpenFile = { 14, y, leftWidth - 14, y + h };
        DrawStyledBtn(hdc, outRects.btnOpenFile, I18n::Tr(state.currentLang, "btn_open_nc"), 0, state.isDarkTheme);
        y += h + gap;

        outRects.btnSimulate = { 14, y, leftWidth - 14, y + h };
        DrawStyledBtn(hdc, outRects.btnSimulate, I18n::Tr(state.currentLang, "btn_sim"), 2, state.isDarkTheme, RGB(45, 115, 210));

        HBRUSH rightBrush = CreateSolidBrush(state.isDarkTheme ? RGB(18, 22, 28) : RGB(240, 243, 248));
        FillRect(hdc, &outRects.editorArea, rightBrush);
        DeleteObject(rightBrush);
        SelectObject(hdc, hdrFont);
        SetTextColor(hdc, state.isDarkTheme ? RGB(46, 213, 115) : RGB(16, 145, 72));
        const wchar_t* gHdr = I18n::Tr(state.currentLang, "gcode_hdr");
        TextOutW(hdc, leftWidth + 16, panelTop + 8, gHdr, (int)wcslen(gHdr));
    }
    else if (state.activeTab == 3) {
        outRects.viewportArea = { 0, 0, 0, 0 };
        outRects.editorArea = { 0, 0, 0, 0 };

        SetTextColor(hdc, state.isDarkTheme ? RGB(230, 236, 245) : RGB(25, 30, 40));
        TextOutW(hdc, 14, y, I18n::Tr(state.currentLang, "setup_hdr"), (int)wcslen(I18n::Tr(state.currentLang, "setup_hdr")));
        y += 32;
        SelectObject(hdc, txtFont);
        outRects.setupExportBtn = { 14, y, leftWidth - 14, y + 34 };
        DrawStyledBtn(hdc, outRects.setupExportBtn, I18n::Tr(state.currentLang, "setup_export"), 2, state.isDarkTheme);

        int sx = leftWidth + 28, sy = panelTop + 24, sw = std::min(680, (int)(rect.right - sx - 28));
        HBRUSH sBr = CreateSolidBrush(state.isDarkTheme ? RGB(30, 37, 48) : RGB(255, 255, 255));
        HPEN sPn = CreatePen(PS_SOLID, 1, state.isDarkTheme ? RGB(56, 66, 84) : RGB(210, 218, 228));
        SelectObject(hdc, sPn);
        HBRUSH oldSB = (HBRUSH)SelectObject(hdc, sBr);
        RoundRect(hdc, sx, sy, sx + sw, sy + 360, 12, 12);
        SelectObject(hdc, oldSB);
        DeleteObject(sBr);
        DeleteObject(sPn);

        SelectObject(hdc, hdrFont);
        SetTextColor(hdc, RGB(46, 213, 115));
        swprintf_s(buf, L"КАРТА НАЛАДКИ ЧПУ • Программа O%s • Стойка: %s",
            state.stock.progNum.c_str(), state.controllerType == 0 ? L"Fanuc ISO" : L"Mazatrol");
        TextOutW(hdc, sx + 22, sy + 20, buf, (int)wcslen(buf));

        SelectObject(hdc, txtFont);
        SetTextColor(hdc, state.isDarkTheme ? RGB(215, 222, 235) : RGB(30, 38, 50));
        swprintf_s(buf, L"Заготовка: Ø%.1f мм x Вылет %.1f мм | Нуль детали: G%d | СОЖ: %s",
            state.stock.diameter, state.stock.overhang, 53 + state.stock.ustanov,
            state.useCoolant ? L"M08 (ВКЛ)" : L"M09 (ВЫКЛ)");
        TextOutW(hdc, sx + 22, sy + 56, buf, (int)wcslen(buf));

        int ty = sy + 96;
        for (const auto& t : toolLib.tools) {
            if (!t.enabled) continue;
            swprintf_s(buf, L"• T%02d%02d | %-26s | R%.2f | F%.2f | S%d (%s)",
                t.slot, t.offset, t.name.c_str(), t.noseRadius, t.feedRate, t.spindleRpm,
                t.dirM04 ? L"M04" : L"M03");
            TextOutW(hdc, sx + 22, ty, buf, (int)wcslen(buf));
            ty += 28;
        }
    }
    else {
        int splitW = splitPreviewOpen ? 340 : 0;
        outRects.viewportArea = { leftWidth, panelTop, rect.right - splitW, rect.bottom - statusHeight };
        outRects.editorArea = splitPreviewOpen
            ? RECT{ rect.right - splitW, panelTop, rect.right, rect.bottom - statusHeight }
        : RECT{ 0, 0, 0, 0 };

        SetTextColor(hdc, state.isDarkTheme ? RGB(230, 236, 245) : RGB(25, 30, 40));
        const wchar_t* pHdr = I18n::Tr(state.currentLang, "params_hdr");
        TextOutW(hdc, 14, panelTop + 10, pHdr, (int)wcslen(pHdr));

        SelectObject(hdc, txtFont);
        SetTextColor(hdc, state.isDarkTheme ? RGB(150, 165, 185) : RGB(65, 75, 90));
        swprintf_s(buf, L"O%s | G%d | Ø%.0f L%.0f", state.stock.progNum.c_str(), 53 + state.stock.ustanov, state.stock.diameter, state.stock.overhang);
        TextOutW(hdc, 14, panelTop + 32, buf, (int)wcslen(buf));

        SelectObject(hdc, hdrFont);
        SetTextColor(hdc, state.isDarkTheme ? RGB(230, 236, 245) : RGB(25, 30, 40));
        const wchar_t* cHdr = I18n::Tr(state.currentLang, "cad_tools_hdr");
        TextOutW(hdc, 14, panelTop + 60, cHdr, (int)wcslen(cHdr));

        SelectObject(hdc, txtFont);
        y = panelTop + 84;

        outRects.toolAutoLine = { 14, y, leftWidth - 14, y + h };
        DrawStyledBtn(hdc, outRects.toolAutoLine, I18n::Tr(state.currentLang, "tool_autoline"), activeCadTool == 0 ? 1 : 0, state.isDarkTheme);
        y += h + gap;

        outRects.toolGuideX = { 14, y, 14 + halfW, y + h };
        outRects.toolGuideZ = { 14 + halfW + gap, y, leftWidth - 14, y + h };
        DrawStyledBtn(hdc, outRects.toolGuideX, I18n::Tr(state.currentLang, "tool_guidex"), activeCadTool == 1 ? 1 : 0, state.isDarkTheme);
        DrawStyledBtn(hdc, outRects.toolGuideZ, I18n::Tr(state.currentLang, "tool_guidez"), activeCadTool == 2 ? 1 : 0, state.isDarkTheme);
        y += h + gap;

        outRects.toolFilletR = { 14, y, 14 + halfW, y + h };
        outRects.toolChamferC = { 14 + halfW + gap, y, leftWidth - 14, y + h };
        DrawStyledBtn(hdc, outRects.toolFilletR, I18n::Tr(state.currentLang, "tool_fillet"), activeCadTool == 3 ? 1 : 0, state.isDarkTheme);
        DrawStyledBtn(hdc, outRects.toolChamferC, I18n::Tr(state.currentLang, "tool_chamfer"), activeCadTool == 4 ? 1 : 0, state.isDarkTheme);
        y += h + gap;

        outRects.btnValMinus = { 14, y, 46, y + h };
        outRects.btnValInput = { 50, y, leftWidth - 50, y + h };
        outRects.btnValPlus = { leftWidth - 46, y, leftWidth - 14, y + h };
        DrawStyledBtn(hdc, outRects.btnValMinus, L"-", 0, state.isDarkTheme);
        DrawStyledBtn(hdc, outRects.btnValPlus, L"+", 0, state.isDarkTheme);

        HBRUSH inBr = CreateSolidBrush(state.isDarkTheme ? RGB(28, 35, 45) : RGB(255, 255, 255));
        HPEN inPn = CreatePen(PS_SOLID, 1, state.isDarkTheme ? RGB(68, 80, 98) : RGB(185, 195, 210));
        SelectObject(hdc, inPn);
        HBRUSH oldIB = (HBRUSH)SelectObject(hdc, inBr);
        Rectangle(hdc, outRects.btnValInput.left, outRects.btnValInput.top, outRects.btnValInput.right, outRects.btnValInput.bottom);
        SelectObject(hdc, oldIB);
        DeleteObject(inBr);
        DeleteObject(inPn);

        SetTextColor(hdc, state.isDarkTheme ? RGB(240, 245, 252) : RGB(20, 25, 35));
        swprintf_s(buf, (activeCadTool == 4) ? L"C = %.1f mm" : L"R = %.1f mm", cadParamVal);
        DrawTextW(hdc, buf, -1, &outRects.btnValInput, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        y += h + gap + 6;

        outRects.btnClear = { 14, y, 14 + halfW, y + h };
        outRects.btnUndo = { 14 + halfW + gap, y, leftWidth - 14, y + h };
        DrawStyledBtn(hdc, outRects.btnClear, I18n::Tr(state.currentLang, "btn_clear"), 0, state.isDarkTheme);
        DrawStyledBtn(hdc, outRects.btnUndo, I18n::Tr(state.currentLang, "btn_undo"), 0, state.isDarkTheme);

        int camTop = rect.bottom - statusHeight - 166;
        HPEN divPen = CreatePen(PS_SOLID, 1, state.isDarkTheme ? RGB(48, 58, 74) : RGB(205, 214, 224));
        SelectObject(hdc, divPen);
        MoveToEx(hdc, 14, camTop - 10, NULL);
        LineTo(hdc, leftWidth - 14, camTop - 10);
        DeleteObject(divPen);

        outRects.btnBuild3D = { 14, camTop, leftWidth - 14, camTop + 34 };
        DrawStyledBtn(hdc, outRects.btnBuild3D, L"1. Построить 3D-модель", 2, state.isDarkTheme, RGB(0, 155, 195));

        outRects.btnGenNC = { 14, camTop + 40, leftWidth - 14, camTop + 74 };
        DrawStyledBtn(hdc, outRects.btnGenNC, L"2. Создать УП из 3D", 2, state.isDarkTheme, RGB(32, 175, 92));

        outRects.btnSimulate = { 14, camTop + 80, leftWidth - 14, camTop + 114 };
        DrawStyledBtn(hdc, outRects.btnSimulate, I18n::Tr(state.currentLang, "btn_sim"), 2, state.isDarkTheme, RGB(45, 115, 210));

        outRects.btnOpenFile = { 14, camTop + 120, leftWidth - 14, camTop + 152 };
        DrawStyledBtn(hdc, outRects.btnOpenFile, I18n::Tr(state.currentLang, "btn_open_nc"), 0, state.isDarkTheme);

        HBRUSH centerBrush = CreateSolidBrush(state.isDarkTheme ? RGB(26, 32, 40) : RGB(255, 255, 255));
        FillRect(hdc, &outRects.viewportArea, centerBrush);
        DeleteObject(centerBrush);

        if (splitPreviewOpen) {
            HBRUSH rightBrush = CreateSolidBrush(state.isDarkTheme ? RGB(18, 22, 28) : RGB(240, 243, 248));
            FillRect(hdc, &outRects.editorArea, rightBrush);
            DeleteObject(rightBrush);
            SelectObject(hdc, hdrFont);
            SetTextColor(hdc, state.isDarkTheme ? RGB(46, 213, 115) : RGB(16, 145, 72));
            const wchar_t* gHdr = I18n::Tr(state.currentLang, "gcode_hdr");
            TextOutW(hdc, outRects.editorArea.left + 14, panelTop + 8, gHdr, (int)wcslen(gHdr));
        }
        }

        RECT statusRect = { 0, rect.bottom - statusHeight, rect.right, rect.bottom };
        HBRUSH statusBg = CreateSolidBrush(state.isDarkTheme ? RGB(14, 18, 24) : RGB(224, 230, 238));
        FillRect(hdc, &statusRect, statusBg);
        DeleteObject(statusBg);

        HPEN stPen = CreatePen(PS_SOLID, 1, state.isDarkTheme ? RGB(42, 50, 64) : RGB(198, 206, 218));
        SelectObject(hdc, stPen);
        MoveToEx(hdc, 0, rect.bottom - statusHeight, NULL);
        LineTo(hdc, rect.right, rect.bottom - statusHeight);
        DeleteObject(stPen);

        SelectObject(hdc, txtFont);
        SetTextColor(hdc, state.isDarkTheme ? RGB(160, 172, 190) : RGB(70, 80, 95));
        const wchar_t* stTxt = I18n::Tr(state.currentLang, "status_ready");
        TextOutW(hdc, 14, rect.bottom - statusHeight + 7, stTxt, (int)wcslen(stTxt));

        swprintf_s(buf, L"X: %.2f   Z: %.2f", cursorX, cursorZ);
        RECT coordRc = { rect.right - 220, rect.bottom - statusHeight, rect.right - 14, rect.bottom };
        SetTextColor(hdc, state.isDarkTheme ? RGB(46, 213, 115) : RGB(16, 130, 65));
        DrawTextW(hdc, buf, -1, &coordRc, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);

        SelectObject(hdc, oldF);
        DeleteObject(hdrFont);
        DeleteObject(txtFont);
}
static void DrawDatumSymbol(HDC hdc, int cx, int cy, int r, COLORREF col) {
    HPEN pen = CreatePen(PS_SOLID, 1, col);
    HBRUSH br = CreateSolidBrush(col);
    HBRUSH nullBr = (HBRUSH)GetStockObject(NULL_BRUSH);
    HPEN oldP = (HPEN)SelectObject(hdc, pen);
    HBRUSH oldB = (HBRUSH)SelectObject(hdc, nullBr);

    Ellipse(hdc, cx - r, cy - r, cx + r, cy + r);
    MoveToEx(hdc, cx - r - 4, cy, NULL); LineTo(hdc, cx + r + 4, cy);
    MoveToEx(hdc, cx, cy - r - 4, NULL); LineTo(hdc, cx, cy + r + 4);

    SelectObject(hdc, br);
    Pie(hdc, cx - r, cy - r, cx + r, cy + r, cx, cy - r, cx + r, cy);
    Pie(hdc, cx - r, cy - r, cx + r, cy + r, cx, cy + r, cx - r, cy);

    SelectObject(hdc, oldB);
    SelectObject(hdc, oldP);
    DeleteObject(pen);
    DeleteObject(br);
}

void UI::DrawBackplot(HDC hdc, RECT rect, const AppState& state, const std::vector<ToolPath>& paths,
    int highlightIdx, float& zoom, float& panX, float& panY) {
    if (paths.empty())
        return;
    SaveDC(hdc);
    IntersectClipRect(hdc, rect.left, rect.top, rect.right, rect.bottom);
    SetBkMode(hdc, TRANSPARENT);
    double stockD = std::max(state.stock.diameter, 10.0);
    double stockL = std::max(state.stock.overhang, 10.0);
    double minX = 0.0, maxX = stockD;
    double minZ = -stockL, maxZ = 0.0;
    for (const auto& tp : paths) {
        minX = std::min({ minX, tp.x1, tp.x2 });
        maxX = std::max({ maxX, tp.x1, tp.x2 });
        minZ = std::min({ minZ, tp.z1, tp.z2 });
        maxZ = std::max({ maxZ, tp.z1, tp.z2 });
    }
    double widthZ = std::max(10.0, maxZ - minZ);
    double heightR = std::max(10.0, maxX / 2.0);
    int vpW = rect.right - rect.left;
    int vpH = rect.bottom - rect.top;
    float scaleZ = (float)(vpW - 220) / (float)widthZ;
    float scaleX = (float)(vpH - 150) / (float)(heightR * 2.0);
    float scale = std::min(scaleZ, scaleX) * zoom;
    float centerZ = (float)(minZ + widthZ / 2.0);
    float offsetZ = (rect.left + rect.right) / 2.0f - centerZ * scale + panX;
    float offsetX = (rect.top + rect.bottom) / 2.0f + panY;
    HPEN hGridPen = CreatePen(PS_SOLID, 1, state.isDarkTheme ? RGB(36, 44, 56) : RGB(228, 234, 242));
    HPEN oldPen = (HPEN)SelectObject(hdc, hGridPen);
    for (int i = -40; i <= 40; i++) {
        int gx = (int)(offsetZ + (i * 10) * scale);
        MoveToEx(hdc, gx, rect.top, NULL); LineTo(hdc, gx, rect.bottom);
        int gy = (int)(offsetX - (i * 10) * scale);
        MoveToEx(hdc, rect.left, gy, NULL); LineTo(hdc, rect.right, gy);
    }
    DeleteObject(hGridPen);
    int stLeft = (int)(-stockL * scale + offsetZ);
    int stRight = (int)(offsetZ);
    int stTop = (int)(offsetX - (stockD / 2.0) * scale);
    int stBottom = (int)(offsetX + (stockD / 2.0) * scale);
    HPEN hStockPen = CreatePen(PS_SOLID, 1, state.isDarkTheme ? RGB(95, 130, 165) : RGB(110, 145, 185));
    SelectObject(hdc, hStockPen);
    HBRUSH oldBr = (HBRUSH)SelectObject(hdc, GetStockObject(NULL_BRUSH));
    Rectangle(hdc, stLeft, stTop, stRight, stBottom);
    SelectObject(hdc, oldBr);
    DeleteObject(hStockPen);
    HPEN hAxisPen = CreatePen(PS_DASHDOT, 1, state.isDarkTheme ? RGB(130, 145, 165) : RGB(100, 112, 128));
    SelectObject(hdc, hAxisPen);
    MoveToEx(hdc, rect.left, (int)offsetX, NULL); LineTo(hdc, rect.right, (int)offsetX);
    DeleteObject(hAxisPen);
    Fixtures::DrawChuck(hdc, (int)offsetX, stLeft, stockD, scale, state.isDarkTheme);
    HPEN hPenRapid = CreatePen(PS_DASH, 1, RGB(255, 77, 79));
    HPEN hPenWork = CreatePen(PS_SOLID, 2, RGB(0, 230, 118));
    HPEN hPenArcCW = CreatePen(PS_SOLID, 2, RGB(0, 176, 255));
    HPEN hPenArcCCW = CreatePen(PS_SOLID, 2, RGB(64, 196, 255));
    HPEN hPenHigh = CreatePen(PS_SOLID, 4, RGB(255, 214, 0));
    HPEN hPenMirror = CreatePen(PS_DOT, 1, state.isDarkTheme ? RGB(42, 125, 85) : RGB(120, 170, 220));
    int startPx = (int)(paths.front().z1 * scale + offsetZ);
    int startPy = (int)(offsetX - (paths.front().x1 / 2.0) * scale);
    int tipX = startPx, tipY = startPy;
    for (size_t idx = 0; idx < paths.size(); ++idx) {
        const auto& tp = paths[idx];
        int x1 = (int)(tp.z1 * scale + offsetZ);
        int y1 = (int)(offsetX - (tp.x1 / 2.0) * scale);
        int x2 = (int)(tp.z2 * scale + offsetZ);
        int y2 = (int)(offsetX - (tp.x2 / 2.0) * scale);
        tipX = x2; tipY = y2;
        HPEN activePen = hPenWork;
        if ((int)idx == highlightIdx) activePen = hPenHigh;
        else if (tp.moveType == MoveType::Rapid) activePen = hPenRapid;
        else if (tp.moveType == MoveType::ArcCW) activePen = hPenArcCW;
        else if (tp.moveType == MoveType::ArcCCW) activePen = hPenArcCCW;
        SelectObject(hdc, activePen);
        MoveToEx(hdc, x1, y1, NULL);
        LineTo(hdc, x2, y2);
        double segLen = std::hypot(x2 - x1, y2 - y1);
        if (segLen > 26.0) {
            double ang = std::atan2(y2 - y1, x2 - x1);
            int mx = (x1 + x2) / 2, my = (y1 + y2) / 2;
            MoveToEx(hdc, mx, my, NULL); LineTo(hdc, (int)(mx - 7 * std::cos(ang - 0.45)), (int)(my - 7 * std::sin(ang - 0.45)));
            MoveToEx(hdc, mx, my, NULL); LineTo(hdc, (int)(mx - 7 * std::cos(ang + 0.45)), (int)(my - 7 * std::sin(ang + 0.45)));
        }
        if (tp.moveType != MoveType::Rapid && tp.x1 >= 0.0 && tp.x2 >= 0.0) {
            int my1 = (int)(offsetX + (tp.x1 / 2.0) * scale);
            int my2 = (int)(offsetX + (tp.x2 / 2.0) * scale);
            SelectObject(hdc, hPenMirror);
            MoveToEx(hdc, x1, my1, NULL); LineTo(hdc, x2, my2);
        }
    }
    HFONT hudFont = GetFont(12, true);
    HFONT oldF = (HFONT)SelectObject(hdc, hudFont);
    int wcsX = (int)offsetZ, wcsY = (int)offsetX;
    DrawDatumSymbol(hdc, wcsX, wcsY, 7, RGB(46, 213, 115));
    SetTextColor(hdc, RGB(46, 213, 115));
    wchar_t wcsBuf[48];
    swprintf_s(wcsBuf, L"G%d (WCS X0 Z0)", 53 + state.stock.ustanov);
    TextOutW(hdc, wcsX + 10, wcsY + 8, wcsBuf, (int)wcslen(wcsBuf));
    DrawDatumSymbol(hdc, startPx, startPy, 6, RGB(255, 195, 50));
    SetTextColor(hdc, RGB(255, 195, 50));
    TextOutW(hdc, startPx - 65, startPy - 22, L"START (T0101)", 13);
    int mcsX = rect.right - 135, mcsY = rect.top + 26;
    DrawDatumSymbol(hdc, mcsX, mcsY, 6, RGB(100, 185, 255));
    SetTextColor(hdc, RGB(100, 185, 255));
    TextOutW(hdc, mcsX + 10, mcsY - 7, L"G53 (MCS HOME)", 14);
    POINT insertPoly[4] = {
    { tipX,      tipY },
    { tipX + 10, tipY - 22 },
    { tipX + 26, tipY - 26 },
    { tipX + 20, tipY - 8 }
    };
    HBRUSH insBr = CreateSolidBrush(RGB(255, 214, 0));
    HPEN insPn = CreatePen(PS_SOLID, 1, RGB(40, 35, 10));
    SelectObject(hdc, insPn);
    HBRUSH oldIB = (HBRUSH)SelectObject(hdc, insBr);
    Polygon(hdc, insertPoly, 4);
    SelectObject(hdc, oldIB);
    DeleteObject(insBr);
    DeleteObject(insPn);
    RECT liveRc = { rect.left + 14, rect.top + 14, rect.left + 260, rect.top + 66 };
    HBRUSH liveBr = CreateSolidBrush(state.isDarkTheme ? RGB(16, 21, 29) : RGB(242, 246, 252));
    HPEN livePn = CreatePen(PS_SOLID, 1, state.isDarkTheme ? RGB(52, 64, 82) : RGB(195, 205, 220));
    SelectObject(hdc, livePn);
    HBRUSH oldLB = (HBRUSH)SelectObject(hdc, liveBr);
    RoundRect(hdc, liveRc.left, liveRc.top, liveRc.right, liveRc.bottom, 8, 8);
    SelectObject(hdc, oldLB);
    DeleteObject(liveBr);
    DeleteObject(livePn);
    wchar_t liveTxt[128];
    swprintf_s(liveTxt, L"СОСТОЯНИЕ СТАНКА (LIVE)\nG%d | M30 Возврат | Сегментов: %d",
        53 + state.stock.ustanov, (int)paths.size());
    SetTextColor(hdc, state.isDarkTheme ? RGB(225, 234, 248) : RGB(25, 32, 44));
    RECT liveTextRc = { liveRc.left + 10, liveRc.top + 6, liveRc.right - 10, liveRc.bottom - 6 };
    DrawTextW(hdc, liveTxt, -1, &liveTextRc, DT_LEFT | DT_WORDBREAK);
    SelectObject(hdc, oldF);
    SelectObject(hdc, oldPen);
    DeleteObject(hudFont);
    DeleteObject(hPenRapid);
    DeleteObject(hPenWork);
    DeleteObject(hPenArcCW);
    DeleteObject(hPenArcCCW);
    DeleteObject(hPenHigh);
    DeleteObject(hPenMirror);
    RestoreDC(hdc, -1);
}