#if !defined(__SVG_SVG_PARSER_H__)
#define __SVG_SVG_PARSER_H__

#include "svg_path.h"

#include "svgpp/parser/grammar/path_data.hpp"

#include <string>

namespace svg_path {

namespace qi = boost::spirit::qi; 

template<class Context>
struct forward_to_method
{
  typedef Context context_type;

  using absolute = svgpp::tag::coordinate::absolute;
  using relative = svgpp::tag::coordinate::relative;

  template<class Coordinate>
  static void path_move_to(Context & context, Coordinate x, Coordinate y, absolute abs)
  { 
    context.path_move_to_abs(x, y); 
  }

  template<class Coordinate>
  static void path_move_to(Context & context, Coordinate x, Coordinate y, relative rel)
  { 
    context.path_move_to_rel(x, y); 
  }

  template<class Coordinate>
  static void path_line_to(Context & context, Coordinate x, Coordinate y, absolute abs)
  { 
    context.path_line_to_abs(x, y); 
  }

  template<class Coordinate>
  static void path_line_to(Context & context, Coordinate x, Coordinate y, relative rel)
  { 
    context.path_line_to_rel(x, y); 
  }

  template<class Coordinate>
  static void path_line_to_ortho(Context & context, Coordinate coord, bool horizontal, absolute abs)
  { 
    context.path_line_to_ortho_abs(coord, horizontal); 
  }

  template<class Coordinate>
  static void path_line_to_ortho(Context & context, Coordinate coord, bool horizontal, relative rel)
  { 
    context.path_line_to_ortho_rel(coord, horizontal); 
  }

  template<class Coordinate>
  static void path_cubic_bezier_to(Context & context, Coordinate x1, Coordinate y1, 
    Coordinate x2, Coordinate y2, 
    Coordinate x, Coordinate y, 
    absolute abs)
  { 
    context.path_cubic_bezier_to_abs(x1, y1, x2, y2, x, y); 
  }

  template<class Coordinate>
  static void path_cubic_bezier_to(Context & context, Coordinate x1, Coordinate y1, 
    Coordinate x2, Coordinate y2, 
    Coordinate x, Coordinate y, 
    relative rel)
  { 
    context.path_cubic_bezier_to_rel(x1, y1, x2, y2, x, y); 
  }

  template<class Coordinate>
  static void path_cubic_bezier_to(Context & context, 
    Coordinate x2, Coordinate y2, 
    Coordinate x, Coordinate y, 
    absolute abs)
  { 
    context.path_cubic_bezier_to_abs(x2, y2, x, y); 
  }

  template<class Coordinate>
  static void path_cubic_bezier_to(Context & context, 
    Coordinate x2, Coordinate y2, 
    Coordinate x, Coordinate y, 
    relative rel)
  { 
    context.path_cubic_bezier_to_rel(x2, y2, x, y); 
  }

  template<class Coordinate>
  static void path_quadratic_bezier_to(Context & context, 
    Coordinate x1, Coordinate y1, 
    Coordinate x, Coordinate y, 
    absolute abs)
  { 
    context.path_quadratic_bezier_to_abs(x1, y1, x, y); 
  }

  template<class Coordinate>
  static void path_quadratic_bezier_to(Context & context, 
    Coordinate x1, Coordinate y1, 
    Coordinate x, Coordinate y, 
    relative rel)
  { 
    context.path_quadratic_bezier_to_rel(x1, y1, x, y); 
  }

  template<class Coordinate>
  static void path_quadratic_bezier_to(Context & context, 
    Coordinate x, Coordinate y, 
    absolute abs)
  { 
    context.path_quadratic_bezier_to_abs(x, y); 
  }

  template<class Coordinate>
  static void path_quadratic_bezier_to(Context & context, 
    Coordinate x, Coordinate y, 
    relative rel)
  { 
    context.path_quadratic_bezier_to_rel(x, y); 
  }

