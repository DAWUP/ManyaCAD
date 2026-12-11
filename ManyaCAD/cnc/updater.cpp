#include "updater.h"
#include <vector>
#include <cstdio>

static std::string ExtractJsonString(const std::string& json, const std::string& key, size_t startPos = 0) {
    std::string pattern = "\"" + key + "\"";
    size_t pos = json.find(pattern, startPos);
    if (pos == std::string::npos) return "";
    pos = json.find(':', pos + pattern.size());
    if (pos == std::string::npos) return "";
    size_t q1 = json.find('"', pos + 1);
    if (q1 == std::string::npos) return "";
    size_t q2 = json.find('"', q1 + 1);
    if (q2 == std::string::npos) return "";
    return json.substr(q1 + 1, q2 - q1 - 1);
}

static std::wstring Utf8ToWide(const std::string& str) {
    if (str.empty()) return L"";
    int len = MultiByteToWideChar(CP_UTF8, 0, str.c_str(), (int)str.size(), NULL, 0);
    std::wstring res(len, 0);
    MultiByteToWideChar(CP_UTF8, 0, str.c_str(), (int)str.size(), &res[0], len);
    return res;
}

static std::wstring NormalizeVer(const std::wstring& v) {
    std::wstring res = v;
    if (!res.empty() && (res[0] == L'v' || res[0] == L'V')) res.erase(0, 1);
    return res;
}

static std::string RunCurlToMemory(const std::wstring& cmdLine) {
    SECURITY_ATTRIBUTES sa = { sizeof(sa), NULL, TRUE };
    HANDLE hRead = NULL, hWrite = NULL;
    if (!CreatePipe(&hRead, &hWrite, &sa, 0)) return "";
    SetHandleInformation(hRead, HANDLE_FLAG_INHERIT, 0);

    STARTUPINFOW si = { sizeof(si) };
    si.dwFlags = STARTF_USESHOWWINDOW | STARTF_USESTDHANDLES;
    si.wShowWindow = SW_HIDE;
    si.hStdOutput = hWrite;
    si.hStdError = hWrite;

    PROCESS_INFORMATION pi = { 0 };
    std::wstring mutableCmd = cmdLine;
    BOOL ok = CreateProcessW(NULL, &mutableCmd[0], NULL, NULL, TRUE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi);
    CloseHandle(hWrite);

    if (!ok) {
        CloseHandle(hRead);
        return "";
    }

    std::string output;
    char buf[4096];
    DWORD bytesRead = 0;
    while (ReadFile(hRead, buf, sizeof(buf), &bytesRead, NULL) && bytesRead > 0) {
        output.append(buf, bytesRead);
    }

    WaitForSingleObject(pi.hProcess, 10000);
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    CloseHandle(hRead);
    return output;
}
UpdateInfo GitHubUpdater::CheckForUpdates(int lang) {
    UpdateInfo info;
    info.checked = true;

    wchar_t cmd[768];
    swprintf_s(cmd, L"curl.exe -sL --connect-timeout 8 -H \"User-Agent: Mozilla/5.0\" \"https://github.com\"");

    std::string response = RunCurlToMemory(cmd);
    if (response.empty()) {
        info.hasError = true;
        info.statusText = (lang == 0) ? L"Нет ответа от GitHub (проверьте интернет)"
            : (lang == 1 ? L"No response from GitHub" : L"GitHub 无响应");
        return info;
    }

    // 1. Ищем тег версии в HTML (/DAWUP/manya-cad-cam/releases/tag/v0.20.5) или в JSON ("tag_name")
    std::string tag = ExtractJsonString(response, "tag_name");
    if (tag.empty()) {
        std::string marker = "/DAWUP/manya-cad-cam/releases/tag/";
        size_t pos = response.find(marker);
        if (pos != std::string::npos) {
            pos += marker.size();
            size_t endPos = response.find_first_of("\"'<> \r\n", pos);
            if (endPos != std::string::npos) {
                tag = response.substr(pos, endPos - pos);
            }
        }
    }

    if (tag.empty()) {
        info.hasError = true;
        info.statusText = (lang == 0) ? L"Релизы не найдены на странице GitHub"
            : (lang == 1 ? L"No releases found" : L"未找到发行版本");
        return info;
    }

    info.latestVersion = NormalizeVer(Utf8ToWide(tag));

    // 2. Ищем прямую ссылку на скачивание (.exe / .zip) на странице релиза
    std::string dlMarker = "/DAWUP/manya-cad-cam/releases/download/";
    size_t dlPos = response.find(dlMarker);
    if (dlPos != std::string::npos) {
        size_t dlEnd = response.find_first_of("\"'<> \r\n", dlPos);
        if (dlEnd != std::string::npos) {
            std::string relPath = response.substr(dlPos, dlEnd - dlPos);
            info.downloadUrl = L"https://github.com" + Utf8ToWide(relPath);
        }
    }
    if (info.downloadUrl.empty()) {
        info.downloadUrl = L"https://github.com" + Utf8ToWide(tag);
    }

    if (info.latestVersion != APP_CURRENT_VERSION) {
        info.updateAvailable = true;
        wchar_t msg[160];
        if (lang == 0) swprintf_s(msg, L"Доступна новая версия: v%s (установлена v%s)", info.latestVersion.c_str(), APP_CURRENT_VERSION);
        else if (lang == 1) swprintf_s(msg, L"New version available: v%s (installed v%s)", info.latestVersion.c_str(), APP_CURRENT_VERSION);
        else swprintf_s(msg, L"发现新版本: v%s (当前 v%s)", info.latestVersion.c_str(), APP_CURRENT_VERSION);
        info.statusText = msg;
    }
    else {
        info.updateAvailable = false;
        wchar_t msg[160];
        if (lang == 0) swprintf_s(msg, L"У вас актуальная версия v%s", APP_CURRENT_VERSION);
        else if (lang == 1) swprintf_s(msg, L"You are up to date (v%s)", APP_CURRENT_VERSION);
        else swprintf_s(msg, L"已是最新版本 v%s", APP_CURRENT_VERSION);
        info.statusText = msg;
    }

    return info;
}

