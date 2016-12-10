
#include "qli_extents.h"
#include "qli_render.h"
#include "qli_render_visitor.h"
#include "qli_parser.h"

#include "at_unit_test.h"
#include "at_status_report_basic.h"

namespace {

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

const std::initializer_list<const char*> prog2 {
  "#CAD2DMC",
  "CS",
  "VMXY",
  "VP 2000,2000",
  "vp 500,3000",
  "VE",
  "BGS",
  "AMS",
  "EN",
};

enum class EntryType {
  Line,
  Arc
};

class Render : public qli::QliRender {
public:

  struct Entry {
    EntryType entryType;
    qli::Vec start;
    qli::Vec end;
    qli::ExprType radius;
    bool arc;
    bool sweep; 
  };

  // Sets the region.
  Render(const qli::Extents& extents)
    : qli::QliRender(extents)
  {}

  // Needle state;
  void needle(bool isOn) override {
  }

  // Draws circular arc.
  void arc(
    const qli::Vec& start, 
    qli::ExprType radius, 
    bool arc, 
    bool sweep, 
    const qli::Vec& end) override {

    entries.push_back(Entry{EntryType::Arc, start, end, radius, arc, sweep});
  }

  // Draws line.
  void line(const qli::Vec& start, const qli::Vec& end) override {
    entries.push_back(Entry{EntryType::Line, start, end});
  }

  void endSequence() override {
  }

