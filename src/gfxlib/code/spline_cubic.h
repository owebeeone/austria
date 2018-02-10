#if !defined(__GFXLIB_SPLINE_CUBIC_H__)
#define __GFXLIB_SPLINE_CUBIC_H__

// Simple bezier cubic spline header only library.
//
// A 4 control point cubic spline library.
//

#include "linear_simple.h"
#include <cmath>

namespace sp {

// The co-efficients of a polynomial of order 3.
template <typename T>
class derivative_coeffs {
public:

  // Cubic polynomial derivative co-efficients.
  static const ls::vec<4, T>& get() {
    static const ls::vec<4, T> coeffs{ 3, 2, 1, 0 };
    return coeffs;
  };

  derivative_coeffs() = delete;  // No instantiations of this class
};

// Bezier cubic spline specific traits.
template <typename T>
class cubic_bezier_traits {
public:

  // Cubic control points vector to polynomial co-efficients matrix.
  static const ls::mat<4, 4, T>& polynomial_coeff() {
    static const ls::mat<4, 4, T> coeffs{
      ls::vec<4, T>{ -1,  3, -3,  1 },
      ls::vec<4, T>{  3, -6,  3,  0 },
      ls::vec<4, T>{ -3,  3,  0,  0 },
      ls::vec<4, T>{  1,  0,  0,  0 } };

    return coeffs;
  };

  cubic_bezier_traits() = delete;  // No instantiations of this class
};

// Computes min and max for the given values.
template <typename T>
class min_max {
public:
  using type = T;

  // Initial value must be passed in the constructor.
  min_max(const type& v)
    : min(v), max(v)
  {}

  // Call this for all subsequent values.
  min_max& use(const type& v) {
    if (v > max) {
      max = v;
    } else if (v < min) {
      min = v;
    }
    return *this;
  }

  const T& get_min() const {
    return min;
  }

  const T& get_max() const {
    return max;
  }

private:
  T min;
  T max;
};

template <typename T, typename R = cubic_bezier_traits<T>>
class cubic_spline {
public:
  using Traits = R;
  using PointType = ls::vec<2, T>;
  using type = T;
  using ControlVectorType = ls::vec<4, PointType>;

  cubic_spline(const std::initializer_list<PointType>& initializer)
    : control_points(initializer)
  {}

  ls::vec<2, PointType> extents() const {
    auto d_poly_coef = ls::had_prod(
      derivative_coeffs<T>::get(), polynomial_coeffs);

    // The values are t (not x and y). We want to evaluate the
    // t that are in the 0-1 bounds.
    ls::vec<2, PointType> roots = find_roots_vec(d_poly_coef);

    ls::vec<2, PointType> result;
    for (unsigned dimen = 0; dimen < 2; ++dimen) {
      min_max<type> mm(eval(dimen, 0));
      mm.use(eval(dimen, 1));
      for (unsigned j = 0; j < PointType::size; ++j) {
        type t = roots.val[dimen].val[j];
        if (t <= 0 || t >= 1) continue;  // Only min or max where 0 < t < 1.
        mm.use(eval(dimen, t));
      }
      result.val[0].val[dimen] = mm.get_min();
      result.val[1].val[dimen] = mm.get_max();
    }

    return result;
  }

  // Evaluate x or y only given t (0-1).
  type eval(unsigned dimen, type t) const {
    type t2 = t * t;
    ls::vec<4, type> terms{ t2 * t, t2, t, 1 };
    return terms * ls::slice_vec(dimen, polynomial_coeffs);
  }

  // Evaluate (x,y) given t (0-1)
  PointType eval(type t) const {
    type t2 = t * t;
    ls::vec<4, type> terms{ t2 * t, t2, t, 1 };
    return terms * polynomial_coeffs;
  }

  const PointType startPoint() const {
    return control_points(0);
  }

  const PointType endPoint() const {
    return control_points(3);
  }

  const ControlVectorType& controlVector() const {
    return control_points;
  }

private:

  ls::vec<2, PointType> find_roots_vec(const ControlVectorType& coeffs) const {
    return { find_roots(coeffs, 0), find_roots(coeffs, 1) };
  }

  // Solve for minima and maxima over t. There are two possible locations 
  // for each axis. The results for t outside of the bounds 0-1 are ignored
  // since the cubic spline is only interpolated in those bounds.
  PointType find_roots(const ControlVectorType& coeffs, int index) const {
    // a, b, c are quadratic coefficients i.e. at^2 + bt + c
    type a = coeffs(0)(index);
    type b = coeffs(1)(index);
    type c = coeffs(2)(index);

    if (a == 0) {
      // Degenerate curve is a quadratic. Only one possible root.
      if (b == 0) {
        // Degenerate curve is linear so there is no 0 gradient.
        return { -1, -1 };
      }
      return { -c / b, -1 };
    }

    type b2_4ac = b * b - 4 * a * c;
    if (b2_4ac < 0) {
      // Complex roots - no answer.
      return { -1, -1 };
    }

    type sqrt_b2_4ac = std::sqrt(b2_4ac);
    type two_a = 2 * a;

    return { (-b + sqrt_b2_4ac) / two_a, (-b - sqrt_b2_4ac) / two_a, };
  }

  const ControlVectorType control_points;
  const ControlVectorType polynomial_coeffs = Traits::polynomial_coeff() * control_points;
};

}

#endif // __GFXLIB_SPLINE_CUBIC_H__