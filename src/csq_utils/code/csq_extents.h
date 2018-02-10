
#if !defined(__CSQ_CSQ_EXTENTS_H__)
#define __CSQ_CSQ_EXTENTS_H__

#include "csq_model.h"
#include "qli_geometry.h"

namespace csq {

class CsqExtentsContext {
public:
  Vec cur_loc;
  Extents extents;
  bool succeeded{ false };
};

class CsqExtentsVisitor : public Visitor {
public:
  bool visit(const MoveTo* command) override {
    context.cur_loc = command->getEndPoint();
    return true;
  }

  bool visit(const LineTo* command) override {
    computeExtents(command);
    return true;
  }

  bool visit(const CurveTo* command) override {
    computeExtents(command);
    return true;
  }

  virtual void result() {
    context.succeeded = true;
  }

  // Returns the computed extents.
  const Extents& getExtents() {
    return context.extents;
  }

private:

  void computeExtents(const CsqCommand* command) {
    Extents extents = command->extents();
    context.extents(0) = ls::min(extents(0), context.extents(0));
    context.extents(1) = ls::max(extents(1), context.extents(1));
    context.cur_loc = command->getEndPoint();
  }

  CsqExtentsContext context;
};

// Returns the extents of a CsqProgram.
inline Extents computeExtents(const CsqProgram& program) {
  CsqExtentsVisitor visitor;
  program.run(&visitor);
  return visitor.getExtents();
}

} // namespace

#endif  // __CSQ_CSQ_EXTENTS_H__
