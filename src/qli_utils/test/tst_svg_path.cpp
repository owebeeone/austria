
#include "svg_path.h"
#include "svg_parser.h"

#include "linear_simple_io.h"

#include "at_string_conv.h"
#include "at_unit_test.h"
#include "at_status_report_basic.h"

AT_TestArea( SvgPath, "SVG path" );


const std::string path0{ 
  "M 0,0 A 1938,1938 0 0,0 1476.94,1382.55"
};

const std::string path1{ 
  "M 0,0 A 1938,1938 0 0,0 1476.94,1382.55 A 645,645 0 0,1 1838.96,159.048 "
  "A 932,932 0 0,1 2458.95,443.909 A 490,490 0 0,1 2117.07,1241.63 "
  "A 318,318 0 0,1 1882.74,702.68 A 164,164 0 0,0 1715.48,438.4 "
  "A 344,344 0 0,0 1407.09,954.621 A 986,986 0 0,0 2020.32,1400.3 "
  "A 1538,1538 0 0,0 3237.58,974.425 A 4122,4122 0 0,0 3924.85,139.64"};


// Lengths of segments above.
const svg_path::SvgType path1_lengths[] = {
  2128.4348412495547, 1835.675084265614, 698.5358445324081, 
  1066.042420649227, 749.5339421363153, 414.8480972574222, 
  731.6225618446622, 778.111570202337, 1330.7318245304882, 
  1084.4229068335062};

// Bezier - cubic.
const std::string path2{ 
  "M10 80 C 40 10, 65 10, 95 80 S 150 150, 180 80"};

// Bezier - quadratic.
const std::string path3{ 
  "M100,250 Q483,381 400,250"};

// All curve types.
const std::string path4{ 
  "M10 10 C 20 20, 40 20, 50 10 a 40,20 30, 0,1 -10,15 "
  "l -30,30 q 48,38 40,25"};

const svg_path::SvgType path4_lengths[] = {
  43.80860229655655, 20.487902529075424, 42.42640687119285, 53.575663177165914};

const int path4_points_count = 21;
svg_path::Vec2D path4_points[path4_points_count] = {
  { 10, 10 }, { 16.3703, 14.4844 }, { 24.014, 16.9606 }, 
  { 32.1964, 17.4284 }, { 40.1825, 15.8879 }, { 47.2374, 12.3391 },
  { 50.3927, 14.4713 }, { 47.4819, 21.1642 }, { 40.2038, 24.9537 }, 
  { 34.4578, 30.5422 }, { 28.7904, 36.2096 }, { 23.123, 41.877 },
  { 17.4556, 47.5444 }, { 11.7882, 53.2118 }, { 19.2431, 62.2476 },
  { 30.6357, 70.9133 }, { 39.5217, 77.2962 }, { 45.9012, 81.3963 },
  { 49.774, 83.2136 }, { 51.1403, 82.7482 }, { 50, 80 }};

svg_path::Path strToPath(const std::string& pathStr) {
  svg_path::PathBuilder builder;
  AT_TCAssert(
    parse_path_data(pathStr.begin(), pathStr.end(), &builder),
    "Error parsing svg path: \"" + pathStr + "\".");

  return svg_path::Path(builder);
}

AT_DefineTest( Basic, SvgPath, "Test basic parser primitives" )
{
  svg_path::Path test_length(
    const std::string& pathStr, svg_path::SvgType length, svg_path::SvgType epsilon = 1e-11) {

    svg_path::Path path = strToPath(pathStr);
    svg_path::SvgType actual_length = path.length();

    AT_TCAssert(
      std::fabs(actual_length - length) < epsilon,
      "Length wrong for svg path: \"" + pathStr 
      + "\", expected: " + at::ToString(length) 
      + " got: " + at::ToString(actual_length));

    return path;
  }

  bool is_equal(const svg_path::Vec2D& a, const svg_path::Vec2D& b, svg_path::SvgType epsilon = 1e-11) {
    auto diff = a - b;

    return std::fabs(diff(0)) < epsilon && std::fabs(diff(1)) < epsilon;
  }

  void Run()
  {
    {
      svg_path::Path path = test_length(path0, 2128.4348412495547, 1e-5);
      AT_TCAssert(path.get_items().size() == 1, "expected only 1 item");
      auto item = path.get_items().front();
    }

    {
      svg_path::Path path = test_length(path1, 10817.959087163548, 1.e-10);

      svg_path::SvgType epsilon = 1e-5;
      const auto items = path.get_items();
      for (int i = 0; i < items.size(); ++i) {
        svg_path::SvgType actual = items[i]->length();
        svg_path::SvgType expected = path1_lengths[i];
        AT_TCAssert(std::fabs(actual - expected) < epsilon,
          "Lengths different index: " + at::ToString(i)
          + " actual: " + at::ToString(actual)
          + " expected: " + at::ToString(expected));
      }
    }
    {
      svg_path::Path path = test_length("M 1,1 L 1,2", 1);
      AT_TCAssert(path.get_items().size() == 1, "expected only 1 item");

      auto item = path.get_items().front();

      AT_TCAssert(dynamic_cast<const svg_path::Line*>(item.get()), "Expected a line");
    }

    {
      svg_path::Path path = test_length(path2, 282.01044470288537, 1e-5);
      AT_TCAssert(path.get_items().size() == 2, "expected 2 items");
    }

    {
      svg_path::Path path = test_length(path3, 379.10046294164806, 1e-5);
      AT_TCAssert(path.get_items().size() == 1, "expected 1 item");
    }

    {
      svg_path::Path path = test_length(path4, 160.29857487399073, 1e5);
      AT_TCAssert(path.get_items().size() == 4, "expected 4 items");

      svg_path::SvgType epsilon = 1e-5;
      const auto items = path.get_items();
      for (int i = 0; i < items.size(); ++i) {
        svg_path::SvgType actual = items[i]->length();
        svg_path::SvgType expected = path4_lengths[i];
        AT_TCAssert(std::fabs(actual - expected) < epsilon,
          "Lengths different index: " + at::ToString(i)
          + " actual: " + at::ToString(actual)
          + " expected: " + at::ToString(expected));
      }

      for (int i = 0; i < path4_points_count; ++i) {
        auto actual = path.point(double(i)/(path4_points_count - 1));
        const auto& expected = path4_points[i];
        AT_TCAssert(is_equal(actual, expected, 1e-4), 
          "Point mismatch at index: " + at::ToString(i));
      }
    }
  }
};
AT_RegisterTest(Basic, SvgPath);
