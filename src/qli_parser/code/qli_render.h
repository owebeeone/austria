
#if !defined(__QLI_QLI_RENDER_H__)
#define __QLI_QLI_RENDER_H__

#include "qli_geometry.h"

namespace qli {

class QliRender {
public:

  // Sets the region.
  virtual void setExtents(const Extents& extents) = 0;

  // Needle state;
  virtual void needle(bool isOn) = 0;

  // Draws circular arc.
  virtual void arc(
    const Vec& start, ExprType radius, bool arc, bool sweep, const Vec& end) = 0;

  // Draws line.
  virtual void line(const Vec& start, const Vec& end) = 0;

};

}

#endif  // __QLI_QLI_RENDER_H__