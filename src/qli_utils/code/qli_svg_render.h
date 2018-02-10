
#if !defined(__QLI_QLI_SVG_RENDER_H__)
#define __QLI_QLI_SVG_RENDER_H__

#include "qli_render.h"

#include "svg_path.h"
#include "svg_matrix_utils.h"

#include "fmt/ostream.h"

#include <list>
#include <iomanip>
#include <ostream>

namespace qli {

// Template components for SVG file.
class SvgPathConstants {
public:
  std::string header{
    "<svg width=\"{width:0.8g}\" height=\"{height:0.8g}\" "
    "xmlns=\"http://www.w3.org/2000/svg\">\n\n"
    "  <g transform=\"matrix({m00:0.8g},{m01:0.8g},{m10:0.8g},{m11:0.8g},"
    "{translatex:0.8g},{translatey:0.8g})\">\n"
  };

  std::string footer{ "  </g>\n</svg>\n" };

  std::string path1{ "    <path d=\"" };
  std::string path2{
    "\" stroke=\"{color}\" "
      "stroke-width=\"{stroke_width}\" fill=\"none\"/>\n" };
};

class QliSvgScaler {
public:
  svg_path::Vec2D scaled_size;
  svg_path::Vec2D scale;
};

class QliSvgRenderArgs {
public:
  svg_path::SvgType width;  // Max width
  svg_path::SvgType height;  // Max height
  svg_path::Vec2D margin;
  std::string on_color;
  std::string off_color;
  svg_path::SvgType line_width;
  SvgPathConstants svg_template;

};

class QliSvgParams {
public:
  explicit QliSvgParams(const QliSvgRenderArgs& args) : args(args) {}

  QliSvgParams(const QliSvgParams&) = delete;
  QliSvgParams operator=(const QliSvgParams&) = delete;
  virtual ~QliSvgParams() = default;
  
  virtual QliSvgScaler scaler(const Extents& extents) const {
    auto pattern_size = extents(1) - extents(0);

    auto sizex = args.width;
    auto scale = args.width / pattern_size(0);
    auto sizey = scale * pattern_size(1);

    // If a height is specified adjust for max height if needed.
    if (args.height > 0 && sizey > args.height) {
      scale = args.height / pattern_size(1);
      sizey = args.height;
      sizex = scale * pattern_size(0);
    }

    svg_path::Vec2D scaled_size{ sizex, sizey };

    return QliSvgScaler{
      scaled_size + args.margin.scale(2),
      { scale, scale }
    };
  }

  const QliSvgRenderArgs args;
};

class SvgPath;

class SvgPatternVisitor : public svg_path::PathItemVisitor {
public:
  virtual void visitStart(const SvgPath& pattern) = 0;
  virtual void visitEnd(const SvgPath& pattern) = 0;
};

class SvgPath {
public:
  SvgPath(
    const svg_path::PathBuilder& builder, 
    const std::string& color,
    svg_path::SvgType line_width)
    : path(builder), color(color), line_width(line_width)
  {}

  void visit(SvgPatternVisitor& visitor) const {
    visitor.visitStart(*this);
    path.visit(visitor);
    visitor.visitEnd(*this);
  }

  svg_path::Path path;
  std::string color;
  svg_path::SvgType line_width;
};

// Builds a collection of Path objects with corresponding color and width.
class SvgPattern {
public:

  SvgPattern(const Extents& extents, const QliSvgParams& params) 
    : extents(extents), params(params)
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

  QliSvgScaler getScaler() const {
    return params.scaler(extents);
  }

  svg_path::Matrix getMatrix(const QliSvgScaler& scaler) const {
    svg_path::Vec2D centre = (extents(0) + extents(1)).scale(0.5);
    return svg_path::matTrans(scaler.scaled_size.scale(0.5))  // Translate to corner.
      * svg_path::matScale({scaler.scale(0), -scaler.scale(1)})  // Apparently qli are mirrored.
      * svg_path::matTrans(-centre);
  }

  std::ostream& outHeader(std::ostream& outs) const {

    QliSvgScaler scaler = getScaler();
    svg_path::Matrix result = getMatrix(scaler);

    fmt::print(outs, args.svg_template.header, 
      fmt::arg("width", scaler.scaled_size(0)),
      fmt::arg("height", scaler.scaled_size(1)),
      fmt::arg("m00", result(0, 0)),
      fmt::arg("m01", result(0, 1)),
      fmt::arg("m10", result(1, 0)),
      fmt::arg("m11", result(1, 1)),
      fmt::arg("translatex", result(0, 2)),
      fmt::arg("translatey", result(1, 2))
    );

    return outs;
  }

  std::ostream& outPath(std::ostream& outs, const SvgPath& path) const {
    outs << args.svg_template.path1;
    path.path.as_svg(outs);

    fmt::print(outs, args.svg_template.path2, 
      fmt::arg("color", path.color),
      fmt::arg("stroke_width", path.line_width * args.line_width)
    );

    return outs;
  }

  std::ostream& outFooter(std::ostream& outs) const {
    return outs << args.svg_template.footer;
  }

  std::ostream& out(std::ostream& outs) const {

    outHeader(outs);
    for (auto& path : paths) {
      outPath(outs, *path);
    }

    outFooter(outs);

    return outs;
  }

  void visit(SvgPatternVisitor& vistor) const {
    for (auto& path : paths) {
      path->visit(vistor);
    }
  }
  
  Extents extents;
  const QliSvgParams& params;
  const QliSvgRenderArgs& args{ params.args };
  svg_path::SvgType line_width_scale{
    std::ceil(svg_path::Vec2D{1., 1.} * (extents(1) - extents(0)) * 0.001) };
  std::list<std::shared_ptr<SvgPath>> paths;
};

class QliSvgRender : public QliRender {
public:

  QliSvgRender(const Extents& extents, const QliSvgParams& params)
    : QliRender(extents), params(params)
  {}

  void needle(bool isOn) override {
    if (needle_state != isOn) {
      endSequence();
      needle_state = isOn;
    }
  }

  void arc(
    const qli::Vec& start, 
    qli::ExprType radius,
    qli::ExprType start_angle,
    qli::ExprType angle_range,
    bool arcb, 
    bool sweep, 
    const qli::Vec& end) override {
    add_path_item(std::shared_ptr<svg_path::Arc>(
      new svg_path::Arc(start, {radius, radius}, 0., arcb, sweep, end)));
  }

  void cubicBezier(
    const qli::Vec& start,
    const qli::Vec& cp1,
    const qli::Vec& cp2,
    const qli::Vec& end) override {
    add_path_item(std::shared_ptr<svg_path::CubicBezier>(
      new svg_path::CubicBezier(start, cp1, cp2, end)));
  }

  void cubicBezier(
    const ls::vec<4, qli::Vec>& control_vec) override {
    add_path_item(std::shared_ptr<svg_path::CubicBezier>(
      new svg_path::CubicBezier(
        control_vec(0), control_vec(1), control_vec(2), control_vec(3))));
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

  const QliSvgParams& params;
  const QliSvgRenderArgs& args{ params.args };
  std::shared_ptr<SvgPattern> pattern{ new SvgPattern(extents, params) };
};

}

#endif
