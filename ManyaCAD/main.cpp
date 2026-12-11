#pragma execution_character_set("utf-8")

#define NOMINMAX
#include <windows.h>
#include <commctrl.h>
#include <uxtheme.h>
#include <commdlg.h>
#include <richedit.h>
#include <algorithm>
#include <sstream>
#include <cstdio>
#include "ui.h"
#include "parser.h"
#include "postprocessor.h"
#include "tools.h"
#include "graphics/sketch/cad.h"
#include "graphics/model3d/solid_engine.h"

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "uxtheme.lib")
#pragma comment(lib, "comdlg32.lib")

#define ID_MENU_LANG_RU 201
#define ID_MENU_LANG_EN 202
#define ID_MENU_LANG_ZH 203
#define ID_MENU_THEME_LIGHT 301
#define ID_MENU_THEME_DARK 302
#define ID_MENU_EXIT 101
#define ID_EDITOR 102
#define ID_PARAM_INPUT 103

HWND hWndMain, hEditor = NULL, hParamEdit = NULL;
WNDPROC origParamEditProc = NULL;
AppState appState;
UIHitboxes hitboxes;
CadEngine cadEngine;
Solid3DEngine solidEngine;
PostSettings postSettings;
ToolLibrary toolLib;
std::vector<ToolPath> currentPaths;
int highlightPathIdx = -1;
bool is3DViewMode = false;
bool splitPreviewOpen = false;
float currentZoom = 1.0f;
float currentPanX = 0.0f;
float currentPanY = 0.0f;
bool isPanning = false;
bool isRotating3D = false;
POINT lastMousePos;

void UpdateLanguage(HWND hWnd) {
    const wchar_t* title;
    if (appState.currentScreen == 0) {
        if (appState.currentLang == 0) title = L"Manya CAD/CAM - Главная";
        else if (appState.currentLang == 1) title = L"Manya CAD/CAM - Home";
        else title = L"Manya CAD/CAM - 主页";
    }
    else if (appState.currentScreen == 2) {
        if (appState.currentLang == 0) title = L"Manya CAD/CAM - Настройки";
        else if (appState.currentLang == 1) title = L"Manya CAD/CAM - Settings";
        else title = L"Manya CAD/CAM - 系统设置";
    }
    else {
        if (appState.currentLang == 0) title = L"Manya CAD/CAM - Рабочая область";
        else if (appState.currentLang == 1) title = L"Manya CAD/CAM - Workspace";
        else title = L"Manya CAD/CAM - 工作区";
    }
    SetWindowTextW(hWnd, title);
}
HMENU CreateAppMenu() {
    HMENU hMenuBar = CreateMenu();
    HMENU hFileMenu = CreatePopupMenu();
    HMENU hLangMenu = CreatePopupMenu();
    HMENU hThemeMenu = CreatePopupMenu();

    AppendMenuW(hFileMenu, MF_STRING, ID_MENU_EXIT, L"Выход / Exit / 退出");
    AppendMenuW(hLangMenu, MF_STRING, ID_MENU_LANG_RU, L"Русский");
    AppendMenuW(hLangMenu, MF_STRING, ID_MENU_LANG_EN, L"English");
    AppendMenuW(hLangMenu, MF_STRING, ID_MENU_LANG_ZH, L"中文");
    AppendMenuW(hThemeMenu, MF_STRING, ID_MENU_THEME_LIGHT, L"Светлая / Light / 浅色");
    AppendMenuW(hThemeMenu, MF_STRING, ID_MENU_THEME_DARK, L"Тёмная / Dark / 深色");

    AppendMenuW(hMenuBar, MF_POPUP, (UINT_PTR)hFileMenu, L"Файл");
    AppendMenuW(hMenuBar, MF_POPUP, (UINT_PTR)hLangMenu, L"Язык");
    AppendMenuW(hMenuBar, MF_POPUP, (UINT_PTR)hThemeMenu, L"Тема");

    return hMenuBar;
}

