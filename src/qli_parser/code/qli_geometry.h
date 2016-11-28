
#if !defined(__QLI_QLI_GEOMETRY_H__)
#define __QLI_QLI_GEOMETRY_H__

#include "linear_simple.h"

namespace qli {

using ExprType = double;

const ExprType PI = 3.14159265358979323846;

using Vec = ls::vec<2, ExprType>;

struct Extents {
  Vec min_loc;
  Vec max_loc;
};

}

#endif  // __QLI_QLI_GEOMETRY_H__