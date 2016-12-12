#if !defined(__QLI_QLI_RENDER_VISITOR_H__)
#define __QLI_QLI_RENDER_VISITOR_H__

#include "qli_extents.h"
#include "qli_render.h"

namespace qli {

// Runs the QLI program and performs rendering.
class QliRenderVisitor : public QliInterpretorVisitor {
public:
  QliRenderVisitor(
    QliExecutorBase* executor, 
    ExprContext* eContext, 
    QliProgramContext* pContext,
    QliRender* render) 
    : QliInterpretorVisitor(executor, eContext, pContext), render(render)
  {
  }

  virtual void visit(const Circle* instruction) override {
    auto r = eval(instruction->radius);
    auto sa = eval(instruction->start_angle) * PI / 180.0;
    auto angle_range = eval(instruction->angle_range);
    auto ea = sa + angle_range * PI / 180.0;

    auto sp = rect(r, sa);
    auto ep = rect(r, ea);

    auto delta = ep - sp;
    auto next_loc = pContext->cur_loc + delta;

    auto mod_angle = std::fmod(std::abs(angle_range), 360.);

    bool large_arc = mod_angle > 180.;
    bool sweep = angle_range > 0;

    render->arc(pContext->cur_loc, r, large_arc, sweep, next_loc);

    pContext->cur_loc = next_loc;
  }

  virtual void visit(const VectorPosition* instruction) override {
    auto next_loc = Vec({eval(instruction->d1), eval(instruction->d2)}) + pContext->relative;
    render->line(pContext->cur_loc, next_loc);
    pContext->cur_loc = next_loc;
  }

  virtual void visit(const NeedleOn* instruction) override {
    pContext->needle_on = true;
    render->needle(true);
  }

  virtual void visit(const NeedleOff* instruction) override {
    pContext->needle_on = false;
    render->needle(false);
  }

  virtual void visit(const ClearSequence* instruction) override {
    pContext->cur_loc = Vec();
  }

  virtual void visit(const VectorMotion* instruction) override {
    // TODO - fix axis.
  }

  virtual void visit(const VectorSequenceEnd* instruction) override {
    pContext->relative = pContext->cur_loc;
    render->endSequence();
  }

  virtual void visit(const End* instruction) {
    render->endSequence();
  }

  virtual void visit(const AssignVariable* instruction) override {
    *(eContext->lookupVar(instruction->varname)) = eval(instruction->rhs);
  }

  QliRender* render;
};
}

#endif // __QLI_QLI_RENDER_VISITOR_H__