void CreateEditor(HWND hWnd) {
    RECT rc;
    GetClientRect(hWnd, &rc);
    int leftWidth = 264;
    int topOffset = 122;
    int statusHeight = 30;

    int edX = leftWidth;
    int edW = std::max(200, (int)(rc.right - leftWidth));
    int edH = std::max(100, (int)(rc.bottom - topOffset - statusHeight));
    bool showEd = false;

    if (appState.currentScreen == 1 && appState.activeTab == 2) {
        showEd = true;
    }
    else if (appState.currentScreen == 1 && appState.activeTab == 0 && splitPreviewOpen) {
        showEd = true;
        edW = 340;
        edX = rc.right - edW;
    }

    if (hEditor == NULL) {
        hEditor = CreateWindowExW(0, MSFTEDIT_CLASS, L"",
            WS_CHILD | WS_VSCROLL | ES_MULTILINE | ES_AUTOVSCROLL,
            edX, topOffset, edW, edH, hWnd, (HMENU)ID_EDITOR, GetModuleHandle(NULL), NULL);
    }

    SendMessage(hEditor, EM_SETBKGNDCOLOR, 0, (LPARAM)(appState.isDarkTheme ? RGB(20, 25, 32) : RGB(255, 255, 255)));
    CHARFORMAT2W cf = { 0 };
    cf.cbSize = sizeof(cf);
    cf.dwMask = CFM_COLOR | CFM_FACE | CFM_SIZE;
    cf.crTextColor = appState.isDarkTheme ? RGB(215, 220, 228) : RGB(25, 30, 38);
    wcscpy_s(cf.szFaceName, L"Consolas");
    cf.yHeight = 195;
    SendMessage(hEditor, EM_SETCHARFORMAT, SCF_ALL, (LPARAM)&cf);

    SetWindowPos(hEditor, HWND_TOP, edX, topOffset, edW, edH, showEd ? SWP_SHOWWINDOW : SWP_HIDEWINDOW);
}
void ApplySyntaxHighlighting(HWND hEd) {
    int textLen = GetWindowTextLengthW(hEd);
    if (textLen == 0) return;

    std::wstring buffer(textLen + 1, L'\0');
    GetWindowTextW(hEd, &buffer[0], textLen + 1);

    CHARFORMAT2W cfDefault = { 0 };
    cfDefault.cbSize = sizeof(cfDefault);
    cfDefault.dwMask = CFM_COLOR;
    cfDefault.crTextColor = appState.isDarkTheme ? RGB(215, 220, 228) : RGB(25, 30, 38);
    SendMessage(hEd, EM_SETCHARFORMAT, SCF_ALL, (LPARAM)&cfDefault);

    CHARFORMAT2W cfComment = cfDefault;
    cfComment.crTextColor = RGB(105, 165, 110);
    int start = -1;
    for (int i = 0; i < (int)buffer.length(); i++) {
        if (buffer[i] == '(') start = i;
        else if (buffer[i] == ')' && start != -1) {
            CHARRANGE cr = { start, i + 1 };
            SendMessage(hEd, EM_EXSETSEL, 0, (LPARAM)&cr);
            SendMessage(hEd, EM_SETCHARFORMAT, SCF_SELECTION, (LPARAM)&cfComment);
            start = -1;
        }
    }

    CHARFORMAT2W cfCoord = cfDefault;
    cfCoord.crTextColor = RGB(255, 110, 110);
    for (int i = 0; i < (int)buffer.length(); i++) {
        if (buffer[i] == 'X' || buffer[i] == 'Z' || buffer[i] == 'R' ||
            buffer[i] == 'U' || buffer[i] == 'W' || buffer[i] == 'C') {
            CHARRANGE cr = { i, i + 1 };
            SendMessage(hEd, EM_EXSETSEL, 0, (LPARAM)&cr);
            SendMessage(hEd, EM_SETCHARFORMAT, SCF_SELECTION, (LPARAM)&cfCoord);
        }
    }

    CHARFORMAT2W cfG = cfDefault;
    cfG.crTextColor = RGB(50, 230, 110);
    for (int i = 0; i < (int)buffer.length() - 1; i++) {
        if (buffer[i] == 'G' && isdigit(buffer[i + 1])) {
            CHARRANGE cr = { i, i + 2 };
            SendMessage(hEd, EM_EXSETSEL, 0, (LPARAM)&cr);
            SendMessage(hEd, EM_SETCHARFORMAT, SCF_SELECTION, (LPARAM)&cfG);
        }
    }

    CHARFORMAT2W cfM = cfDefault;
    cfM.crTextColor = RGB(100, 195, 255);
    for (int i = 0; i < (int)buffer.length() - 1; i++) {
        if (buffer[i] == 'M' && isdigit(buffer[i + 1])) {
            CHARRANGE cr = { i, i + 2 };
            SendMessage(hEd, EM_EXSETSEL, 0, (LPARAM)&cr);
            SendMessage(hEd, EM_SETCHARFORMAT, SCF_SELECTION, (LPARAM)&cfM);
        }
    }

    CHARRANGE crStart = { 0, 0 };
    SendMessage(hEd, EM_EXSETSEL, 0, (LPARAM)&crStart);
}

