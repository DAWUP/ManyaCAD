#pragma once
#include <vector>

enum class CadToolMode {
    AutoLine = 0,   // Автолиния (непрерывный контур с привязкой)
    GuideX = 1,     // Вспомогательная горизонтальная линия (диаметр X)
    GuideZ = 2,     // Вспомогательная вертикальная линия (длина Z)
    FilletR = 3,    // Скругление угла (,R)
    ChamferC = 4    // Фаска угла (,C)
};

struct GuideLine {
    bool isHorizontalX; // true = диаметр X, false = длина Z
    double value;       // Значение X (диаметр) или Z (мм)
};

struct SketchPoint {
    double x;           // Диаметр X (мм)
    double z;           // Координата Z (мм, <= 0)
    double chamfer;     // Фаска на вершине ,C (мм)
    double radius;      // Скругление на вершине ,R (мм)
};
