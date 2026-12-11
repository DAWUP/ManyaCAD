#define NOMINMAX
#include "postprocessor.h"
#include "fanuc_post.h"
#include <windows.h>
#include <cstdio>
#include <cmath>

static std::wstring AsciiToWideCRLF(const std::string& s) {
    std::string crlf;
    crlf.reserve(s.size() + 64);
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '\n' && (i == 0 || s[i - 1] != '\r')) {
            crlf.push_back('\r');
        }
        crlf.push_back(s[i]);
    }
    int len = MultiByteToWideChar(CP_UTF8, 0, crlf.c_str(), (int)crlf.size(), NULL, 0);
    std::wstring res(len, 0);
    MultiByteToWideChar(CP_UTF8, 0, crlf.c_str(), (int)crlf.size(), &res[0], len);
    return res;
}

std::wstring PostProcessor::GenerateFrom3D(const Solid3DEngine& model, const StockParams& stock, const PostSettings& cfg, const ToolLibrary& lib) {
    if (!model.isBuilt || model.refinedProfile.size() < 2) {
        return L"(Postprocessor 3D: snachala postroyte 3D-model po eskizu!)\r\n";
    }

    const CncTool* roughTool = lib.GetFirstEnabled(ToolCategory::RoughOD);
    const CncTool* finTool = lib.GetFirstEnabled(ToolCategory::FinishOD);

    ManyaCAM::PostConfig pcfg;
    pcfg.program_number = _wtoi(stock.progNum.c_str());
    if (pcfg.program_number <= 0) pcfg.program_number = 1;
    pcfg.program_comment = (cfg.controller == 0) ? "MANYA 3D-CAM FANUC ISO" : "MANYA 3D-CAM MAZATROL";

    pcfg.tool_number = roughTool ? roughTool->slot : 1;
    pcfg.tool_offset = roughTool ? roughTool->offset : 1;
    pcfg.use_constant_surface_speed = cfg.useCSS_G96;
    pcfg.max_spindle_rpm = cfg.useCSS_G96 ? cfg.maxRpmG50 : (roughTool ? roughTool->spindleRpm : cfg.spindleSpeed);
    pcfg.cutting_speed_vc = roughTool ? roughTool->spindleRpm : cfg.spindleSpeed;
    pcfg.use_coolant = cfg.useCoolant;
    pcfg.use_spaces = true;
    pcfg.output_eob_semicolon = false;

    double roughFeed = roughTool ? roughTool->feedRate : 0.25;
    double finFeed = finTool ? finTool->feedRate : 0.15;

    // Формируем CL-Data напрямую из твёрдотельной 3D-модели (refinedProfile с фасками и скруглениями)
    std::vector<ManyaCAM::CLCommand> clCommands;
    clCommands.reserve(model.refinedProfile.size());

    for (size_t i = 0; i < model.refinedProfile.size(); ++i) {
        ManyaCAM::CLCommand cmd;
        cmd.type = (i == 0) ? ManyaCAM::MotionType::Rapid : ManyaCAM::MotionType::Linear;
        cmd.x_radius = model.refinedProfile[i].x * 0.5;
        cmd.z = model.refinedProfile[i].z;
        cmd.feed = finFeed;

        if (i > 0) {
            double dz = std::abs(model.refinedProfile[i].z - model.refinedProfile[i - 1].z);
            double dx = std::abs(model.refinedProfile[i].x - model.refinedProfile[i - 1].x);
            if (dz < 0.01 && dx > 0.1) cmd.comment = "3D_FACE";
            else if (dx < 0.01 && dz > 0.1) cmd.comment = "3D_CYLINDER";
            else cmd.comment = "3D_TAPER_OR_CORNER";
        }
        clCommands.push_back(cmd);
    }

    ManyaCAM::FanucTurnPostProcessor post(pcfg);
    std::string ncCode;

    if (cfg.useCyclesG71) {
        ncCode = post.GenerateG71RoughingCycle(
            clCommands,
            stock.diameter,
            1.5,        // Глубина резания на сторону U1.5
            0.5,        // Отскок R0.5
            0.3,        // Припуск под чистовую по X U0.3
            0.15,       // Припуск под чистовую по Z W0.15
            roughFeed,
            finFeed,
            finTool != nullptr
        );
    }
    else {
        ncCode = post.GenerateProgram(clCommands, stock.diameter);
    }

    wchar_t meta[160];
    swprintf_s(meta, L"(3D SOLID BODY: VOL=%.2f CM3 | MASS=%.3f KG | FEATURES=%d)\r\n",
        model.volumeCm3, model.massKg, (int)model.features.size());

    return L"%\r\n" + std::wstring(meta) + AsciiToWideCRLF(ncCode) + L"%\r\n";
}