void SyncLiveGCode(HWND hWnd) {
    if (!solidEngine.isBuilt && cadEngine.points.size() >= 2) {
        solidEngine.BuildFromSketch(cadEngine.points, appState.stock);
    }
    postSettings.controller = appState.controllerType;
    postSettings.useCoolant = appState.useCoolant;
    std::wstring gcode = PostProcessor::GenerateFrom3D(solidEngine, appState.stock, postSettings, toolLib);
    CreateEditor(hWnd);
    if (hEditor) {
        SetWindowTextW(hEditor, gcode.c_str());
        ApplySyntaxHighlighting(hEditor);
    }
}
LRESULT CALLBACK ParamEditProc(HWND hEd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_KEYDOWN) {
        if (wp == VK_RETURN) {
            wchar_t buf[32] = { 0 };
            GetWindowTextW(hEd, buf, 31);
            double val = _wtof(buf);
            if (val > 0.05 && val <= 100.0) {
                if (cadEngine.mode == CadToolMode::ChamferC) cadEngine.chamferSize = val;
                else cadEngine.filletRadius = val;
            }
            DestroyWindow(hEd);
            hParamEdit = NULL;
            InvalidateRect(hWndMain, NULL, FALSE);
            return 0;
        }
        if (wp == VK_ESCAPE) {
            DestroyWindow(hEd);
            hParamEdit = NULL;
            InvalidateRect(hWndMain, NULL, FALSE);
            return 0;
        }
    }
    else if (msg == WM_KILLFOCUS) {
        DestroyWindow(hEd);
        hParamEdit = NULL;
        InvalidateRect(hWndMain, NULL, FALSE);
        return 0;
    }
    return CallWindowProcW(origParamEditProc, hEd, msg, wp, lp);
}

void OpenParamInlineInput(HWND hWnd) {
    if (hParamEdit) { DestroyWindow(hParamEdit); hParamEdit = NULL; }
    RECT r = hitboxes.btnValInput;
    wchar_t cur[32];
    double v = (cadEngine.mode == CadToolMode::ChamferC) ? cadEngine.chamferSize : cadEngine.filletRadius;
    swprintf_s(cur, L"%.1f", v);

    hParamEdit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", cur,
        WS_CHILD | WS_VISIBLE | ES_CENTER | ES_AUTOHSCROLL,
        r.left, r.top, r.right - r.left, r.bottom - r.top, hWnd, (HMENU)ID_PARAM_INPUT, GetModuleHandle(NULL), NULL);
    HFONT f = UI::GetFont(14, true);
    SendMessageW(hParamEdit, WM_SETFONT, (WPARAM)f, TRUE);
    SendMessageW(hParamEdit, EM_SETSEL, 0, -1);
    SetFocus(hParamEdit);
    origParamEditProc = (WNDPROC)SetWindowLongPtrW(hParamEdit, GWLP_WNDPROC, (LONG_PTR)ParamEditProc);
}

void LoadFileToEditor(HWND hWnd) {
    OPENFILENAMEW ofn = { 0 };
    wchar_t szFile[260] = { 0 };
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hWnd;
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = sizeof(szFile) / sizeof(wchar_t);
    ofn.lpstrFilter = L"G-код (*.nc;*.txt)\0*.nc;*.txt\0Все файлы (*.*)\0*.*\0";
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST;

    if (GetOpenFileNameW(&ofn) == TRUE) {
        std::wstring text = GCodeParser::LoadRawText(ofn.lpstrFile);
        CreateEditor(hWnd);
        if (hEditor != NULL) {
            SetWindowTextW(hEditor, text.c_str());
            ApplySyntaxHighlighting(hEditor);
        }
        cadEngine.Clear();
        solidEngine.Clear();
        is3DViewMode = false;
        ToolData parsedData = GCodeParser::ParseString(text, appState.stock);
        currentPaths = parsedData.paths;
        currentZoom = 1.0f; currentPanX = 0.0f; currentPanY = 0.0f;
        InvalidateRect(hWnd, NULL, FALSE);
    }
}

