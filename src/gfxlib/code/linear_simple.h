
#if !defined(__GFXLIB_LINEAR_SIMPLE_H__)
#define __GFXLIB_LINEAR_SIMPLE_H__

// Simple linear algebra header only template library.
//
// Basic vector and matrix ops. The vector and matrix sizes are fixed at
// compile time which should allow for easier compiler inlining.
//
// This makes no attempt to optimize, it hopefully lets the compliler
// do optimizations, however large matricies will probably be harder
// for the compiler to optimize since this library creates plenty
// of temporary objects if used naievly.
//

#include <initializer_list>
#include <functional>

namespace ls {

template <typename T1, typename T2>
struct prmo {
  typedef decltype((T1)0 + (T2)0) add_type;
  typedef decltype((T1)0 - (T2)0) sub_type;
  typedef decltype((T1)0 * (T2)0) mul_type;

  inline static add_type add(const T1& v1, const T2& v2) {
    return v1 + v2;
  }

  inline static add_type sub(const T1& v1, const T2& v2) {
    return v1 - v2;
  }

  inline static add_type mul(const T1& v1, const T2& v2) {
    return v1 * v2;
  }
};

template <unsigned int N, typename T>
class vec;

template <typename T1, unsigned N, typename T2>
struct prmo<T1, vec<N, T2>> {
  typedef vec<N, typename prmo<T1, T2>::add_type> add_type;
  typedef vec<N, typename prmo<T1, T2>::sub_type> sub_type;
  typedef vec<N, typename prmo<T1, T2>::mul_type> mul_type;

  inline static add_type add(const T1& v1, const vec<N, T2>& v2) {
    return v1 + v2;
  }

  inline static add_type sub(const T1& v1, const vec<N, T2>& v2) {
    return v1 - v2;
  }

  inline static add_type mul(const T1& v1, const vec<N, T2>& v2) {
    return v2.scale(v1);
  }
};

template <typename T>
struct identity {
  static const T I;
};
template <typename T>
const T identity<T>::I = {1};

// Basic fixed size vector.
template <unsigned int N, typename T>
class vec {
public:
  typedef T type;
  enum { size = N };

  vec() {
    for (unsigned int i = 0; i < N; ++i) {
      val[i] = T();
    }
  }

  template <typename T2>
  vec(const vec<N, T2>& other) {
    for (unsigned int i = 0; i < N; ++i) {
      val[i] = other.val[i];
    }
  }

  vec(const std::initializer_list<T>& initializer) {
    auto iter = initializer.begin();
    auto end = initializer.end();
    T* viter = val;
    for (;iter != end; ++iter) {
      *viter++ = *iter;
    }
    while (viter < val + N) {
      *viter++ = T();
    }
  };

  vec(const vec& other) = default;
  vec& operator=(const vec& other) = default;
  
  template <typename T2>
  vec& operator=(const vec<N, T2>& other) {
    for (unsigned int i = 0; i < N; ++i) {
      val[i] = other.val[i];
    }
    return * this;
  }

  vec operator-() const {
    vec result;
    for (unsigned int i = 0; i < N; ++i) {
      result.val[i] = -val[i];
    }
    return result;
  }

  template <typename T2>
  bool operator==(const vec<N, T2>& other) const {
    for (unsigned int i = 0; i < N; ++i) {
      if (val[i] != other.val[i]) {
        return false;
      }
    }
    return true;
  }

  template <typename T2>
  bool operator!=(const vec<N, T2>& other) const {
    return !(*this == other);
  }

  // scalar * vec
  template <typename T1>
  vec<N, typename prmo<T,T1>::mul_type> scale(const T1& scalar) const {
    vec<N, typename prmo<T,T1>::mul_type> result;
    for (unsigned int j = 0; j < N; ++j) {
      result(j) = scalar * (*this)(j);
    }
    return result;
  }

  T& operator()(unsigned i) {
    return val[i];
  }

  T operator()(unsigned i) const {
    return val[i];
  }

