
#if !defined(__QLI_QLI_RENDER_H__)
#define __QLI_QLI_RENDER_H__

#include "qli_geometry.h"

namespace qli {

class QliRender {
public:

  QliRender(const Extents& extents) 
    : extents(extents)
  {}

  virtual ~QliRender() = default;

  // Needle state;
  virtual void needle(bool isOn) = 0;

  // Draws circular arc.
  virtual void arc(
    const Vec& start,
    ExprType radius,
    ExprType start_angle,
    ExprType angle_range,
    bool arcb,
    bool sweep,
    const Vec& end) = 0;

  // Draws a cubic bezier.
  virtual void cubicBezier(
    const qli::Vec& start,
    const qli::Vec& cp1,
    const qli::Vec& cp2,
    const qli::Vec& end) = 0;

  // Draws a cubic bezier.
  virtual void cubicBezier(
    const ls::vec<4, qli::Vec>& control_vec) = 0;

  // Draws line.
  virtual void line(const Vec& start, const Vec& end) = 0;

  // End sequence.
  virtual void endSequence() = 0;

  const Extents extents;
};

}

#endif  // __QLI_QLI_RENDER_H__