  template<class Coordinate>
  static void path_elliptical_arc_to(Context & context, 
    Coordinate rx, Coordinate ry, Coordinate x_axis_rotation,
    bool large_arc_flag, bool sweep_flag, 
    Coordinate x, Coordinate y,
    absolute abs)
  { 
    context.path_elliptical_arc_to_abs(rx, ry, x_axis_rotation, large_arc_flag, sweep_flag, x, y); 
  }

  template<class Coordinate>
  static void path_elliptical_arc_to(Context & context, 
    Coordinate rx, Coordinate ry, Coordinate x_axis_rotation,
    bool large_arc_flag, bool sweep_flag, 
    Coordinate x, Coordinate y,
    relative rel)
  { 
    context.path_elliptical_arc_to_rel(rx, ry, x_axis_rotation, large_arc_flag, sweep_flag, x, y); 
  }

  static void path_close_subpath(Context & context)
  { 
    context.path_close_subpath(); 
  }

  static void path_exit(Context & context)
  { 
    context.path_exit(); 
  }
};

class SvgPathParserContext {
public:
  SvgPathParserContext(PathBuilder* builder)
    : builder(builder) {}

  void add(PathItem* item) {
    builder->add(std::shared_ptr<PathItem>(item));
    current_pos = &(item->end);
    cubic_cp = nullptr;
    quadratic_cp = nullptr;
  }

  void addq(CubicBezier* item) {
    add(static_cast<PathItem*>(item));
    cubic_cp = &(item->control2);
  }

  void addq(QuadraticBezier* item) {
    add(static_cast<PathItem*>(item));
    quadratic_cp = &(item->control);
  }

  template<class Coordinate>
  void path_move_to_abs(Coordinate x, Coordinate y)
  { 
    current_pos_start = Vec2D{x, y}; 
    current_pos = &current_pos_start;
  }

  template<class Coordinate>
  void path_move_to_rel(Coordinate x, Coordinate y)
  { 
    current_pos_start = *current_pos + Vec2D{x, y}; 
    current_pos = &current_pos_start;
  }

  template<class Coordinate>
  void path_line_to_abs(Coordinate x, Coordinate y)
  {
    add(new Line(*current_pos, Vec2D{x, y}));
  }

  template<class Coordinate>
  void path_line_to_rel(Coordinate x, Coordinate y)
  { 
    add(new Line(*current_pos, Vec2D{x, y} + *current_pos));
  }

  template<class Coordinate>
  Vec2D ortho(Coordinate coord, bool horizontal) {
    return horizontal ? Vec2D{0, coord} : Vec2D{coord, 0};
  }

  template<class Coordinate>
  void path_line_to_ortho_abs(Coordinate coord, bool horizontal)
  { 
    add(new Line(*current_pos, ortho(coord, horizontal)));
  }

  template<class Coordinate>
  void path_line_to_ortho_rel(Coordinate coord, bool horizontal)
  { 
    add(new Line(*current_pos, ortho(coord, horizontal) + *current_pos));
  }

  template<class Coordinate>
  void path_cubic_bezier_to_abs(
    Coordinate x1, Coordinate y1, 
    Coordinate x2, Coordinate y2, 
    Coordinate x, Coordinate y)
  { 
    addq(new CubicBezier(*current_pos, Vec2D{x1, y1}, Vec2D{x2, y2}, Vec2D{x, y}));
  }

  template<class Coordinate>
  void path_cubic_bezier_to_rel(
    Coordinate x1, Coordinate y1, 
    Coordinate x2, Coordinate y2, 
    Coordinate x, Coordinate y)
  { 
    addq(new CubicBezier(
      *current_pos, 
      Vec2D{x1, y1} + *current_pos, 
      Vec2D{x2, y2} + *current_pos, 
      Vec2D{x, y} + *current_pos));
  }

  template<class Coordinate>
  void path_cubic_bezier_to_abs(Coordinate x2, Coordinate y2, Coordinate x, Coordinate y)
  { 
    Vec2D cp1 = cubic_cp ? *current_pos + *current_pos - *cubic_cp : *current_pos;
    addq(new CubicBezier(*current_pos, cp1, Vec2D{x2, y2}, Vec2D{x, y}));
  }