  T val[N];
};

template <unsigned N, typename T1, typename T2>
vec<N, typename prmo<T1,T2>::add_type> operator+(const vec<N, T1>& v1, const vec<N, T2>& v2) {
  vec<N, typename prmo<T1,T2>::add_type> result;
  for (unsigned int i = 0; i < N; ++i) {
    result.val[i] = v1.val[i] + v2.val[i];
  }
  return result;
}

template <unsigned N, typename T1, typename T2>
vec<N, typename prmo<T1,T2>::sub_type> operator-(const vec<N, T1>& v1, const vec<N, T2>& v2) {
  vec<N, typename prmo<T1,T2>::sub_type> result;
  for (unsigned int i = 0; i < N; ++i) {
    result.val[i] = v1.val[i] - v2.val[i];
  }
  return result;
}

// DOT product
template <unsigned N, typename T1, typename T2>
typename prmo<T1,T2>::mul_type operator*(const vec<N, T1>& v1, const vec<N, T2>& v2) {
  typename prmo<T1,T2>::mul_type result{};
  for (unsigned int i = 0; i < N; ++i) {
    result = result + prmo<T1, T2>::mul(v1.val[i], v2.val[i]);
  }
  return result;
}

// dist2 - distance squared between two vectors
template <unsigned N, typename T1, typename T2>
typename prmo<T1,T2>::sub_type dist2(const vec<N, T1>& v1, const vec<N, T2>& v2) {
  auto diff = v1 - v2;
  return diff * diff;
}

// vec element wise min
template <unsigned N, typename T1, typename T2>
vec<N, typename prmo<T1,T2>::add_type> min(const vec<N, T1>& v1, const vec<N, T2>& v2) {
  vec<N, typename prmo<T1,T2>::add_type> result;
  for (unsigned int i = 0; i < N; ++i) {
    result.val[i] = v1.val[i] > v2.val[i] ? v2.val[i] : v1.val[i];
  }
  return result;
}

// vec element wise max
template <unsigned N, typename T1, typename T2>
vec<N, typename prmo<T1,T2>::add_type> max(const vec<N, T1>& v1, const vec<N, T2>& v2) {
  vec<N, typename prmo<T1,T2>::add_type> result;
  for (unsigned int i = 0; i < N; ++i) {
    result.val[i] = v1.val[i] < v2.val[i] ? v2.val[i] : v1.val[i];
  }
  return result;
}

// vec3 cross product
template <typename T1, typename T2>
vec<3, typename prmo<T1,T2>::mul_type> cross(const vec<3, T1>& u, const vec<3, T2>& v) {
  return vec<3, typename prmo<T1,T2>::mul_type> {
    u(1) * v(2) - u(2) * v(1), 
    u(2) * v(0) - u(0) * v(2), 
    u(0) * v(1) - u(1) * v(0), 
  };
}

// vec Hadmond product. element-wise multiplication.
template <unsigned N, typename T1, typename T2>
vec<N, typename prmo<T1, T2>::mul_type> had_prod(const vec<N, T1>& v1, const vec<N, T2>& v2) {
  vec<N, typename prmo<T1, T2>::mul_type> result;
  for (unsigned int i = 0; i < N; ++i) {
    result.val[i] = prmo<T1, T2>::mul(v1.val[i], v2.val[i]);
  }
  return result;
}

// Returns a vector with the given function applied to all elements in the parameter vector.
template <typename F, unsigned N, typename T1>
auto apply_func(F func, const vec<N, T1>& v1) {
  vec<N, decltype(func(T1{ 0 }))> result;
  for (unsigned int i = 0; i < N; ++i) {
    result.val[i] = func(v1.val[i]);
  }
  return result;
}

// Takes a vector of vector and splits out an index.
template <unsigned I, unsigned N, unsigned M, typename T1>
auto slice_vec(const vec<N, vec<M, T1>>& v1) {
  auto func = [](const vec<M, T1>& v) -> auto { return v.val[I]; };
  return apply_func(func, v1);
}

// Takes a vector of vector and splits out an index passed as a parameter.
template <unsigned N, unsigned M, typename T1>
auto slice_vec(unsigned i, const vec<N, vec<M, T1>>& v1) {
  auto func = [i](const vec<M, T1>& v) -> auto { return v.val[i]; };
  return apply_func(func, v1);
}

template <unsigned M, unsigned N, typename T>
class mat {
public:
  typedef vec<N, T> vtype;
  typedef typename vec<N, T>::type type;

  mat() {
    for (unsigned int i = 0; i < M; ++i) {
      vecs[i] = vtype();
    }
  }

  mat(const mat& other) = default;
  mat& operator=(const mat& other) = default;

  template <typename T2>
  mat(const mat<M, N, T2>& other) {
    for (unsigned int i = 0; i < M; ++i) {
      vecs[i] = other.vecs[i];
    }
  }

  mat(const std::initializer_list<vtype>& initializer) {
    auto iter = initializer.begin();
    auto end = initializer.end();
    vtype* viter = vecs;
    for (;iter != end; ++iter) {
      *viter++ = *iter;
    }
    while (viter < vecs + M) {
      *viter++ = vtype();
    }
  };

  template <typename T2>
  mat& operator=(const mat<M, N, T2>& other) {
    for (unsigned int i = 0; i < M; ++i) {
      vecs[i] = other.vecs[i];
    }
    return * this;
  }

