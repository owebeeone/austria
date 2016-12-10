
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

qli::QliSvgRenderArgs args = {"black", "red", 1, {50, 50} };

std::shared_ptr<qli::QliSvgRender> runRender(
  const std::initializer_list<const char*>& prog) {
  std::shared_ptr<qli::QliProgram> qprog = makeProg(prog);

  qli::QliExecutor exec(qprog);

  // Compute extents.
  qli::Extents extents = qli::computeExtents(&exec);

  qli::ExprContext eContext;

  qli::QliProgramContext pContext;;

  std::shared_ptr<qli::QliSvgRender> renderer{ new qli::QliSvgRender(extents, args) };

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

AT_TestArea(SvgRender, "SVG Render");

AT_DefineTest(SvgOut, SvgRender, "Test SVG output")
{
  void Run() {
    std::shared_ptr<qli::QliSvgRender> renderer = runRender(prog1);

    std::shared_ptr<qli::SvgPattern> pattern = renderer->getPattern();

    std::stringstream outs;
    pattern->out(outs);

    const std::string val = outs.str();

    AT_TCAssert(val == "", "Unexpected output.");
  }
};
AT_RegisterTest(SvgOut, SvgRender);

} // anon namepace
