#pragma once
#include <windows.h>
#include <string>

#define APP_CURRENT_VERSION L"0.18.0"
#define GITHUB_OWNER        L"DAWUP"
#define GITHUB_REPO         L"manya-cad-cam"
#define GITHUB_TOKEN        L""   // Если репозиторий Private — вставьте сюда токен L"ghp_..."

struct UpdateInfo {
    bool checked = false;
    bool hasError = false;
    bool updateAvailable = false;
    std::wstring latestVersion;
    std::wstring downloadUrl;
    std::wstring statusText;
};

class GitHubUpdater {
public:
    static UpdateInfo CheckForUpdates(int lang);
    static bool DownloadAndApplyUpdate(const std::wstring& downloadUrl, HWND hWndMain);
};
