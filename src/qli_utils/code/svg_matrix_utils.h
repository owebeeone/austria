#if !defined(__SVG_SVG_MATRIX_UTILS_H__)
#define __SVG_SVG_MATRIX_UTILS_H__

#include "svg_path.h"

#include <cmath>

namespace svg_path {

using Matrix = ls::mat<3, 3, SvgType>;

inline Vec2D rotVec(SvgType angle) {
  auto cosr = std::cos(angle);
  auto sinr = std::sin(angle);
  return Vec2D{cosr, sinr};
}

// 2d rotate matrix.
inline Matrix matRot(SvgType angle) {
  auto cosr = std::cos(angle);
  auto sinr = std::sin(angle);

  return Matrix{
    {cosr, sinr, 0}, 
    {-sinr, cosr, 0},
    {0, 0, 1}
  };
}

// Rotation matrix
inline Matrix matRot(const Vec2D& unitLenVec) {
  return Matrix{
    { unitLenVec(0), unitLenVec(1), 0},
    {-unitLenVec(1), unitLenVec(0), 0},
    {0, 0, 1}
  };
}

// Scale matrix
inline Matrix matScale(const Vec2D& scale) {
  return Matrix{
    {scale(0), 0, 0},
    {0, scale(1), 0},
    {0, 0, 1}
  };
}

// Scale matrix
inline Matrix matScale(SvgType scale) {
  return Matrix{
    {scale, 0, 0},
    {0, scale, 0},
    {0, 0, 1}
  };
}

// Translation matrix
inline Matrix matTrans(const Vec2D& trans) {
  return Matrix{
    {1, 0, trans(0)},
    {0, 1, trans(1)},
    {0, 0, 1}
  };
}

}

#endif  // __SVG_SVG_MATRIX_UTILS_H__