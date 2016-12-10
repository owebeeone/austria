
#if !defined(__QLI_QLI_GEOMETRY_H__)
#define __QLI_QLI_GEOMETRY_H__

#include "linear_simple.h"

namespace qli {

using ExprType = double;

const ExprType PI = 3.14159265358979323846;

using Vec = ls::vec<2, ExprType>;

using Extents = ls::mat<2, 2, ExprType>;

}

#endif  // __QLI_QLI_GEOMETRY_H__