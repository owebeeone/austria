
#if !defined(__QLI_QLI_SVG_RENDER_H__)
#define __QLI_QLI_SVG_RENDER_H__

#include "qli_render.h"

#include "svg_path.h"

#include "fmt/format.h"
#include <list>
#include <ostream>

namespace qli {

class SvgPathConstants {
public:
  std::string header{
    "<svg width=\"{width:0.8g}\" height=\"{height:0.8g}\" "
      "xmlns=\"http://www.w3.org/2000/svg\">\n"
    "<g transform=\"matrix({m00:0.8g},{m01:0.8g},{m10:0.8g},{m11:0.8g},"
      "{translatex:0.8g},{translatey:0.8g})\">\n"
  };

  std::string footer{"  </g>\n</svg>\n"};

  std::string path{
    "    <path d=\"{path}\" stroke=\"{color}\" "
      "stroke-width=\"{stroke_width}\" fill=\"none\"/>\n"};
};

class SvgPath {
public:
  SvgPath(
    const svg_path::PathBuilder& builder, 
    const std::string& color,
    svg_path::SvgType line_width)
    : path(builder), color(color), line_width(line_width)
  {}

  svg_path::Path path;
  std::string color;
  svg_path::SvgType line_width;
};

// Builds a collection of Path objects with corresponding color and width.
class SvgPattern {
public:

  SvgPattern(const Extents& extents) 
    : extents(extents)
  {}

  // Adds a bounding box with the extents given.
  void addBoundingBox(
    const Extents& box,
    const std::string& color,
    svg_path::SvgType line_width = 1.0f) {

    svg_path::PathBuilder builder;
    svg_path::Vec2D tr{ box(1, 0), box(0, 1) };  // Top right.
    svg_path::Vec2D bl{ box(0, 0), box(1, 1) };  // Bottom left.

    builder.add(
      std::shared_ptr<svg_path::Line>(new svg_path::Line(box(0), tr)));
    builder.add(
      std::shared_ptr<svg_path::Line>(new svg_path::Line(tr, box(1))));
    builder.add(
      std::shared_ptr<svg_path::Line>(new svg_path::Line(box(1), bl)));
    builder.add(
      std::shared_ptr<svg_path::Line>(new svg_path::Line(bl, box(0))));

    paths.push_back(std::shared_ptr<SvgPath>(
      new SvgPath(builder, color, line_width * line_width_scale)));
  }

  void addPath(
    const svg_path::PathBuilder& builder,
    const std::string& color,
    svg_path::SvgType line_width = 1.0f) {

    paths.push_back(std::shared_ptr<SvgPath>(
      new SvgPath(builder, color, line_width * line_width_scale)));
  }

  std::ostream& out(std::ostream& outs) {

    return outs;
  }
  
  Extents extents;
  svg_path::SvgType line_width_scale{
    svg_path::Vec2D{1., 1.} * (extents(1) - extents(0)) * 0.001 };
  std::list<std::shared_ptr<SvgPath>> paths;
};

class QliSvgRenderArgs {
public:
  std::string on_color;
  std::string off_color;
  svg_path::SvgType line_width;
  svg_path::Vec2D margin;
};

class QliSvgRender : public QliRender {
public:

  QliSvgRender(const Extents& extents, const QliSvgRenderArgs& args)
    : QliRender(extents), args(args)
  {}

  void needle(bool isOn) override {
    if (needle_state != isOn) {
      endSequence();
      needle_state = isOn;
    }
  }

  void arc(
    const Vec& start, ExprType radius, bool arcb, bool sweep, const Vec& end) override {
    add_path_item(std::shared_ptr<svg_path::Arc>(
      new svg_path::Arc(start, {radius, radius}, 0., arcb, sweep, end)));
  }

  void line(const Vec& start, const Vec& end) override {
    add_path_item(std::shared_ptr<svg_path::Line>(
      new svg_path::Line(start, end)));
  }

  void endSequence() override {
    if (builder.empty()) {
      return;
    }
    pattern->addPath(
      builder, 
      needle_state ? args.on_color : args.off_color,
      args.line_width);
    builder.clear();
  }

  const std::shared_ptr<SvgPattern>& getPattern() {
    endSequence();  // Close off any state from program execution.
    return pattern;
  }

private:
  void add_path_item(const std::shared_ptr<svg_path::PathItem>& item) {
    builder.add(item);
  }
  
  bool needle_state{ true };
  svg_path::PathBuilder builder;

  const QliSvgRenderArgs args;
  std::shared_ptr<SvgPattern> pattern{ new SvgPattern(extents) };
};

}

#endif