  std::list<Entry> entries;
};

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

std::shared_ptr<qli::QliProgramContext> runExtents(
  const std::initializer_list<const char*>& prog) {
  std::shared_ptr<qli::QliProgram> qprog = makeProg(prog);

  std::shared_ptr<qli::QliExecutor> exec{ new qli::QliExecutor(qprog) };

  std::shared_ptr<qli::ExprContext> eContext{ new qli::ExprContext() };

  std::shared_ptr<qli::QliProgramContext> pContext{ new qli::QliProgramContext };

  // QliExtents constructor also executes.
  std::shared_ptr<qli::QliExtents> extents{
    new qli::QliExtents(&*exec, &*eContext, &*pContext) };

  return pContext;
}

std::shared_ptr<Render> runRender(
  const std::initializer_list<const char*>& prog) {
  std::shared_ptr<qli::QliProgram> qprog = makeProg(prog);

  std::shared_ptr<qli::QliExecutor> exec{ new qli::QliExecutor(qprog) };

  // Compute extents.
  qli::Extents extents = qli::computeExtents(&*exec);

  std::shared_ptr<qli::ExprContext> eContext{ new qli::ExprContext() };

  std::shared_ptr<qli::QliProgramContext> pContext{ new qli::QliProgramContext };

  std::shared_ptr<Render> renderer{ new Render(extents) };

  // QliExtents constructor also executes.
  std::shared_ptr<qli::QliRenderVisitor> visitor{
    new qli::QliRenderVisitor(&*exec, &*eContext, &*pContext, &*renderer) };

  exec->run(visitor.get());

  return renderer;
}

AT_TestArea(QLI_Executor, "Basic QLI parser test");

AT_DefineTest(Render, QLI_Executor, "LS Matrix")
{
  void Run()
  {
    {
      std::shared_ptr<Render> renderer = runRender(prog1);

      AT_TCAssert(renderer->entries.size() == 2, "must have entries");
      AT_TCAssert(renderer->entries.front().entryType == EntryType::Arc, "must be arc");
      AT_TCAssert(renderer->entries.back().entryType == EntryType::Arc, "must be arc");
    }

    {
      std::shared_ptr<Render> renderer = runRender(prog2);

      AT_TCAssert(renderer->entries.size() == 2, "must have entries");
      AT_TCAssert(renderer->entries.front().entryType == EntryType::Line, "must be line");
      AT_TCAssert(renderer->entries.back().entryType == EntryType::Line, "must be line");
    }
  }
};

AT_RegisterTest(Render, QLI_Executor);

AT_DefineTest(Extents, QLI_Executor, "LS Matrix")
{
  void Run()
  {
    std::shared_ptr<qli::QliProgramContext> pContext = runExtents(prog1);

    const qli::Extents& p1extents = pContext->extents;
    AT_TCAssert((p1extents(0) == qli::Vec{0, -300}), "min extent error");
    AT_TCAssert(ls::dist2(p1extents(1), qli::Vec{800, 200}) < 0.000001, "max extent error");

    pContext = runExtents(prog2);
    const qli::Extents& p2extents = pContext->extents;

    AT_TCAssert((p2extents(0) == qli::Vec{0, 0}), "min extent error");
    AT_TCAssert(ls::dist2(p2extents(1), qli::Vec{2000, 3000}) < 1.e-10, "max extent error");
  }
};

AT_RegisterTest(Extents, QLI_Executor);


ls::vec<2, double> v{ 1.125, 2 };
ls::vec<2, float> v2{ 0.125, 1 };

AT_DefineTest(LSVec, QLI_Executor, "LS Vector")
{
  void Run()
  {

    AT_TCAssert(v.val[0] == 1.125, "v[0] should have 1.1");

    auto r = v - v2;

    AT_TCAssert(r.val[0] == 1, "r[0] should have 1");
    AT_TCAssert(r.val[1] == 1, "r[1] should have 1");

    {
      ls::vec<2, float> ini{ 0.125, 1 };

      AT_TCAssert(ini.val[0] == 0.125, "ini[0] should have 0.125");
      AT_TCAssert(ini.val[1] == 1, "ini[1] should have 1");
    }
    ls::vec<2, float> ini{ 0.125 };

    AT_TCAssert(ini.val[0] == 0.125, "ini[0] should have 0.125");
    AT_TCAssert(ini.val[1] == 0, "ini[1] should have 0");

    ls::vec<2, float> vx(v);

    AT_TCAssert(vx.val[0] == 1.125, "vx[0] should have 1.125");
    AT_TCAssert(vx.val[1] == 2, "vx[1] should have 2");

    ls::vec<2, float> vy = v2 + -v2;

    AT_TCAssert(vy.val[0] == 0, "vy[0] should have 0");
    AT_TCAssert(vy.val[1] == 0, "vy[1] should have 0");

    {
      ls::vec<2, float> vx{ 1, 0 };
      ls::vec<2, float> vy{ 1, 1 };

      float dot = vx * vy;  // dot product.

      AT_TCAssert(dot == 1, "vx[0] should have 0.125");
    }
    {
      ls::vec<3, float> vx{ 1, 0, 0 };
      ls::vec<3, float> vy{ 0, 1, 0 };
      ls::vec<3, float> vz{ 0, 0, 1 };

      ls::vec<3, float> cp = ls::cross(vx, vy);

      AT_TCAssert(cp == vz, "cross product should be z axis");
    }
    {
      ls::vec<3, float> v1{ 1, 1, 1 };
      ls::vec<3, float> v2{ 2, 2, 2 };
      ls::vec<3, float> vr{ 0, 0, 0 };

      ls::vec<3, float> cp = ls::cross(v1, v2);

      AT_TCAssert(cp == vr, "cross product should be zeros");
    }
  }
};

AT_RegisterTest(LSVec, QLI_Executor);

ls::mat<2, 2, double> m{ {1.125, 2}, {1.125, 2}, };
ls::mat<2, 2, float> m2{ {0.125, 1}, {0.125, 1}, };

AT_DefineTest(LSMat, QLI_Executor, "LS Matrix")
{
  void Run()
  {
    AT_TCAssert(m.vecs[0].val[0] == 1.125, "m[0][0] should have 1.125");

    {
      auto r = m - m2;

      AT_TCAssert(r.vecs[0].val[0] == 1, "r[0][0] should have 1");
      AT_TCAssert(r.vecs[0].val[1] == 1, "r[1][1] should have 1");
    }
    {
      ls::mat<2, 2, double> m1{ {1, 2}, {3, 4}, };
      ls::mat<2, 2, float> m2{ {5, 6}, {7, 8}, };

      auto r = m1 * m2;

      AT_TCAssert(r(0, 0) == 1*5+2*7, "r(0,0) wrong");
      AT_TCAssert(r(0, 1) == 1*6+2*8, "r(0,1) wrong");
      AT_TCAssert(r(1, 0) == 3*5+4*7, "r(1,0) wrong");
      AT_TCAssert(r(1, 1) == 3*6+4*8, "r(1,1) wrong");
    }
    {
      ls::mat<2, 2, double> m1{ {0, 1}, {1, 0}, };
      ls::vec<2, float> v1{ {5, 6}, };

      auto r = m1 * v1;

      AT_TCAssert(r(0) == 6, "r[0] should have 6");
      AT_TCAssert(r(1) == 5, "r[1] should have 5");

      r = v1 * m1;

      AT_TCAssert(r(0) == 6, "r[0] should have 6");
      AT_TCAssert(r(1) == 5, "r[1] should have 5");
    }
    {
      auto I = ls::mat<2, 2, float>::I();

      AT_TCAssert(I(0, 0) == 1, "r[0][0] should have 1");
      AT_TCAssert(I(1, 0) == 0, "r[1][0] should have 0");
      AT_TCAssert(I(0, 1) == 0, "r[0][1] should have 0");
      AT_TCAssert(I(1, 1) == 1, "r[1][1] should have 1");
    }
    {
      ls::mat<2, 2, float> m{ {5, 6}, {7, 8}, };
      ls::mat<2, 2, double> mt{ {5, 7}, {6, 8}, };

      AT_TCAssert(m.t() == mt, "transpose is wrong");
    }
    {
      ls::mat<2, 3, float> m{ {1, -2, 3}, {-1, 4, 5}, };
      ls::mat<2, 3, float> ms{ {2, -4, 6}, {-2, 8, 10}, };
      ls::mat<2, 3, float> r = m.scale(2.f);

      AT_TCAssert(r == ms, "scale is wrong");
    }
  }
};

AT_RegisterTest(LSMat, QLI_Executor);

}