void SaveTextToFile(HWND hWnd, const std::wstring& content, const wchar_t* defName, const wchar_t* filter, const wchar_t* defExt) {
    OPENFILENAMEW ofn = { 0 };
    wchar_t szFile[260] = { 0 };
    wcscpy_s(szFile, defName);
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hWnd;
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = sizeof(szFile) / sizeof(wchar_t);
    ofn.lpstrFilter = filter;
    ofn.lpstrDefExt = defExt;
    ofn.Flags = OFN_OVERWRITEPROMPT;

    if (GetSaveFileNameW(&ofn) == TRUE) {
        int utf8Len = WideCharToMultiByte(CP_UTF8, 0, content.c_str(), -1, NULL, 0, NULL, NULL);
        std::string utf8(utf8Len, '\0');
        WideCharToMultiByte(CP_UTF8, 0, content.c_str(), -1, &utf8[0], utf8Len, NULL, NULL);

        FILE* f = nullptr;
        _wfopen_s(&f, ofn.lpstrFile, L"wb");
        if (f) {
            fwrite(utf8.data(), 1, utf8.size() > 0 ? utf8.size() - 1 : 0, f);
            fclose(f);
        }
    }
}
LRESULT CALLBACK WindowProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {
    case WM_CREATE:
        hWndMain = hWnd;
        SetMenu(hWnd, CreateAppMenu());
        UpdateLanguage(hWnd);
        LoadLibraryW(L"Msftedit.dll");
        return 0;

    case WM_ERASEBKGND:
        return 1;

    case WM_SIZE:
        if (hEditor && appState.currentScreen == 1) CreateEditor(hWnd);
        InvalidateRect(hWnd, NULL, FALSE);
        return 0;

    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case ID_MENU_LANG_RU: appState.currentLang = 0; UpdateLanguage(hWnd); InvalidateRect(hWnd, NULL, FALSE); break;
        case ID_MENU_LANG_EN: appState.currentLang = 1; UpdateLanguage(hWnd); InvalidateRect(hWnd, NULL, FALSE); break;
        case ID_MENU_LANG_ZH: appState.currentLang = 2; UpdateLanguage(hWnd); InvalidateRect(hWnd, NULL, FALSE); break;
        case ID_MENU_THEME_LIGHT:
            appState.isDarkTheme = false;
            if (hEditor) { CreateEditor(hWnd); ApplySyntaxHighlighting(hEditor); }
            InvalidateRect(hWnd, NULL, FALSE);
            break;
        case ID_MENU_THEME_DARK:
            appState.isDarkTheme = true;
            if (hEditor) { CreateEditor(hWnd); ApplySyntaxHighlighting(hEditor); }
            InvalidateRect(hWnd, NULL, FALSE);
            break;
        case ID_MENU_EXIT: DestroyWindow(hWnd); break;
        }
        return 0;

    case WM_LBUTTONDOWN: {
        int x = LOWORD(lParam);
        int y = HIWORD(lParam);
        POINT pt = { x, y };

        if (PtInRect(&hitboxes.backBtn, pt)) {
            if (appState.currentScreen > 0) {
                appState.currentScreen = 0;
                if (hEditor) ShowWindow(hEditor, SW_HIDE);
                UpdateLanguage(hWnd);
                InvalidateRect(hWnd, NULL, FALSE);
            }
            return 0;
        }
        if (PtInRect(&hitboxes.forwardBtn, pt)) {
            if (appState.currentScreen == 0) {
                appState.currentScreen = 1;
                appState.activeTab = 0;
                CreateEditor(hWnd);
                UpdateLanguage(hWnd);
                InvalidateRect(hWnd, NULL, FALSE);
            }
            return 0;
        }

        if (appState.currentScreen == 1) {
            for (int i = 0; i < 4; i++) {
                if (PtInRect(&hitboxes.tabs[i], pt)) {
                    appState.activeTab = i;
                    if (i == 2) SyncLiveGCode(hWnd);
                    else CreateEditor(hWnd);
                    InvalidateRect(hWnd, NULL, FALSE);
                    return 0;
                }
            }

            if (appState.activeTab == 0) {
                if (PtInRect(&hitboxes.btnView2D, pt)) {
                    is3DViewMode = false;
                    InvalidateRect(hWnd, NULL, FALSE);
                    return 0;
                }
                if (PtInRect(&hitboxes.btnView3D, pt)) {
                    if (!solidEngine.isBuilt && cadEngine.points.size() >= 2) {
                        solidEngine.BuildFromSketch(cadEngine.points, appState.stock);
                    }
                    is3DViewMode = true;
                    currentPaths.clear();
                    InvalidateRect(hWnd, NULL, FALSE);
                    return 0;
                }
                if (PtInRect(&hitboxes.btnToggleSplit, pt)) {
                    splitPreviewOpen = !splitPreviewOpen;
                    if (splitPreviewOpen) SyncLiveGCode(hWnd);
                    else CreateEditor(hWnd);
                    InvalidateRect(hWnd, NULL, FALSE);
                    return 0;
                }
            }

            if (appState.activeTab == 1) {
                for (int i = 0; i < (int)toolLib.tools.size() && i < 8; ++i) {
                    if (PtInRect(&hitboxes.toolRows[i], pt)) {
                        toolLib.selectedIndex = i;
                        InvalidateRect(hWnd, NULL, FALSE);
                        return 0;
                    }
                }
                CncTool& t = toolLib.tools[toolLib.selectedIndex];
                if (PtInRect(&hitboxes.toolRadMinus, pt)) { t.noseRadius = std::max(0.1, t.noseRadius - 0.1); InvalidateRect(hWnd, NULL, FALSE); return 0; }
                if (PtInRect(&hitboxes.toolRadPlus, pt)) { t.noseRadius = std::min(25.0, t.noseRadius + 0.1); InvalidateRect(hWnd, NULL, FALSE); return 0; }
                if (PtInRect(&hitboxes.toolFeedMinus, pt)) { t.feedRate = std::max(0.02, t.feedRate - 0.02); InvalidateRect(hWnd, NULL, FALSE); return 0; }
                if (PtInRect(&hitboxes.toolFeedPlus, pt)) { t.feedRate = std::min(500.0, t.feedRate + 0.02); InvalidateRect(hWnd, NULL, FALSE); return 0; }
                if (PtInRect(&hitboxes.toolRpmMinus, pt)) { t.spindleRpm = std::max(100, t.spindleRpm - 100); InvalidateRect(hWnd, NULL, FALSE); return 0; }
                if (PtInRect(&hitboxes.toolRpmPlus, pt)) { t.spindleRpm = std::min(6000, t.spindleRpm + 100); InvalidateRect(hWnd, NULL, FALSE); return 0; }
                if (PtInRect(&hitboxes.toolDirToggle, pt)) { t.dirM04 = !t.dirM04; InvalidateRect(hWnd, NULL, FALSE); return 0; }
                if (PtInRect(&hitboxes.toolEnableToggle, pt)) { t.enabled = !t.enabled; InvalidateRect(hWnd, NULL, FALSE); return 0; }
            }
            if (appState.activeTab == 2) {
                auto regen = [&]() {
                    SyncLiveGCode(hWnd);
                    InvalidateRect(hWnd, NULL, FALSE);
                    };
                if (PtInRect(&hitboxes.postCtrlFanuc, pt)) { postSettings.controller = 0; regen(); return 0; }
                if (PtInRect(&hitboxes.postCtrlMazak, pt)) { postSettings.controller = 1; regen(); return 0; }
                if (PtInRect(&hitboxes.postModeG97, pt)) { postSettings.useCSS_G96 = false; regen(); return 0; }
                if (PtInRect(&hitboxes.postModeG96, pt)) { postSettings.useCSS_G96 = true;  regen(); return 0; }
                if (PtInRect(&hitboxes.postSpdMinus, pt)) { postSettings.spindleSpeed = std::max(100, postSettings.spindleSpeed - 100); regen(); return 0; }
                if (PtInRect(&hitboxes.postSpdPlus, pt)) { postSettings.spindleSpeed = std::min(6000, postSettings.spindleSpeed + 100); regen(); return 0; }
                if (PtInRect(&hitboxes.postCyclesToggle, pt)) { postSettings.useCyclesG71 = !postSettings.useCyclesG71; regen(); return 0; }
                if (PtInRect(&hitboxes.postRegenNC, pt)) { regen(); return 0; }
                if (PtInRect(&hitboxes.postSaveNC, pt) && hEditor) {
                    int len = GetWindowTextLengthW(hEditor);
                    std::wstring buf(len + 1, L'\0');
                    GetWindowTextW(hEditor, &buf[0], len + 1);
                    buf.resize(len);
                    SaveTextToFile(hWnd, buf, L"O0001.nc", L"G-код (*.nc)\0*.nc\0Все файлы (*.*)\0*.*\0", L"nc");
                    return 0;
                }
            }

            if (appState.activeTab == 3 && PtInRect(&hitboxes.setupExportBtn, pt)) {
                wchar_t line[256];
                std::wstring card = L"=== КАРТА НАЛАДКИ MANYA CAD/CAM ===\r\n";
                swprintf_s(line, L"Программа: O%s | Нуль: G%d | Заготовка: D%.1f x L%.1f\r\n\r\n",
                    appState.stock.progNum.c_str(), 53 + appState.stock.ustanov, appState.stock.diameter, appState.stock.overhang);
                card += line;
                for (const auto& t : toolLib.tools) {
                    if (!t.enabled) continue;
                    swprintf_s(line, L"T%02d%02d - %s | R%.2f | F%.2f | S%d\r\n",
                        t.slot, t.offset, t.name.c_str(), t.noseRadius, t.feedRate, t.spindleRpm);
                    card += line;
                }
                SaveTextToFile(hWnd, card, L"SetupSheet.txt", L"Текстовый файл (*.txt)\0*.txt\0", L"txt");
                return 0;
            }

            if (appState.activeTab == 0) {
                if (PtInRect(&hitboxes.toolAutoLine, pt)) { cadEngine.mode = CadToolMode::AutoLine; is3DViewMode = false; InvalidateRect(hWnd, NULL, FALSE); return 0; }
                if (PtInRect(&hitboxes.toolGuideX, pt)) { cadEngine.mode = CadToolMode::GuideX;   is3DViewMode = false; InvalidateRect(hWnd, NULL, FALSE); return 0; }
                if (PtInRect(&hitboxes.toolGuideZ, pt)) { cadEngine.mode = CadToolMode::GuideZ;   is3DViewMode = false; InvalidateRect(hWnd, NULL, FALSE); return 0; }
                if (PtInRect(&hitboxes.toolFilletR, pt)) { cadEngine.mode = CadToolMode::FilletR;  is3DViewMode = false; InvalidateRect(hWnd, NULL, FALSE); return 0; }
                if (PtInRect(&hitboxes.toolChamferC, pt)) { cadEngine.mode = CadToolMode::ChamferC; is3DViewMode = false; InvalidateRect(hWnd, NULL, FALSE); return 0; }

                if (PtInRect(&hitboxes.btnValInput, pt)) { OpenParamInlineInput(hWnd); return 0; }
                if (PtInRect(&hitboxes.btnValMinus, pt)) {
                    if (cadEngine.mode == CadToolMode::ChamferC) cadEngine.chamferSize = std::max(0.5, cadEngine.chamferSize - 0.5);
                    else cadEngine.filletRadius = std::max(0.5, cadEngine.filletRadius - 0.5);
                    if (solidEngine.isBuilt) solidEngine.BuildFromSketch(cadEngine.points, appState.stock);
                    if (splitPreviewOpen) SyncLiveGCode(hWnd);
                    InvalidateRect(hWnd, NULL, FALSE);
                    return 0;
                }
                if (PtInRect(&hitboxes.btnValPlus, pt)) {
                    if (cadEngine.mode == CadToolMode::ChamferC) cadEngine.chamferSize = std::min(20.0, cadEngine.chamferSize + 0.5);
                    else cadEngine.filletRadius = std::min(20.0, cadEngine.filletRadius + 0.5);
                    if (solidEngine.isBuilt) solidEngine.BuildFromSketch(cadEngine.points, appState.stock);
                    if (splitPreviewOpen) SyncLiveGCode(hWnd);
                    InvalidateRect(hWnd, NULL, FALSE);
                    return 0;
                }
                if (PtInRect(&hitboxes.btnClear, pt)) {
                    cadEngine.Clear();
                    solidEngine.Clear();
                    currentPaths.clear();
                    is3DViewMode = false;
                    if (hEditor) SetWindowTextW(hEditor, L"");
                    InvalidateRect(hWnd, NULL, FALSE);
                    return 0;
                }
                if (PtInRect(&hitboxes.btnUndo, pt)) {
                    cadEngine.Undo();
                    if (solidEngine.isBuilt) solidEngine.BuildFromSketch(cadEngine.points, appState.stock);
                    if (splitPreviewOpen) SyncLiveGCode(hWnd);
                    InvalidateRect(hWnd, NULL, FALSE);
                    return 0;
                }

                // 1. Построить твердотельную 3D-модель из эскиза
                if (PtInRect(&hitboxes.btnBuild3D, pt)) {
                    if (solidEngine.BuildFromSketch(cadEngine.points, appState.stock)) {
                        is3DViewMode = true;
                        currentPaths.clear();
                        if (splitPreviewOpen) SyncLiveGCode(hWnd);
                    }
                    InvalidateRect(hWnd, NULL, FALSE);
                    return 0;
                }

                // 2. Создать G/M-код по 3D-модели
                if (PtInRect(&hitboxes.btnGenNC, pt)) {
                    if (!solidEngine.isBuilt && cadEngine.points.size() >= 2) {
                        solidEngine.BuildFromSketch(cadEngine.points, appState.stock);
                    }
                    appState.activeTab = 2;
                    SyncLiveGCode(hWnd);
                    InvalidateRect(hWnd, NULL, FALSE);
                    return 0;
                }

                // Клик по холсту: в режиме 3D — начинаем вращение модели, в режиме 2D — ставим точку эскиза
                if (PtInRect(&hitboxes.viewportArea, pt)) {
                    if (is3DViewMode && currentPaths.empty()) {
                        isRotating3D = true;
                        lastMousePos = pt;
                        SetCapture(hWnd);
                        return 0;
                    }
                    currentPaths.clear();
                    if (cadEngine.HandleClick(pt, hitboxes.viewportArea, appState.stock, currentZoom, currentPanX, currentPanY)) {
                        if (solidEngine.isBuilt) solidEngine.BuildFromSketch(cadEngine.points, appState.stock);
                        if (splitPreviewOpen) SyncLiveGCode(hWnd);
                        InvalidateRect(hWnd, NULL, FALSE);
                    }
                    return 0;
                }
            }

            if (PtInRect(&hitboxes.btnOpenFile, pt)) { LoadFileToEditor(hWnd); return 0; }
            if (PtInRect(&hitboxes.btnSimulate, pt)) {
                SyncLiveGCode(hWnd);
                if (hEditor) {
                    int textLen = GetWindowTextLengthW(hEditor);
                    std::wstring buffer(textLen + 1, L'\0');
                    GetWindowTextW(hEditor, &buffer[0], textLen + 1);
                    ToolData parsedData = GCodeParser::ParseString(buffer, appState.stock);
                    currentPaths = parsedData.paths;
                    highlightPathIdx = -1;
                    is3DViewMode = false;
                    appState.activeTab = 0;
                    CreateEditor(hWnd);
                }
                InvalidateRect(hWnd, NULL, FALSE);
                return 0;
            }
        }
        if (appState.currentScreen == 0) {
            if (PtInRect(&hitboxes.newProject, pt)) {
                appState.currentScreen = 1;
                appState.activeTab = 0;
                cadEngine.Clear();
                solidEngine.Clear();
                is3DViewMode = false;
                cadEngine.snapStep = appState.snapStep;
                currentPaths.clear();
                CreateEditor(hWnd);
                UpdateLanguage(hWnd);
                InvalidateRect(hWnd, NULL, FALSE);
            }
            else if (PtInRect(&hitboxes.openFile, pt)) {
                appState.currentScreen = 1;
                appState.activeTab = 2;
                CreateEditor(hWnd);
                LoadFileToEditor(hWnd);
                UpdateLanguage(hWnd);
                InvalidateRect(hWnd, NULL, FALSE);
            }
            else if (PtInRect(&hitboxes.settings, pt)) {
                appState.currentScreen = 2;
                if (hEditor) ShowWindow(hEditor, SW_HIDE);
                UpdateLanguage(hWnd);
                InvalidateRect(hWnd, NULL, FALSE);
            }
        }

        if (appState.currentScreen == 2) {
            if (PtInRect(&hitboxes.cfgBackHome, pt)) {
                appState.currentScreen = 0;
                UpdateLanguage(hWnd);
                InvalidateRect(hWnd, NULL, FALSE);
                return 0;
            }
            if (PtInRect(&hitboxes.cfgThemeDark, pt)) { appState.isDarkTheme = true;  InvalidateRect(hWnd, NULL, FALSE); return 0; }
            if (PtInRect(&hitboxes.cfgThemeLight, pt)) { appState.isDarkTheme = false; InvalidateRect(hWnd, NULL, FALSE); return 0; }
            if (PtInRect(&hitboxes.cfgLangRu, pt)) { appState.currentLang = 0; UpdateLanguage(hWnd); InvalidateRect(hWnd, NULL, FALSE); return 0; }
            if (PtInRect(&hitboxes.cfgLangEn, pt)) { appState.currentLang = 1; UpdateLanguage(hWnd); InvalidateRect(hWnd, NULL, FALSE); return 0; }
            if (PtInRect(&hitboxes.cfgLangZh, pt)) { appState.currentLang = 2; UpdateLanguage(hWnd); InvalidateRect(hWnd, NULL, FALSE); return 0; }

            if (PtInRect(&hitboxes.cfgDMinus, pt)) { appState.stock.diameter = std::max(10.0, appState.stock.diameter - 5.0); InvalidateRect(hWnd, NULL, FALSE); return 0; }
            if (PtInRect(&hitboxes.cfgDPlus, pt)) { appState.stock.diameter = std::min(500.0, appState.stock.diameter + 5.0); InvalidateRect(hWnd, NULL, FALSE); return 0; }
            if (PtInRect(&hitboxes.cfgLMinus, pt)) { appState.stock.overhang = std::max(10.0, appState.stock.overhang - 5.0); InvalidateRect(hWnd, NULL, FALSE); return 0; }
            if (PtInRect(&hitboxes.cfgLPlus, pt)) { appState.stock.overhang = std::min(1000.0, appState.stock.overhang + 5.0); InvalidateRect(hWnd, NULL, FALSE); return 0; }

            if (PtInRect(&hitboxes.cfgSnapStep, pt)) {
                if (appState.snapStep < 0.8) appState.snapStep = 1.0;
                else if (appState.snapStep < 1.5) appState.snapStep = 2.0;
                else if (appState.snapStep < 3.0) appState.snapStep = 5.0;
                else appState.snapStep = 0.5;
                cadEngine.snapStep = appState.snapStep;
                InvalidateRect(hWnd, NULL, FALSE);
                return 0;
            }
            if (PtInRect(&hitboxes.cfgCtrlFanuc, pt)) { appState.controllerType = 0; InvalidateRect(hWnd, NULL, FALSE); return 0; }
            if (PtInRect(&hitboxes.cfgCtrlMazak, pt)) { appState.controllerType = 1; InvalidateRect(hWnd, NULL, FALSE); return 0; }
            if (PtInRect(&hitboxes.cfgWcsCycle, pt)) { appState.stock.ustanov = (appState.stock.ustanov % 3) + 1; InvalidateRect(hWnd, NULL, FALSE); return 0; }
            if (PtInRect(&hitboxes.cfgCoolantToggle, pt)) { appState.useCoolant = !appState.useCoolant; InvalidateRect(hWnd, NULL, FALSE); return 0; }
        }
        return 0;
    }
    case WM_LBUTTONUP:
        if (isRotating3D) {
            isRotating3D = false;
            ReleaseCapture();
        }
        return 0;

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hWnd, &ps);
        RECT rect;
        GetClientRect(hWnd, &rect);

        HDC memDC = CreateCompatibleDC(hdc);
        HBITMAP memBitmap = CreateCompatibleBitmap(hdc, rect.right, rect.bottom);
        HBITMAP oldBitmap = (HBITMAP)SelectObject(memDC, memBitmap);

        UI::DrawTopBar(memDC, rect, appState, hitboxes);

        if (appState.currentScreen == 0) {
            UI::DrawHomeScreen(memDC, rect, appState, hitboxes);
        }
        else if (appState.currentScreen == 2) {
            UI::DrawSettingsScreen(memDC, rect, appState, false, L"", false, hitboxes);
        }
        else {
            double paramVal = (cadEngine.mode == CadToolMode::ChamferC) ? cadEngine.chamferSize : cadEngine.filletRadius;
            UI::DrawWorkspace(memDC, rect, appState, (int)cadEngine.mode, paramVal,
                is3DViewMode, solidEngine.isBuilt, splitPreviewOpen,
                cadEngine.hoverX, cadEngine.hoverZ, currentZoom,
                postSettings, toolLib, hitboxes);
            if (appState.activeTab == 0) {
                if (!currentPaths.empty()) {
                    UI::DrawBackplot(memDC, hitboxes.viewportArea, appState, currentPaths, highlightPathIdx, currentZoom, currentPanX, currentPanY);
                }
                else if (is3DViewMode) {
                    solidEngine.Draw3D(memDC, hitboxes.viewportArea, appState, currentZoom, currentPanX, currentPanY);
                }
                else {
                    cadEngine.Draw(memDC, hitboxes.viewportArea, appState, currentZoom, currentPanX, currentPanY);
                }
            }
        }

        BitBlt(hdc, 0, 0, rect.right, rect.bottom, memDC, 0, 0, SRCCOPY);
        SelectObject(memDC, oldBitmap);
        DeleteObject(memBitmap);
        DeleteDC(memDC);

        EndPaint(hWnd, &ps);
        return 0;
    }

    case WM_MOUSEWHEEL: {
        POINT pt;
        GetCursorPos(&pt);
        ScreenToClient(hWnd, &pt);
        if (appState.currentScreen == 1 && appState.activeTab == 0 && PtInRect(&hitboxes.viewportArea, pt)) {
            short delta = GET_WHEEL_DELTA_WPARAM(wParam);
            float zoomFactor = (delta > 0) ? 1.1f : 0.9f;
            currentZoom *= zoomFactor;
            if (currentZoom < 0.1f) currentZoom = 0.1f;
            InvalidateRect(hWnd, NULL, FALSE);
        }
        return 0;
    }

    case WM_RBUTTONDOWN:
        if (appState.currentScreen == 1 && appState.activeTab == 0) {
            POINT pt = { LOWORD(lParam), HIWORD(lParam) };
            if (PtInRect(&hitboxes.viewportArea, pt)) {
                isPanning = true;
                lastMousePos.x = pt.x;
                lastMousePos.y = pt.y;
                SetCapture(hWnd);
            }
        }
        return 0;

    case WM_RBUTTONUP:
        isPanning = false;
        ReleaseCapture();
        return 0;

    case WM_MOUSEMOVE: {
        int x = LOWORD(lParam);
        int y = HIWORD(lParam);
        if (isRotating3D) {
            solidEngine.yaw += (x - lastMousePos.x) * 0.012f;
            solidEngine.pitch += (y - lastMousePos.y) * 0.012f;
            lastMousePos.x = x;
            lastMousePos.y = y;
            InvalidateRect(hWnd, NULL, FALSE);
        }
        else if (isPanning) {
            currentPanX += (x - lastMousePos.x);
            currentPanY += (y - lastMousePos.y);
            lastMousePos.x = x;
            lastMousePos.y = y;
            InvalidateRect(hWnd, NULL, FALSE);
        }
        else if (appState.currentScreen == 1 && appState.activeTab == 0 && !is3DViewMode) {
            POINT pt = { x, y };
            cadEngine.UpdateHover(pt, hitboxes.viewportArea, appState.stock, currentZoom, currentPanX, currentPanY);
            InvalidateRect(hWnd, NULL, FALSE);
        }
        return 0;
    }

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    default:
        return DefWindowProcW(hWnd, uMsg, wParam, lParam);
    }
}

int WINAPI wWinMain(_In_ HINSTANCE hInstance, _In_opt_ HINSTANCE hPrevInstance, _In_ LPWSTR lpCmdLine, _In_ int nShowCmd) {
    const wchar_t CLASS_NAME[] = L"ManyaCADWindowClass";
    WNDCLASSW wc = { 0 };
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)CreateSolidBrush(RGB(20, 25, 30));
    RegisterClassW(&wc);

    hWndMain = CreateWindowExW(0, CLASS_NAME, L"Manya CAD/CAM", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 1200, 800, NULL, NULL, hInstance, NULL);

    if (hWndMain == NULL) return 0;
    ShowWindow(hWndMain, nShowCmd);
    UpdateWindow(hWndMain);

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return 0;
}
