
#if !defined(__QLI_EXPL_GDI_QLI_RENDER_H__)
#define __QLI_EXPL_GDI_QLI_RENDER_H__

#include "qli_render.h"
#include "svg_matrix_utils.h"
#include "cleanup_utils.h"

#include <algorithm>
#include <array>
#include <cmath>

#include <comsvcs.h>

namespace qli_expl {

using GdiType = svg_path::SvgType;
using Vec2D = svg_path::Vec2D;

static const GdiType PI = 3.14159265358979323846;
static const GdiType ANGLE_THRESH = 2 * PI / 180;  // 2 degrees - make a line.

struct GdiQliRenderArgs {
  Vec2D size;
  Vec2D margin;
  Vec2D centre;
  COLORREF on_color;
  COLORREF off_color;
  bool off_transparent;
};

class GdiQliRender : public qli::QliRender {
public:
  GdiQliRender(HDC hdc, const qli::Extents& extents, const GdiQliRenderArgs& args) 
    : QliRender(extents), 
      args(args),
      hdc(hdc) {
  }

  static double clamp_gte0(double val) {
    return val < 0 ? 0 : val;
  }

  static GdiQliRenderArgs DefaultArgs(bool is_preview, const RECT& rect) {
    double width = rect.right - rect.left;
    double height = rect.bottom - rect.top;
    double minside = std::min(width, height);
    double margin = std::ceil(minside * 0.075);
    double framed_width = clamp_gte0(width - 2 * margin);
    double framed_height = clamp_gte0(height - 2 * margin);
    qli_expl::GdiQliRenderArgs args{
      { width, height },  // size
      { (width - framed_width) / 2, (height - framed_height) / 2 },  // margin
      { (rect.right + rect.left) / 2., (rect.bottom + rect.top) / 2. },  // centre
      RGB(0, 0, 0),
      is_preview ? RGB(255, 0, 0) : RGB(255, 255, 255),
      !is_preview
    };
    return args;
  }
  
  static GdiType computeScale(
    const qli::Extents& extents, const GdiQliRenderArgs& args) {
    auto pattern_size = extents(1) - extents(0);

    auto scalex = args.size(0) / pattern_size(0);
    auto scaley = args.size(1) / pattern_size(1);

    return std::min(scalex, scaley);
  }

  static svg_path::Matrix computeProjection(
      const qli::Extents& extents, const GdiQliRenderArgs& args) {

    GdiType scale = computeScale(extents, args);
    Vec2D centre = (extents(0) + extents(1)).scale(0.5);

    return svg_path::matTrans(args.centre)  // Translate to corner.
      * svg_path::matScale({scale, -scale})  // Apparently qli are mirrored.
      * svg_path::matTrans(-centre);
  }

  void needle(bool isOn) override {
    if (needle_state != isOn) {
      endSequence();
      needle_state = isOn;
    }
  }


  // Draws a cubic bezier.
  virtual void cubicBezier(
    const qli::Vec& start,
    const qli::Vec& cp1,
    const qli::Vec& cp2,
    const qli::Vec& end) override {

    move_current_pos(start);
    Vec2D screen_pos = project(end);

    if (!args.off_transparent || needle_state) {
      set_pen_color();

      Vec2D cp1_proj{ project(cp1) };
      Vec2D cp2_proj{ project(cp2) };
      POINT points[3]{ 
          {
            static_cast<long>(std::round(cp1_proj(0))),
            static_cast<long>(std::round(cp1_proj(1))),
          },
          {
            static_cast<long>(std::round(cp2_proj(0))),
            static_cast<long>(std::round(cp2_proj(1))),
          },
          {
            static_cast<long>(std::round(screen_pos(0))),
            static_cast<long>(std::round(screen_pos(1))),
          },
        };

      PolyBezierTo(hdc, &points[0], 3);
    } else {
      MoveToEx(hdc,
        static_cast<int>(std::round(screen_pos(0))),
        static_cast<int>(std::round(screen_pos(1))),
        nullptr);
    }
    current_model_pos = end;
    current_screen_pos = screen_pos;
  }

