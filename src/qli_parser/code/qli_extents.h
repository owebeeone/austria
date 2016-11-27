
#if !defined(__QLI_QLI_EXTENTS_H__)
#define __QLI_QLI_EXTENTS_H__

#include "qli_model.h"
#include "linear_simple.h"

namespace qli {

class QliProgramContext {
public:

  unsigned int axes[2] = {0, 1};
  bool needle_on{ true };
  ls::vec<2, ExprType> currentPos{ 0, 0 };

};

class QliExtents : public Visitor<Const> {
public:
  QliExtents(QliExecutor* executor) 
    : executor(executor) 
  {
    executor->run(this);
  }

  virtual void visit(const Label* instruction) override {
    executor->setCurrentLabel(instruction->labelId);
  }

  QliExecutor* const executor;
};

}

#endif  // __QLI_QLI_EXTENTS_H__