bool GitHubUpdater::DownloadAndApplyUpdate(const std::wstring& downloadUrl, HWND hWndMain) {
    if (downloadUrl.empty()) return false;

    // Если в релизе прикреплён только архив или страница релиза (не прямой .exe) — открываем в браузере
    if (downloadUrl.find(L".exe") == std::wstring::npos) {
        ShellExecuteW(NULL, L"open", downloadUrl.c_str(), NULL, NULL, SW_SHOWNORMAL);
        return true;
    }

    wchar_t cmd[1024];
    swprintf_s(cmd, L"curl.exe -sL -H \"User-Agent: Mozilla/5.0\" \"%s\"", downloadUrl.c_str());
    std::string exeData = RunCurlToMemory(cmd);
    if (exeData.size() < 10240) return false;

    std::wstring tempExe = L"C:\\Windows\\Temp\\ManyaCAD_new.exe";
    std::wstring batPath = L"C:\\Windows\\Temp\\ManyaCAD_update.bat";

    HANDLE hFile = CreateFileW(tempExe.c_str(), GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hFile == INVALID_HANDLE_VALUE) return false;
    DWORD written = 0;
    WriteFile(hFile, exeData.data(), (DWORD)exeData.size(), &written, NULL);
    CloseHandle(hFile);

    wchar_t currentExe[MAX_PATH];
    GetModuleFileNameW(NULL, currentExe, MAX_PATH);

    FILE* f = nullptr;
    _wfopen_s(&f, batPath.c_str(), L"w");
    if (!f) return false;
    fwprintf(f, L"@echo off\n");
    fwprintf(f, L"timeout /t 1 /nobreak > nul\n");
    fwprintf(f, L"move /y \"%s\" \"%s\"\n", tempExe.c_str(), currentExe);
    fwprintf(f, L"start \"\" \"%s\"\n", currentExe);
    fwprintf(f, L"del \"%%~f0\"\n");
    fclose(f);

    ShellExecuteW(NULL, L"open", batPath.c_str(), NULL, NULL, SW_HIDE);
    PostMessageW(hWndMain, WM_CLOSE, 0, 0);
    return true;
}