  template<class Coordinate>
  void path_cubic_bezier_to_rel(Coordinate x2, Coordinate y2, 
    Coordinate x, Coordinate y)
  { 
    Vec2D cp1 = cubic_cp ? *current_pos + *current_pos - *cubic_cp : *current_pos;

    addq(new CubicBezier(
      *current_pos, 
      cp1, 
      Vec2D{x2, y2} + *current_pos, 
      Vec2D{x, y} + *current_pos));
  }

  template<class Coordinate>
  void path_quadratic_bezier_to_abs(Coordinate x1, Coordinate y1, 
    Coordinate x, Coordinate y)
  { 
    addq(new QuadraticBezier(*current_pos, Vec2D{x1, y1}, Vec2D{x, y}));
  }

  template<class Coordinate>
  void path_quadratic_bezier_to_rel(Coordinate x1, Coordinate y1, 
    Coordinate x, Coordinate y)
  { 
    addq(new QuadraticBezier(
      *current_pos, 
      Vec2D{x1, y1} + *current_pos, 
      Vec2D{x, y} + *current_pos));
  }

  template<class Coordinate>
  void path_quadratic_bezier_to_abs(Coordinate x, Coordinate y)
  { 
    Vec2D cp = quadratic_cp ? *current_pos + *current_pos - *quadratic_cp : *current_pos;
    addq(new QuadraticBezier(*current_pos, cp, Vec2D{x, y}));
  }

  template<class Coordinate>
  void path_quadratic_bezier_to_rel(Coordinate x, Coordinate y)
  { 
    Vec2D cp = quadratic_cp ? *current_pos + *current_pos - *quadratic_cp : *current_pos;
    addq(new QuadraticBezier(*current_pos, cp, Vec2D{x, y} + *current_pos));
  }

  template<class Coordinate>
  void path_elliptical_arc_to_abs( 
    Coordinate rx, Coordinate ry, Coordinate x_axis_rotation,
    bool large_arc_flag, bool sweep_flag, 
    Coordinate x, Coordinate y)
  { 
    add(new Arc(
      *current_pos, 
      Vec2D{rx, ry}, 
      x_axis_rotation * PI / 180, 
      large_arc_flag, 
      sweep_flag, 
      Vec2D{x, y}));
  }

  template<class Coordinate>
  void path_elliptical_arc_to_rel(
    Coordinate rx, Coordinate ry, Coordinate x_axis_rotation,
    bool large_arc_flag, bool sweep_flag, 
    Coordinate x, Coordinate y)
  { 
    add(new Arc(
      *current_pos,
      Vec2D{rx, ry},
      x_axis_rotation * PI / 180, 
      large_arc_flag, 
      sweep_flag, 
      Vec2D{x, y} + *current_pos));
  }

  void path_close_subpath()
  { 
    add(new Line(*current_pos, current_pos_start));
    current_pos = nullptr;
    builder->set_closed(true);
  }

  void path_exit()
  { 
    // Nothing to do.
  }

  Vec2D current_pos_start;
  const Vec2D* current_pos{ &current_pos_start };
  const Vec2D* cubic_cp = nullptr;
  const Vec2D* quadratic_cp = nullptr;
  PathBuilder* const builder;
};

template<typename Iterator>
using SvgPathParser = svgpp::path_data_grammar<
  Iterator, SvgPathParserContext, SvgType, forward_to_method<SvgPathParserContext>>;

template<typename Iterator>
bool parse_path_data(Iterator & it, Iterator end, PathBuilder* builder)
{
  static const SvgPathParser<Iterator> grammar;
  SvgPathParserContext context(builder);
  return qi::phrase_parse(it, end, grammar(boost::phoenix::ref(context)), 
    typename SvgPathParser<Iterator>::skipper_type());
}

}



#endif  // __SVG_SVG_PARSER_H__