
#if !defined(__QLI_QLI_EXTENTS_H__)
#define __QLI_QLI_EXTENTS_H__

#include "qli_model.h"

#include <cmath>

namespace qli {


inline Vec rect(ExprType radius, ExprType angle) {
  return Vec{std::cos(angle) * radius, std::sin(angle) * radius};
}

class QliProgramContext {
public:

  unsigned int axes[2] = { 0, 1 };
  bool needle_on{ true };
  Vec cur_loc;
  Extents extents;
  Vec relative;
  bool succeeded{ false };
};

class QliInterpretorVisitor : public Visitor<Const> {
public:
  QliInterpretorVisitor(
    QliExecutorBase* executor, 
    ExprContext* eContext, 
    QliProgramContext* pContext) 
    : executor(executor), eContext(eContext), pContext(pContext)
  {}

  ExprType eval(const Expression& expr) {
    return expr.exprAst->evaluate(eContext);
  }

  QliExecutorBase* const executor;
  ExprContext* const eContext;
  QliProgramContext* const pContext;
};

class QliExtents : public QliInterpretorVisitor {
public:
  QliExtents(QliExecutorBase* executor, ExprContext* eContext, QliProgramContext* pContext) 
    : QliInterpretorVisitor(executor, eContext, pContext)
  {
    pContext->succeeded = executor->run(this);
  }

  void new_extent(const Vec& next) {
    pContext->extents(0) = ls::min(pContext->extents(0), next);
    pContext->extents(1) = ls::max(pContext->extents(1), next);
  }

  void visit(const Circle* instruction) override {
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

  void visit(const VectorPosition* instruction) override {
    auto next_loc = Vec({eval(instruction->d1), eval(instruction->d2)}) + pContext->relative;
    new_extent(next_loc);
    pContext->cur_loc = next_loc;
  }

  void visit(const NeedleOn* instruction) override {
    pContext->needle_on = true;
  }

  void visit(const NeedleOff* instruction) override {
    pContext->needle_on = false;
  }

  void visit(const ClearSequence* instruction) override {
    pContext->cur_loc = Vec();
  }

  void visit(const VectorMotion* instruction) override {
    // TODO - fix axis.
  }

  void visit(const VectorSequenceEnd* instruction) override {
    pContext->relative = pContext->cur_loc;
  }

  void visit(const AssignVariable* instruction) override {
    *(eContext->lookupVar(instruction->varname)) = eval(instruction->rhs);
  }
};

// Compute extents for a program.
Extents computeExtents(QliExecutorBase* executor) {

  ExprContext exprContext;
  QliProgramContext pContext;

  QliExtents qliExtents(executor, &exprContext, &pContext);

  if (!pContext.succeeded) {
    return Extents();
  }

  return pContext.extents;
}

}

#endif  // __QLI_QLI_EXTENTS_H__
