
#if !defined(__QLI_QLI_EXTENTS_H__)
#define __QLI_QLI_EXTENTS_H__

#include "qli_model.h"
#include "linear_simple.h"

#include <cmath>

namespace qli {

typedef ls::vec<2, ExprType> Vec;

const ExprType PI = 3.14159265358979323846;

class QliProgramContext {
public:

  unsigned int axes[2] = {0, 1};
  bool needle_on{ true };
  Vec cur_loc{ 0, 0 };
  Vec min_extent{ 0, 0 };
  Vec max_extent{ 0, 0 };
  Vec relative{ 0, 0 };
};

class QliExtents : public Visitor<Const> {
public:
  QliExtents(QliExecutor* executor, ExprContext* eContext, QliProgramContext* pContext) 
    : executor(executor), eContext(eContext), pContext(pContext)
  {
    executor->run(this);
  }

  ExprType eval(const Expression& expr) {
    return expr.exprAst->evaluate(eContext);
  }

  Vec rect(ExprType radius, ExprType angle) {
    return Vec{std::cos(angle) * radius, std::sin(angle) * radius};
  }

  void new_extent(const Vec& next) {
    pContext->min_extent = ls::min(pContext->min_extent, next);
    pContext->max_extent = ls::max(pContext->max_extent, next);
  }

  virtual void visit(const Circle* instruction) {
    auto r = eval(instruction->radius);
    auto sa = eval(instruction->start_angle) * PI / 180.0;
    auto ea = sa + eval(instruction->angle_range) * PI / 180.0;

    auto sp = rect(r, sa);
    auto ep = rect(r, ea);

    auto delta = ep - sp;
    auto next_loc = pContext->cur_loc + delta;
   
    new_extent(next_loc);
        
    // Compute extents for rest of circle.
    auto saf = 2 * sa / PI;
    auto eaf = 2 * ea / PI;
        
    if (eaf < saf) {
      std::swap(eaf, saf);
    }
        
    saf = std::floor(saf);
    for (int i = 1; i < 4 && saf + i < eaf; ++i) {
        auto ex = rect(r, PI * 0.5 * (saf + i));
        new_extent(ex - sp + pContext->cur_loc);
    }
            
    pContext->cur_loc = next_loc;
  }

  virtual void visit(const VectorPosition* instruction) {
    auto next_loc = Vec({eval(instruction->d1), eval(instruction->d2)}) + pContext->relative;
    new_extent(next_loc);
    pContext->cur_loc = next_loc;
  }

  virtual void visit(const NeedleOn* instruction) {
    pContext->needle_on = true;
  }

  virtual void visit(const NeedleOff* instruction) {
    pContext->needle_on = false;
  }

  virtual void visit(const ClearSequence* instruction) {
    pContext->cur_loc = Vec();
  }

  virtual void visit(const VectorMotion* instruction) {
    // TODO - fix axis.
  }

  virtual void visit(const VectorSequenceEnd* instruction) {
    pContext->relative = pContext->cur_loc;
  }

  virtual void visit(const AssignVariable* instruction) {
    *(eContext->lookupVar(instruction->varname)) = eval(instruction->rhs);
  }

  QliExecutor* const executor;
  ExprContext* const eContext;
  QliProgramContext* const pContext;
};

}

#endif  // __QLI_QLI_EXTENTS_H__