  // Draws a cubic bezier.
  void cubicBezier(
    const ls::vec<4, qli::Vec>& control_vec) override {
    cubicBezier(control_vec(0), control_vec(1), control_vec(2), control_vec(3));
  }

  // TODO - large angles still broken - see "apple blossum border 5.qli"
  // Appears to be due to rounding errors.
  void arc(
    const qli::Vec& start, 
    qli::ExprType radius,
    qli::ExprType start_angle,
    qli::ExprType angle_range,
    bool arcb, 
    bool sweep, 
    const qli::Vec& end) override {

    move_current_pos(start);
    GdiType scaled_radius_x = projection(0, 0) * radius;
    GdiType scaled_radius_y = projection(1, 1) * radius;

    Vec2D start_screen_pos = project(start);
    Vec2D end_screen_pos = project(end);
    
    Vec2D unit_vec = svg_path::rotVec(start_angle);

    // Y is mirrored
    Vec2D start_radial{ unit_vec(0) * scaled_radius_x, unit_vec(1) * scaled_radius_y };
    Vec2D centre{ current_screen_pos - start_radial };
    int dir = SetArcDirection(hdc, sweep ? AD_COUNTERCLOCKWISE: AD_CLOCKWISE );

    if (debug_lines) {
      Vec2D ocentre{ current_screen_pos + start_radial };
      debug_line(centre, start_screen_pos);
      debug_line(centre, end_screen_pos, &debug_pen2);
      debug_circle(centre, std::ceil(scaled_radius_x / 10));
      debug_circle(ocentre, std::ceil(scaled_radius_x / 10), &debug_pen3);
      debug_circle(start_screen_pos, std::ceil(scaled_radius_x / 50), &debug_pen2);
      debug_circle(end_screen_pos, std::ceil(scaled_radius_x / 60), &debug_pen2);
    }

    if (!args.off_transparent || needle_state) {
      set_pen_color();
      arcOrLine(
        arcb,
        scaled_radius_x,
        angle_range,
        static_cast<int>(centre(0) - scaled_radius_x),
        static_cast<int>(centre(1) - scaled_radius_x),
        static_cast<int>(centre(0) + scaled_radius_x),
        static_cast<int>(centre(1) + scaled_radius_x),
        start_screen_pos,
        end_screen_pos
      );
    } else {
      MoveToEx(hdc, 
        static_cast<int>(std::round(end_screen_pos(0))), 
        static_cast<int>(std::round(end_screen_pos(1))),
        nullptr);
    }

    current_model_pos = end;
    current_screen_pos = end_screen_pos;

    SetArcDirection(hdc, dir);  // Restore original arc dir.
  }

  void arcOrLine( 
    bool arcb,
    GdiType scaled_radius,
    GdiType angle_range,
    int left, int top,
    int right, int bottom,
    const Vec2D& start_screen_pos,
    const Vec2D& end_screen_pos) {

    bool do_arc = arcb;
    if (!arcb) {
      // If the radius is very large, it's basically a straight line.
      if (std::abs(angle_range) < ANGLE_THRESH || scaled_radius > perimiter_size * 4) {
        do_arc = false;
      } else {
        // If the size of the arc is so small it's indiscernable from a straight line.
        Vec2D diff_vec{start_screen_pos - end_screen_pos};

        int abs_diff = diff_vec * diff_vec;  // Dot product.
        do_arc = abs_diff > 25;  // 5 pixels or less, draw a line.
      }
    }

    if (do_arc) {
      ArcTo(hdc, left, top, right, bottom, 
        static_cast<int>(std::round(start_screen_pos(0))),
        static_cast<int>(std::round(start_screen_pos(1))),
        static_cast<int>(std::round(end_screen_pos(0))),
        static_cast<int>(std::round(end_screen_pos(1))));
    } else {
      LineTo(hdc, 
        static_cast<int>(std::round(end_screen_pos(0))), 
        static_cast<int>(std::round(end_screen_pos(1))));
    }
  }

