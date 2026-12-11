#pragma once
#include <windows.h>
#include <vector>
#include <string>
#include "../sketch/sketch_types.h"
#include "../../core/types.h"

enum class FeatureKind {
    FaceEnd = 0,     // Подрезка торца
    CylinderOD = 1,  // Наружный цилиндр
    TaperCone = 2,   // Коническая поверхность
    Chamfer = 3,     // Фаска
    Fillet = 4       // Скругление / галтель
};

struct MachiningFeature {
    FeatureKind kind = FeatureKind::CylinderOD;
    double startDiam = 0.0;
    double endDiam = 0.0;
    double startZ = 0.0;
    double endZ = 0.0;
    double cornerParam = 0.0; // Значение фаски C или радиуса R
    std::wstring label;
};

struct Vec3D {
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
};

struct Quad3D {
    Vec3D v[4];
    double shade = 1.0;
    bool isCap = false;
};

class Solid3DEngine {
public:
    bool isBuilt = false;
    std::vector<SketchPoint> refinedProfile;     // Профиль с развёрнутыми фасками и радиусами
    std::vector<MachiningFeature> features;      // Распознанные 3D-элементы для CAM
    std::vector<Quad3D> meshQuads;               // Полигональная 3D-сетка тела вращения

    double volumeCm3 = 0.0;
    double massKg = 0.0;
    double stockRemovalPct = 0.0;

    float yaw = 0.65f;    // Угол поворота 3D-модели по горизонтали (рад)
    float pitch = 0.38f;  // Угол наклона 3D-модели по вертикали (рад)

    void Clear();
    bool BuildFromSketch(const std::vector<SketchPoint>& sketchPoints, const StockParams& stock);
    void Draw3D(HDC hdc, RECT vp, const AppState& state, float zoom, float panX, float panY) const;
};
