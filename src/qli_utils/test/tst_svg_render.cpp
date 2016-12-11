
#include "qli_svg_render.h"
#include "qli_render_visitor.h"
#include "qli_parser.h"

#include "at_string_conv.h"
#include "at_unit_test.h"
#include "at_status_report_basic.h"

#include <sstream>

namespace {
const std::shared_ptr<qli::Parser>& parser() {
  static std::shared_ptr<qli::Parser> p = qli::createParser();
  return p;
}

std::shared_ptr<qli::QliProgram> makeProg(
  const std::initializer_list<const char*>& prog) {
  parser()->startFile("prog");
  for (auto i = prog.begin(); i != prog.end(); ++i) {
    parser()->parse_next_line(*i);
  }
  auto qprog = parser()->get_program();
  AT_TCAssert(!qprog->has_errors(), qprog->errors[0].detail);

  return qprog;
}

qli::QliSvgParams params{ qli::QliSvgRenderArgs{ 700, 0, {50, 50}, "black", "red", 1 } };

std::shared_ptr<qli::QliSvgRender> runRender(
  const std::initializer_list<const char*>& prog) {
  std::shared_ptr<qli::QliProgram> qprog = makeProg(prog);

  qli::QliExecutor exec(qprog);

  // Compute extents.
  qli::Extents extents = qli::computeExtents(&exec);

  qli::ExprContext eContext;

  qli::QliProgramContext pContext;;

  std::shared_ptr<qli::QliSvgRender> renderer{ new qli::QliSvgRender(extents, params) };

  // QliExtents constructor also executes.
  std::shared_ptr<qli::QliRenderVisitor> visitor{
    new qli::QliRenderVisitor(&exec, &eContext, &pContext, &*renderer) };

  exec.run(visitor.get());

  return renderer;
}

const std::initializer_list<const char*> prog1 {
  "#CAD2DMC",
  "CS",
  "VMXY",
  "CR 300,90.0000,-90.0000",
  "CR 500,180.0000,-90.0000",
  "VE",
  "BGS",
  "AMS",
  "EN",
};

const std::string expected1 {
"<svg width=\"800\" height=\"537.5\" xmlns=\"http://www.w3.org/2000/svg\">\n"
"\n"
"  <g transform=\"matrix(0.875,0,0,-0.875,50,225)\">\n"
"    <path d=\"M 0,0 A 300,300 0 0,0 300,-300 A 500,500 0 0,0 800,200\" stroke=\"black\" stroke-width=\"2\" fill=\"none\"/>\n"
//"    <path d=\"M -26,-326 L -26,226 L 826,226 L 826,-326 L -26,-326\" stroke=\"blue\" stroke-width=\"2\" fill=\"none\"/>\n"
"  </g>\n"
"</svg>\n"
};

std::string printable(const std::string& str) {
  std::string result;

  for (auto ch : str) {
    if (isprint(ch)) {
      result.push_back(ch);
    } else {
      result.push_back('.');
    }
  }
  return result;
}

std::string contextOf(const std::string& str, std::string::const_iterator i, int context = 30) {

  auto ctxt = str.cend() - i > context ? i + context : str.cend();

  return "\"" + std::string(i, ctxt) + (ctxt == str.cend() ? "\"" : "...\"");
}

std::string diffStr(const std::string& actual, const std::string& expected, int context = 30) {
  auto actual_i = actual.cbegin();
  const auto actual_e = actual.cend();
  auto expected_i = expected.cbegin();
  const auto expected_e = expected.cend();

  while (actual_i != actual_e && expected_i != expected_e) {

    if (*actual_i != *expected_i) {
      std::stringstream out;
      int index = (actual_i - actual.cbegin());
      int back = index > context ? index - context : 0;

      out << "Different at index: " << index << "\n"
        << (index > context ? "\"..." : "") 
        << printable({actual.cbegin() + back, actual.cbegin() + index})
        << "\"<> actual(" << printable(contextOf(actual, actual_i, context))
        << ") expected(" << printable(contextOf(expected, expected_i, context))
        << ")";

      return out.str();
    }

    ++actual_i;
    ++expected_i;
  }

  if (actual_i != actual_e) {
    std::stringstream out;
    out << "actual longer by : " << (actual.size() - expected.size()) << " chars";
    return out.str();
  } else if (expected_i != expected_e) {
    std::stringstream out;
    out << "actual shorter by : " << -(actual.size() - expected.size()) << " chars";
    return out.str();
  }
  return "";
}

AT_TestArea(SvgRender, "SVG Render");

AT_DefineTest(SvgOut, SvgRender, "Test SVG output")
{
  void Run() {
    std::shared_ptr<qli::QliSvgRender> renderer = runRender(prog1);

    std::shared_ptr<qli::SvgPattern> pattern = renderer->getPattern();

    std::stringstream outs;
    pattern->out(outs);

    const std::string val = outs.str();
    AT_TCAssert(val == expected1, "Unexpected output : \n" + diffStr(val, expected1));
  }
};
AT_RegisterTest(SvgOut, SvgRender);

} // anon namepace
