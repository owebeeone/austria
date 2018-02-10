
#include "linear_simple.h"
#include "spline_cubic.h"
#include "at_unit_test.h"

#include <sstream>
#include <iostream>

namespace
{

AT_TestArea(CubicSpline, "cubic spline api");


AT_DefineTest(Basic, CubicSpline, "Basic spline tests")
{
  using Spline = sp::cubic_spline<double>;
  using Point = Spline::PointType;

  void Run()
  {
    Point p0{ 0, 0 };
    Point p1{ 1, 0 };
    Point cp0{ 0, 1 };
    Point cp1{ 1, 1 };

    Spline spline{ p0, cp0, cp1, p1 };

    auto v = spline.eval(0);
    AT_TCAssert(v == p0, "Spline.eval(0) should equal first point");

    v = spline.eval(1);
    AT_TCAssert(v == p1, "Spline.eval(1) should equal last point");

    auto extents = spline.extents();

    decltype(extents) expected{ {0, 0}, {1, 0.75} };
    AT_TCAssert(extents == expected, "Extents not as expected");
  }
};

AT_RegisterTest(Basic, CubicSpline);
}