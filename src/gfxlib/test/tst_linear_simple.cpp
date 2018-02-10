
#include "linear_simple.h"
#include "at_unit_test.h"

#include <sstream>
#include <iostream>


namespace
{
    
AT_TestArea(LinearSimple, "Simple linear algebra library");


AT_DefineTest(Vec, LinearSimple, "Basic vector operations")
{
  using Vec2 = ls::vec<2, double>;
  void Run()
  {
    const Vec2 value1{ 1.1, 2.2 };
    const Vec2 value2{ 3.3, 4.4 };
    Vec2 value3{ 1.1, 2.2 };

    AT_TCAssert(value3 == value1, "== operator failed");
    AT_TCAssert(value3 != value2, "!= operator failed");

    const Vec2 mvalue1{ -1.1, -2.2 };
    AT_TCAssert(-value1 == mvalue1, "unary - operator failed");

    value3 = value1;
    AT_TCAssert(value3 == value1, "= operator failed");

    auto& scaleRef = value1.scale((long double)2.0);
    ls::vec<2, long double>* pScale = &scaleRef;
    value3 = scaleRef;
    const Vec2 svalue1{ 2.2, 4.4 };
    AT_TCAssert(svalue1 == value3, "scale failed");

    AT_TCAssert(value1(0) == 1.1, "() operator failed");
    AT_TCAssert(value1(1) == 2.2, "() operator failed");

    value3(0) = -1.1;
    value3(1) = -2.2;
    AT_TCAssert(-value1 == mvalue1, "() non const operator failed");
  }
};

AT_RegisterTest(Vec, LinearSimple);

AT_DefineTest(Mat, LinearSimple, "Basic matrix operations")
{
  using Mat2x3 = ls::mat<2, 3, double>;
  using Mat3x3 = ls::mat<3, 3, double>;
  using Vec3 = Mat2x3::vtype;
  void Run()
  {
    const Mat2x3 value1{ Vec3{ 1.1, 2.2, 3.3 }, Vec3{ 4.4, 5.5, 6.6 } };
    const Mat2x3 value2{ Vec3{ 3.3, 2.2, 1.1 }, Vec3{ 6.6, 5.5, 4.4 } };

    AT_TCAssert(value1 != value2, "!= operator failed");

    Mat2x3 value3 = value1;

    AT_TCAssert(value1 == value3, "= or == operator failed");

    ls::mat<2, 2, double> value4 = value1 * value2.t();

    ls::mat<3, 3, double> value5 = value1.t() * value2;

    const Mat3x3 valueI{
      Vec3{ 1, 0, 0 },
      Vec3{ 0, 1, 0 },
      Vec3{ 0, 0, 1 } };

    AT_TCAssert(valueI == Mat3x3::I(), "Identity is incorrect");

    const Mat3x3 value2I{
      Vec3{ 2, 0, 0 },
      Vec3{ 0, 2, 0 },
      Vec3{ 0, 0, 2 } };

    AT_TCAssert(value2I == Mat3x3::I().scale(2), "scale is incorrect");

    AT_TCAssert(value1.scale(2) - value1 == value1, "scale or subtract broken");
    AT_TCAssert(value1.scale(2) == value1 + value1, "scale or add broken");
  }
};

AT_RegisterTest(Mat, LinearSimple);

AT_DefineTest(MatVec, LinearSimple, "Matrix of vector operations")
{
  using Vec2 = ls::vec<2, double>;
  using Mat1x4V = ls::mat<1, 4, Vec2>;
  using Mat4x4 = ls::mat<4, 4, double>;
  using Vec4 = Mat4x4::vtype;
  using Vec4V = Mat1x4V::vtype;

  void Run()
  {
    // Matrix for qubic polynomial co-efficients of (t^3, t^2, t, 1).
    const Mat4x4 bezier1{
      Vec4{ -1,  3, -3,  1 },
      Vec4{  3, -6,  3,  0 },
      Vec4{ -3,  3,  0,  0 },
      Vec4{  1,  0,  0,  0 } };

    const Vec4V controlPoints{ Vec2{ 1, 1 }, Vec2{ 3, 4 }, Vec2{ 5, 1 }, Vec2{ 7, 3 } };

    const Mat1x4V pointsMatrix{ controlPoints };

    auto coeff = bezier1 * pointsMatrix.t();

    auto coeffVec = bezier1 * controlPoints;

    AT_TCAssert(coeffVec == coeff.t()(0), "scale or subtract broken");

  }
};

AT_RegisterTest(MatVec, LinearSimple);

AT_DefineTest(VectorFunction, LinearSimple, "vector functiona and slice operations")
{
  using Vec2 = ls::vec<2, double>;
  using Vec4V = ls::vec<4, Vec2>;
  using Vec4 = ls::vec<4, double>;

  void Run()
  {

    const Vec4V controlPoints{ Vec2{ 1, 2 }, Vec2{ 3, 4 }, Vec2{ 5, 6 }, Vec2{ 7, 8 } };

    const Vec4 slice0{ 1, 3, 5 ,7 };
    const Vec4 slice1{ 2, 4, 6, 8 };

    Vec4 res;
    res = ls::slice_vec<0>(controlPoints);
    AT_TCAssert(res == slice0, "slice broken");

    res = ls::slice_vec<1>(controlPoints);
    AT_TCAssert(res == slice1, "slice broken");

    res = ls::slice_vec(0, controlPoints);
    AT_TCAssert(res == slice0, "slice broken");

    res = ls::slice_vec(1, controlPoints);
    AT_TCAssert(res == slice1, "slice broken");

  }
};

AT_RegisterTest(VectorFunction, LinearSimple);

} // anon namespace
