#pragma once
#if !defined(__CSQ_CSQ_RENDER_VISITOR_H__)
#define __CSQ_CSQ_RENDER_VISITOR_H__

#include "csq_model.h"
#include "csq_extents.h"
#include "qli_render.h"

namespace csq {

class CsqRenderVisitor : public Visitor {
public:
  CsqRenderVisitor(const qli::Extents& extents, qli::QliRender& renderer)
    : extents(extents), renderer(renderer)
  {}

  bool visit(const csq::MoveTo* command) override {
    moveTo(command, false);
    return true;
  }

  void moveTo(const csq::CsqCommand* command, bool isVisible) {
    const csq::Vec& loc = command->getStartPoint();
    if (is_cur_loc_set) {
      is_cur_loc_set = true;
    }
    else if (cur_loc != loc) {
      renderer.needle(false);
      needle_down = false;
      renderer.line(cur_loc, loc);
    }
    cur_loc = command->getEndPoint();
    if (isVisible && !needle_down) {
      renderer.needle(true);
      needle_down = true;
    }
  }

  bool visit(const csq::LineTo* command) override {
    moveTo(command, true);
    renderer.line(command->getStartPoint(), command->getEndPoint());
    return true;
  }

  bool visit(const csq::CurveTo* command) override {
    moveTo(command, true);
    renderer.cubicBezier(command->getControlVector());
    return true;
  }

  void result() override {
    // Completed run.
  }

  bool is_cur_loc_set{ false };
  bool needle_down{ false };
  csq::Vec cur_loc{ 0, 0 };

  const qli::Extents& extents;
  qli::QliRender& renderer;
};

}

#endif  // __CSQ_CSQ_RENDER_VISITOR_H__