  void debug_line(const Vec2D& from, const Vec2D& to,
      win_utils::handle_closer<HPEN>* debug_color = nullptr) {
    set_debug_pen_color(debug_color);
    MoveToEx(hdc, 
      static_cast<int>(std::round(from(0))),
      static_cast<int>(std::round(from(1))),
      nullptr);

    LineTo(hdc, 
      static_cast<int>(std::round(to(0))), 
      static_cast<int>(std::round(to(1))));

    MoveToEx(hdc, 
      static_cast<int>(std::round(current_screen_pos(0))), 
      static_cast<int>(std::round(current_screen_pos(1))),
      nullptr);
  }

  void debug_circle(const Vec2D& centre, GdiType radius,
    win_utils::handle_closer<HPEN>* debug_color = nullptr) {
    set_debug_pen_color(debug_color);
    
    MoveToEx(hdc, 
      static_cast<int>(std::round(centre(0) + radius)),
      static_cast<int>(std::round(centre(1))),
      nullptr);

    AngleArc(hdc, 
      static_cast<int>(std::round(centre(0))), 
      static_cast<int>(std::round(centre(1))),
      static_cast<int>(radius),
      0,
      360);

    MoveToEx(hdc, 
      static_cast<int>(std::round(current_screen_pos(0))), 
      static_cast<int>(std::round(current_screen_pos(1))),
      nullptr);
  }

  void line(const qli::Vec& start, const qli::Vec& end) override {
    move_current_pos(start);
    if (current_model_pos != end) {
      Vec2D screen_pos = project(end);

      if (!args.off_transparent || needle_state) {
        set_pen_color();
        LineTo(hdc, 
            static_cast<int>(std::round(screen_pos(0))), 
            static_cast<int>(std::round(screen_pos(1))));
      } else{
        MoveToEx(hdc, 
          static_cast<int>(std::round(screen_pos(0))), 
          static_cast<int>(std::round(screen_pos(1))),
          nullptr);
      }
      current_model_pos = end;
      current_screen_pos = screen_pos;
    }
  }

  void endSequence() override {
  }

  void set_pen_color() {
    set_pen_color(needle_state ? &on_pen : &off_pen);
  }

  void set_debug_pen_color(win_utils::handle_closer<HPEN>* debug_color = nullptr) {
    set_pen_color(debug_color ? debug_color : &debug_pen);
  }

  void set_pen_color(win_utils::handle_closer<HPEN>* new_color) {
    if (new_color != last_color) {
      last_color = new_color;
      SelectObject(hdc, new_color->get());
    }
  }

  void move_current_pos(const qli::Vec& new_pos) {
    if (current_model_pos != new_pos) {
      Vec2D screen_pos = project(new_pos);
      MoveToEx(hdc, 
               static_cast<int>(std::round(screen_pos(0))),
               static_cast<int>(std::round(screen_pos(1))),
               nullptr);
      current_model_pos = new_pos;
      current_screen_pos = screen_pos;
    }
  }

  Vec2D project(const qli::Vec& model_v) {
    ls::vec<3, GdiType> v{model_v(0), model_v(1), 1};
    ls::vec<3, GdiType> screen_v{projection * v};
    return {screen_v(0) / screen_v(2), screen_v(1) / screen_v(2)};
  }

  enum { debug_lines = 0 };

  const GdiQliRenderArgs args;
  const GdiType perimiter_size{ args.size(0) + args.size(1) * 2 };
  const HDC hdc;
  const svg_path::Matrix projection{computeProjection(extents, args)};

  qli::Vec current_model_pos{-1, -1};
  Vec2D current_screen_pos{-1, -1};
  bool needle_state{ true };
  win_utils::handle_closer<HPEN> on_pen{
    CreatePen(PS_SOLID, 2, args.on_color)};
  win_utils::handle_closer<HPEN> off_pen{
    CreatePen(PS_SOLID, 2, args.off_color)};

  win_utils::handle_closer<HPEN> debug_pen{
    CreatePen(PS_SOLID, 2, RGB(0, 255, 0))};
  win_utils::handle_closer<HPEN> debug_pen2{
    CreatePen(PS_SOLID, 2, RGB(0, 255, 255))};
  win_utils::handle_closer<HPEN> debug_pen3{
    CreatePen(PS_SOLID, 2, RGB(0, 0, 255))};

  win_utils::handle_closer<HPEN>* last_color{};
};

} // namespace qli_expl

#endif  // __QLI_EXPL_GDI_QLI_RENDER_H__