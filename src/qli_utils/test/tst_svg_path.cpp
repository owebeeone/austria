
#include "svg_path.h"
#include "svg_parser.h"

#include "at_unit_test.h"
#include "at_status_report_basic.h"

AT_TestArea( SvgPath, "SVG path" );

const std::string path1{ 
  "M 0,0 A 1938,1938 0 0,0 1476.94,1382.55 A 645,645 0 0,1 1838.96,159.048 "
  "A 932,932 0 0,1 2458.95,443.909 A 490,490 0 0,1 2117.07,1241.63 "
  "A 318,318 0 0,1 1882.74,702.68 A 164,164 0 0,0 1715.48,438.4 "
  "A 344,344 0 0,0 1407.09,954.621 A 986,986 0 0,0 2020.32,1400.3 "
  "A 1538,1538 0 0,0 3237.58,974.425 A 4122,4122 0 0,0 3924.85,139.64"};
const std::string path2{ 
  " M 1476.94 1382.55 "};


AT_DefineTest( Basic, SvgPath, "Test basic parser primitives" )
{

  void Run()
  {
    {
      svg_path::PathBuilder builder;

      AT_TCAssert(
        parse_path_data(path1.begin(), path1.end(), &builder),
        "Should have no errors");

      svg_path::Path svg_path(builder);

      AT_TCAssert(
        int(svg_path.length()) == 81830,
        "Length wrong");
    }

  }
};

AT_RegisterTest(Basic, SvgPath);
