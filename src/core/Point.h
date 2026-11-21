#pragma once

#include <cmath>

namespace tsim
{

// 画布网格：20 逻辑像素一格
constexpr int kGridSize = 20;

struct Point
{
    double mX = 0.0;
    double mY = 0.0;
};

inline bool operator==(const Point& lhs, const Point& rhs)
{
    return lhs.mX == rhs.mX && lhs.mY == rhs.mY;
}

inline bool operator!=(const Point& lhs, const Point& rhs)
{
    return !(lhs == rhs);
}

inline Point snapToGrid(const Point& point)
{
    return Point{ std::round(point.mX / kGridSize) * kGridSize,
                  std::round(point.mY / kGridSize) * kGridSize };
}

// 把网格点编码成整数，供并查集使用（画布范围内唯一）
inline int gridKey(const Point& point)
{
    const int gridX = static_cast<int>(std::lround(point.mX / kGridSize));
    const int gridY = static_cast<int>(std::lround(point.mY / kGridSize));
    return gridY * 1000 + gridX;
}

} // namespace tsim
