#pragma once
#include <windows.h>
#include <string>
#include <vector>
#include "types.h"
#include "../cnc/postprocessor.h"
#include "../cnc/tools.h"

struct UIHitboxes {
    RECT newProject;
    RECT openFile;
    RECT settings;
    RECT backBtn;
    RECT forwardBtn;
    RECT editorArea;
    RECT viewportArea;
    RECT btnToggleSplit;

    // Переключатель вида 2D Эскиз / 3D Модель
    RECT btnView2D;
    RECT btnView3D;

    // Инструменты черчения (CAD — вкладка 0)
    RECT toolAutoLine;
    RECT toolGuideX;
    RECT toolGuideZ;
    RECT toolFilletR;
    RECT toolChamferC;
    RECT btnValMinus;
    RECT btnValPlus;
    RECT btnValInput;

    // Действия CAD -> 3D -> CAM
    RECT btnClear;
    RECT btnUndo;
    RECT btnBuild3D;
    RECT btnGenNC;
    RECT btnOpenFile;
    RECT btnSimulate;
    RECT tabs[4];

    // Панель инструментов (вкладка 1)
    RECT toolRows[8];
    RECT toolRadMinus, toolRadPlus;
    RECT toolFeedMinus, toolFeedPlus;
    RECT toolRpmMinus, toolRpmPlus;
    RECT toolDirToggle;
    RECT toolEnableToggle;

    // Панель постпроцессора (вкладка 2)
    RECT postCtrlFanuc;
    RECT postCtrlMazak;
    RECT postModeG97;
    RECT postModeG96;
    RECT postSpdMinus;
    RECT postSpdPlus;
    RECT postCyclesToggle;
    RECT postRegenNC;
    RECT postSaveNC;

    // Карта наладки (вкладка 3)
    RECT setupExportBtn;

    // Экран настроек (Settings)
    RECT cfgBackHome;
    RECT cfgThemeDark;
    RECT cfgThemeLight;
    RECT cfgLangRu;
    RECT cfgLangEn;
    RECT cfgLangZh;
    RECT cfgDMinus;
    RECT cfgDPlus;
    RECT cfgLMinus;
    RECT cfgLPlus;
    RECT cfgSnapStep;
    RECT cfgCtrlFanuc;
    RECT cfgCtrlMazak;
    RECT cfgWcsCycle;
    RECT cfgCoolantToggle;

    // Блок обновления из GitHub
    RECT cfgUpdCheck;
    RECT cfgUpdInstall;
    RECT cfgUpdAutoToggle;
};

class UI {
public:
    static void DrawTopBar(HDC hdc, RECT rect, const AppState& state, UIHitboxes& outRects);
    static void DrawHomeScreen(HDC hdc, RECT rect, const AppState& state, UIHitboxes& outRects);
    static void DrawSettingsScreen(HDC hdc, RECT rect, const AppState& state, bool autoCheckUpd, const std::wstring& updStatus, bool updReady, UIHitboxes& outRects);
    static void DrawWorkspace(HDC hdc, RECT rect, const AppState& state, int activeCadTool, double cadParamVal,
        bool is3DView, bool has3DModel, bool splitPreviewOpen, double cursorX, double cursorZ, float zoom,
        const PostSettings& postCfg, const ToolLibrary& toolLib, UIHitboxes& outRects);
    static void DrawBackplot(HDC hdc, RECT rect, const AppState& state, const std::vector<ToolPath>& paths,
        int highlightIdx, float& zoom, float& panX, float& panY);
    static HFONT GetFont(int size, bool bold = false);
};
