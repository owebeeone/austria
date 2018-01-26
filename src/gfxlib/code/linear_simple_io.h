
#if !defined(__GFXLIB_LINEAR_SIMPLE_IO_H__)
#define __GFXLIB_LINEAR_SIMPLE_IO_H__

#include "linear_simple.h"

#include <ostream>

namespace ls {

template <unsigned N, typename T>
std::ostream& operator<<(std::ostream& out, const vec<N, T>& v) {
  out << "{";
  for (int i = 0; i < N; ++i) {
    out << v(i);
    if (i != N-1) {
      out << ", ";
    }
  }
  out << "}";
  return out;
}

template <unsigned M, unsigned N, typename T>
std::ostream& operator<<(std::ostream& out, const mat<M, N, T>& v) {
  out << "{";
  for (int i = 0; i < M; ++i) {
    out << v(i);
    if (i != M-1) {
      out << ", ";
    }
  }
  out << "}";
  return out;
}

}

#endif  // __GFXLIB_LINEAR_SIMPLE_IO_H__