  mat operator-() const {
    mat result;
    for (unsigned int i = 0; i < M; ++i) {
      result.vecs[i] = -vecs[i];
    }
    return result;
  }

  T& operator()(unsigned i, unsigned j) {
    return vecs[i].val[j];
  }

  T operator()(unsigned i, unsigned j) const {
    return vecs[i].val[j];
  }

  vtype& operator()(unsigned i) {
    return vecs[i];
  }

  const vtype& operator()(unsigned i) const {
    return vecs[i];
  }

  template <typename T2>
  bool operator==(const mat<M, N, T2>& other) const {
    for (unsigned int i = 0; i < M; ++i) {
      if (vecs[i] != other.vecs[i]) {
        return false;
      }
    }
    return true;
  }

  template <typename T2>
  bool operator!=(const mat<M, N, T2>& other) const {
    return !(*this == other);
  }

  // Transpose.
  mat<N, M, T> t() const {
    mat<N, M, T> result;
    for (unsigned int i = 0; i < M; ++i) {
      for (unsigned int j = 0; j < N; ++j) {
        result(j, i) = (*this)(i, j);
      }
    }
    return result;
  }

  // Identiity
  static mat I() {
    mat result;
    for (unsigned int i = 0; i < (N > M ? M : N); ++i) {
      result(i, i) = identity<type>::I;
    }
    return result;
  }

  // scalar * mat
  template <typename T1>
  mat<M, N, typename prmo<type,T1>::mul_type> scale(const T1& scalar) const {
    mat<M, N, typename prmo<type,T1>::mul_type> result;
    for (unsigned int i = 0; i < M; ++i) {
      for (unsigned int j = 0; j < N; ++j) {
        result(i, j) = scalar * (*this)(i, j);
      }
    }
    return result;
  }

  vtype vecs[M];
};

template <unsigned M, unsigned N, typename T1, typename T2>
mat<M, N, typename prmo<T1,T2>::add_type> operator+(const mat<M, N, T1>& v1, const mat<M, N, T2>& v2) {
  mat<M, N, typename prmo<T1,T2>::add_type> result;
  for (unsigned int i = 0; i < M; ++i) {
    result.vecs[i] = v1.vecs[i] + v2.vecs[i];
  }
  return result;
}

template <unsigned M, unsigned N, typename T1, typename T2>
mat<M, N, typename prmo<T1,T2>::sub_type> operator-(const mat<M, N, T1>& v1, const mat<M, N, T2>& v2) {
  mat<M, N, typename prmo<T1,T2>::sub_type> result;
  for (unsigned int i = 0; i < M; ++i) {
    result.vecs[i] = v1.vecs[i] - v2.vecs[i];
  }
  return result;
}

// mat * mat
template <unsigned M, unsigned O, unsigned N, typename T1, typename T2>
mat<M, N, typename prmo<T1,T2>::mul_type> operator*(const mat<M, O, T1>& v1, const mat<O, N, T2>& v2) {
  typedef typename prmo<T1,T2>::mul_type RT;
  mat<M, N, RT> result;
  for (unsigned int i = 0; i < M; ++i) {
    for (unsigned int j = 0; j < N; ++j) {
      RT v = RT();
      for (unsigned int k = 0; k < O; ++k) {
        v = v + prmo<T1, T2>::mul(v1(i, k), v2(k, j));
      }
      result(i, j) = v;
    }
  }
  return result;
}

// mat * vec
template <unsigned M, unsigned N, typename T1, typename T2>
vec<M, typename prmo<T1,T2>::mul_type> operator*(const mat<M, N, T1>& v1, const vec<N, T2>& v2) {
  typedef typename prmo<T1,T2>::mul_type RT;
  vec<M, RT> result;
  for (unsigned int i = 0; i < M; ++i) {
    RT v = RT();
    for (unsigned int k = 0; k < N; ++k) {
      v = v + prmo<T1, T2>::mul(v1(i, k), v2(k));
    }
    result.val[i] = v;
  }
  return result;
}

// vec * mat
template <unsigned M, unsigned N, typename T1, typename T2>
vec<N, typename prmo<T1,T2>::mul_type> operator*(const vec<M, T1>& v1, const mat<M, N, T2>& v2) {
  typedef typename prmo<T1,T2>::mul_type RT;
  vec<N, RT> result;
  for (unsigned int i = 0; i < N; ++i) {
    RT v = RT();
    for (unsigned int k = 0; k < M; ++k) {
      v = v + prmo<T1, T2>::mul(v1(k), v2(k, i));
    }
    result.val[i] = v;
  }
  return result;
}

}


#endif  // __GFXLIB_LINEAR_SIMPLE_H__

