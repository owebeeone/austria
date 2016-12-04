//
// Model for SG path.
// This was derived from python's svg_path module and loosly follows the
// same class design.
#if !defined(__SVG_SVG_PATH_H__)
#define __SVG_SVG_PATH_H__

#include "linear_simple.h"
#include "linear_simple_io.h"
#include <iostream>

#include <algorithm>
#include <cmath>
#include <functional>
#include <memory>
#include <regex>
#include <string>
#include <vector>
#include <ostream>

namespace svg_path {

using SvgType = double;
using Vec2D = ls::vec<2, SvgType>;

static const SvgType PI = 3.14159265358979323846;

inline SvgType degrees(SvgType rad) {
  return rad * 180.0 / PI;
}

inline SvgType radians(SvgType deg) {
  return deg * PI / 180.0;
}

inline SvgType mod(SvgType v, SvgType q) {
  SvgType result = std::fmod(v, q);
  if (q < 0 && result > 0) {
    return q + result;
  }
  if (q > 0 && result < 0) {
    return q + result;
  }
  return result;
}

// Parameters for length approximations.
struct LengthComputationParams {
  SvgType error{ 1e-9 };
  unsigned min_depth{ 5 };
};

// 2d rotate matrix.
inline ls::mat<2, 2, SvgType> rotationMat(SvgType rotation) {
  auto cosr = std::cos(rotation);
  auto sinr = std::sin(rotation);

  return ls::mat<2, 2, SvgType>{{cosr, sinr}, {-sinr, cosr}};
}

// Component square.
inline Vec2D square(const Vec2D& v) {
  return Vec2D{ v(0) * v(0), v(1) * v(1) };
}

inline SvgType len(const Vec2D& v) {
  return std::sqrt(v * v);
}

inline SvgType len(const Vec2D& v1, const Vec2D& v2) {
  return std::sqrt(ls::dist2(v1, v2));
}

// Component multiply.
inline Vec2D mul(const Vec2D& v1, const Vec2D& v2) {
  return Vec2D{ v1(0) * v2(0), v1(1) * v2(1) };
}

// Component divide.
inline Vec2D div(const Vec2D& v1, const Vec2D& v2) {
  return Vec2D{ v1(0) / v2(0), v1(1) / v2(1) };
}

// Force value within range.
inline SvgType clamp(SvgType v, SvgType min, SvgType max) {
  return v < min ? min : (v > max ? max : v);
}

// Write a Vec2D as a SCG path parameter.
inline std::ostream& write_svg(std::ostream& out, const Vec2D& v) {
  out << v(0) << "," << v(1);
  return out;
}

// Calls provided functor when leaving scope (or destroyed).
class OnLeave {
public:
  OnLeave(std::function<void ()> func) : func(func) {}

  ~OnLeave() { func();}
private:
  std::function<void ()> func;
};

// Base class for SVG path shapes.
class PathItem {
public:
  PathItem(const Vec2D& start, const Vec2D& end)
    : start(start), end(end) {}

  virtual ~PathItem() {}

  // Computes points on the path for pos = 0..1.
  virtual Vec2D point(SvgType pos,
      const LengthComputationParams* len_params = nullptr) const = 0;
  
  // equality operator.
  virtual bool operator==(const PathItem& other) const = 0;

  // Computes the length of the given path.
  virtual SvgType length(const LengthComputationParams* len_params = nullptr) const = 0;

  // != depends on ==.
  bool operator!=(const PathItem& other) const {
    return !(*this == other);
  }

  // Prints this path as an SVG path string.
  virtual std::ostream& as_svg(std::ostream& out, const PathItem* prev) const = 0;

  // PathsItem may be a composite path so we get the last "real" item for smoothing.
  virtual const PathItem* get_last() const {
    return this;
  }

 protected:

  PathItem(const PathItem&) = default;
  PathItem& operator=(const PathItem&) = default;

  // Recursively approximates the length by straight lines.
  static double segment_length(
    const PathItem* curve,
    const SvgType start,
    const SvgType end,
    const Vec2D& start_point,
    const Vec2D end_point,
    const LengthComputationParams* len_params = nullptr,
    unsigned depth = 0) {
    const LengthComputationParams& params =
      len_params ? *len_params : LengthComputationParams();

    SvgType mid = (start + end) / 2;
    const auto& mid_point = curve->point(mid, &params);

    SvgType length = len(end_point, start_point);
    SvgType first_half = len(mid_point, start_point);
    SvgType second_half = len(end_point, mid_point);

    SvgType length2 = first_half + second_half;
    if ((length2 - length > params.error) || (depth < params.min_depth)) {
      // Calculate the length of each segment.
      ++depth;
      return segment_length(
        curve, start, mid, start_point, mid_point, &params, depth)
        + segment_length(
          curve, mid, end, mid_point, end_point, &params, depth);
    }

    // This is accurate enough.
    return length2;
  }

 public:
  Vec2D start;
  Vec2D end;
};

class Line : public PathItem {
public:

  Line(const Vec2D& start, const Vec2D& end)
    : PathItem(start, end) {}

  Line() = default;

  bool operator==(const PathItem& other) const override {
    const Line* otherLine = dynamic_cast<const Line*>(&other);
    if (otherLine == nullptr) {
      return false;
    }
    return start == otherLine->start && end == otherLine->end;
  }

  Vec2D point(SvgType pos,
      const LengthComputationParams* len_params = nullptr) const override {
    return start + (end - start).scale(pos);
  }

  SvgType length(const LengthComputationParams* len_params = nullptr) const override {
    return std::sqrt(ls::dist2(end, start));
  }

  std::ostream& as_svg(std::ostream& out, const PathItem* prev)const  override {
    out << "L ";
    write_svg(out, end);
    return out;
  }
};


#define LL(A,v) std::cout << A << ": " #v << ":" << v << std::endl
using ls::operator<<;

// Ellipse arc.
class Arc : public PathItem {
public:
  // Parametric coefficients. Only needed for length and point generation.
  struct Parameters {
    ls::mat<2, 2, SvgType> rotMat;
    Vec2D centre;
    SvgType theta;
    SvgType delta;
  };


  Arc(
    const Vec2D& start,
    const Vec2D& radius,
    SvgType rotation,
    bool arc,
    bool sweep,
    const Vec2D& end)
    : PathItem(start, end), radius(radius), rotation(rotation), arc(arc), sweep(sweep)
  {}

  bool operator==(const PathItem& other) const override {
    const Arc* otherArc = dynamic_cast<const Arc*>(&other);
    if (otherArc == nullptr) {
      return false;
    }
    return start == otherArc->start 
      && end == otherArc->end
      && radius == otherArc->radius
      && rotation == otherArc->rotation
      && arc == otherArc->arc
      && sweep == otherArc->sweep;
  }

  std::unique_ptr<Parameters> parameterize() const {
    // Conversion from endpoint to center parameterization
    // http://www.w3.org/TR/SVG/implnote.html#ArcImplementationNotes
    std::unique_ptr<Parameters> params{ new Parameters() };

    //auto cosr = std::cos(rotation);
    //auto sinr = std::sin(rotation);
    params->rotMat = rotationMat(-rotation);
    const Vec2D& dv = (start - end).scale(SvgType(0.5));

    LL("a", dv);

    const Vec2D& prim1 = params->rotMat.t() * dv;

    LL("a", prim1);
    const Vec2D& prim1_sq = square(prim1);
    LL("a", prim1_sq);
    //auto x1prim = cosr * d(0) + sinr * dy(1);
    //x1prim_sq = x1prim * x1prim
    //y1prim = -sinr * dx + cosr * dy
    //y1prim_sq = y1prim * y1prim

    const Vec2D& radius_sq{ square(radius) };
    LL("a", radius_sq);
    //rx = self.radius.real
    //rx_sq = rx * rx
    //ry = self.radius.imag
    //ry_sq = ry * ry

    // Correct out of range radii
    const auto radius_check = prim1(0) / radius_sq(0) + prim1(1) / radius_sq(1);
    //auto radius_check = (x1prim_sq / rx_sq) + (y1prim_sq / ry_sq)

    LL("a", radius_check);

    const Vec2D& r = radius_check <= 1 ? radius : radius.scale(std::sqrt(radius_check));

    LL("a", r);

    const Vec2D& r_sq = radius_check <= 1 ? radius_sq : square(r);
    LL("a", r_sq);

    /*if (radius_check > 1) {
        rx *= sqrt(radius_check)
        ry *= sqrt(radius_check)
        rx_sq = rx * rx
        ry_sq = ry * ry
    }*/

    const Vec2D& t{ r_sq(0) * prim1_sq(1), r_sq(1) * prim1_sq(0) };
    //t1 = rx_sq * y1prim_sq
    //t2 = ry_sq * x1prim_sq

    LL("a", t);

    auto c = std::sqrt(std::abs((r_sq(0) * r_sq(1) - t(0) - t(1)) / (t(0) + t(1))));
    //c = sqrt(abs((rx_sq * ry_sq - t1 - t2) / (t1 + t2)))

    LL("a", c);

    if (arc == sweep) {
      c = -c;
    }
    LL("a1", c);

    const Vec2D cprim{
        c * r(0) * prim1(1) / r(1), 
        -c * r(1) * prim1(0) / r(0)};
    // cxprim = c * rx * y1prim / ry
    // cyprim = -c * ry * x1prim / rx
    LL("a", cprim);

    params->centre = params->rotMat * cprim + (start + end).scale(SvgType(0.5));

    LL("a", params->centre);

    /*self.center = complex((cosr * cxprim - sinr * cyprim) +
                          ((self.start.real + self.end.real) / 2),
                          (sinr * cxprim + cosr * cyprim) +
                          ((self.start.imag + self.end.imag) / 2))*/

    const Vec2D& u = div(prim1 - cprim, r);

    LL("a", u);
    //ux = (x1prim - cxprim) / rx
    //uy = (y1prim - cyprim) / ry
    
    const Vec2D& v = div(-prim1 - cprim, r);
    //vx = (-x1prim - cxprim) / rx
    //vy = (-y1prim - cyprim) / ry
    LL("a", v);

    //SvgType n = std::sqrt(u * u);
    //n = sqrt(ux * ux + uy * uy)
    //SvgType p = u(0);
    //p = ux

    auto ltheta = std::acos(u(0) / std::sqrt(u * u));
    //theta = degrees(acos(p / n))
    LL("a", ltheta);


    if (u(1) < 0) ltheta = -ltheta;
    params->theta = mod(ltheta, 2 * PI);
    LL("a", params->theta);
          
    //if uy < 0:
    //    theta = -theta
    //self.theta = theta % 360

    //n = sqrt((ux * ux + uy * uy) * (vx * vx + vy * vy))
    //p = ux * vx + uy * vy

    // In certain cases the above calculation can, through inaccuracies
    // become just slightly out of range, f ex -1.0000000000000002.
    SvgType d = clamp(u * v / std::sqrt((u * u) * (v * v)), -1, 1);
    LL("a", d);

    //if d > 1.0:
    //    d = 1.0
    //elif d < -1.0:
    //    d = -1.0

    auto ldelta = std::acos(d);
    //delta = degrees(acos(d))
    LL("a", ldelta);

    // det(u, v)
    if (u(0) * v(1) - u(1) * v(0) < 0) {
      ldelta = -ldelta;
    }

    LL("a1", ldelta);
    ldelta = mod(ldelta, 2 * PI);
    LL("a11", ldelta);
    if (!sweep) {
      ldelta -= 2 * PI;
    }
    params->delta = ldelta;
    return params;
  }

  void initParams() const {
    if (!params) {
      params = parameterize();
    }
  }

  Vec2D point(SvgType pos,
      const LengthComputationParams* len_params = nullptr) const {
    initParams();
    const auto angle = params->theta + params->delta * pos;
    const auto sina = std::sin(angle);
    const auto cosa = std::cos(angle);
    const ls::mat<2, 2, SvgType>& r = params->rotMat;

    ls::mat<2, 2, SvgType> skewMat{ 
      { r(0,0) * cosa, r(0,1) * sina },
      { r(1,0) * cosa, r(1,1) * sina }
    };

    Vec2D result = params->centre + skewMat * radius;
    return result;

    //cosr = cos(radians(self.rotation))
    //sinr = sin(radians(self.rotation))

    //x = (cosr * cos(angle) * self.radius.real - sinr * sin(angle) *
    //      self.radius.imag + self.center.real)
    //y = (sinr * cos(angle) * self.radius.real + cosr * sin(angle) *
    //      self.radius.imag + self.center.imag)
    //return complex(x, y)
  }

  SvgType length(const LengthComputationParams* len_params = nullptr) const override {
    initParams();
    return segment_length(this, 0, 1, start, end, len_params);
  }

  std::ostream& as_svg(std::ostream& out, const PathItem* prev) const override {
    out << "A ";
    write_svg(out, radius) << " " << degrees(rotation) << " ";
    out << int(arc) << "," << int(sweep) << " ";
    write_svg(out, end);
    return out;
  }

  Vec2D radius;
  SvgType rotation;
  bool arc;
  bool sweep;
 private:
  mutable std::unique_ptr<const Parameters> params;
};

// Cubic spline.
class CubicBezier : public PathItem {
public:

  CubicBezier(const Vec2D& start, const Vec2D& control1, const Vec2D& control2, const Vec2D& end)
    : PathItem(start, end), control1(control1), control2(control2) {}

  bool operator==(const PathItem& otherItem) const override {
    const CubicBezier* other = dynamic_cast<const CubicBezier*>(&otherItem);
    if (other == nullptr) {
      return false;
    }
    return start == other->start 
      && control1 == other->control1
      && control2 == other->control2
      && end == other->end;
  }

  Vec2D point(SvgType pos,
      const LengthComputationParams* len_params = nullptr) const override {
    SvgType pos2 = pos * pos;
    SvgType pos3 = pos2 * pos;
    SvgType pos1m = 1 - pos;
    SvgType pos1m2 = pos1m * pos1m;
    SvgType pos1m3 = pos1m2 * pos1m;

    return start.scale(pos1m3)
        + control1.scale(3 * pos1m2 * pos)
        + control2.scale(3 * pos1m * pos2)
        + end.scale(pos3);
  }

  bool is_smooth_from(const PathItem* previous) const {
    const CubicBezier* other =
        dynamic_cast<const CubicBezier*>(previous->get_last());
    if (!other) {
      return control1 == start;
    }

    return start == other->end && (control1 - start) == (other->end - other->control2);
  }

  SvgType length(const LengthComputationParams* len_params = nullptr) const override {
    return segment_length(this, 0, 1, start, end, len_params);
  }

  std::ostream& as_svg(std::ostream& out, const PathItem* previous) const override {
    if (is_smooth_from(previous)) {
      out << "S ";
    } else {
      out << "C ";
      write_svg(out, control1);
    }
    out << " ";
    write_svg(out, control2) << " ";
    write_svg(out, end);
    return out;
  }

  Vec2D control1;
  Vec2D control2;
};


// Quadratic spline.
class QuadraticBezier : public PathItem {
public:

  QuadraticBezier(const Vec2D& start, const Vec2D& control, const Vec2D& end)
    : PathItem(start, end), control(control) {}

  bool operator==(const PathItem& otherItem) const override {
    const QuadraticBezier* other = dynamic_cast<const QuadraticBezier*>(&otherItem);
    if (other == nullptr) {
      return false;
    }
    return start == other->start 
      && control == other->control
      && end == other->end;
  }

  Vec2D point(SvgType pos,
      const LengthComputationParams* len_params = nullptr) const override {
    SvgType pos2 = pos * pos;
    SvgType pos1m = 1 - pos;
    SvgType pos1m2 = pos1m * pos1m;

    return start.scale(pos1m2) + control.scale(2 * pos1m * pos) 
      + end.scale(pos2);
  }

  bool is_smooth_from(const PathItem* previous) const {
    const QuadraticBezier* other =
        dynamic_cast<const QuadraticBezier*>(previous->get_last());
    if (! other) {
      return control == start;
    }

    return start == other->end && control - start == other->end - other->control;
  }

  SvgType length(const LengthComputationParams* len_params = nullptr) const override {
    const Vec2D& a = start - control.scale(2.) + end;
    const Vec2D& b = (control - start).scale(2.);

    SvgType a_dot_b = a * b;
    SvgType lena2 = a * a;
    SvgType lenb2 = b * b;
    SvgType lena = std::sqrt(lena2);
    SvgType lenb = std::sqrt(lenb2);

    if (lena < 1e-12) {
       return lenb;
    } else if (std::abs(a_dot_b + lena * lenb) < 1e-12) {
      SvgType k = lenb / lena;
      if (k >= 2) {
          return lenb - lena;
      } else {
          return lena * ( k * k / 2 - k + 1);
      }
    } else {
      // For an explanation of this case, see
      // http://www.malczak.info/blog/quadratic-bezier-curve-length/.
      SvgType A = 4 * lena2;
      SvgType B = 4 * a_dot_b;
      SvgType C = lenb2;

      SvgType Sabc = 2 * std::sqrt(A + B + C);
      SvgType A2 = 2 * lena;
      SvgType A32 = 2 * A * A2;
      SvgType C2 = 2 * lenb;
      SvgType BA = B / A2;

      return (A32 * Sabc + A2 * B * (Sabc - C2) + (4 * C * A - B * B) *
              std::log((2 * A2 + BA + Sabc) / (BA + C2))) / (4 * A32);
    }
  }

  std::ostream& as_svg(std::ostream& out, const PathItem* previous) const override {
    if (is_smooth_from(previous)) {
      out << "T ";
    } else {
      out << "Q ";
      write_svg(out, control);
    }
    out << " ";
    write_svg(out, end);
    return out;
  }

  Vec2D control;
};

// Supplies a separator character only after the first request.
class StreamSeparator {
public:
  const char* get() {
    const char* tmp = sep;
    sep = " ";
    return tmp;
  }

  const char* sep{ "" };
};

std::ostream& operator<<(std::ostream& out, StreamSeparator& sep) {
  return out << sep.get();
}

// Provides data to build a Path.
class PathBuilder {
  friend class Path;
 public:
  using Container = std::vector< std::shared_ptr<const PathItem>>;

  PathBuilder& add(const std::shared_ptr<PathItem>& item) {
    copy_on_write();
    items->push_back(item);
    return *this;
  }

  template <typename IT>
  PathBuilder& append(IT begin, IT end) {
    items->insert(items->end(), begin, end);
    return *this;
  }

  PathBuilder& set_closed(bool closed) {
    this->closed = closed;
    return *this;
  }

 private:
  void copy_on_write() {
    if (items.use_count() > 1) {
      // Make a copy of the vector first if there are other users.
      std::shared_ptr<Container> new_items{ new Container(*items) };
      items = new_items;
    }
  }
  std::shared_ptr<Container> items{ new Container() };
  bool closed{ false };
};

// An immutable collection of PathIems.
class Path : public PathItem {
public:

  Path(const PathBuilder& builder)
    : PathItem(builder.items->front()->start, builder.items->back()->end),
      items(builder.items),
      is_closed(builder.closed && is_closeable()) {}

  bool get_is_closed() const {
    return is_closed;
  }

  const PathBuilder::Container& get_items() {
    return *items;
  }

  Path& operator=(const Path&) = delete;

  bool operator==(const PathItem& otherItem) const override {
    const Path* other = dynamic_cast<const Path*>(&otherItem);
    if (other == nullptr) {
      return false;
    }
    if (!(start == other->start && end == other->end && items->size() == other->items->size())) {
      return false;
    }
    for (int i = 0; i < items->size(); ++i) {
      if (*(items->at(i)) != *(other->items->at(i))) {
        return false;
      }
    }
    return true;
  }

  // Prints an svg_path to and ostream;
  std::ostream& as_svg(
      std::ostream& out, const PathItem* previous = nullptr) const override {
    if (items->empty()) {
      return out;
    }

    auto flags_save = out.flags();
    OnLeave restore_flags([&](){
      out.flags(flags_save);
    });

    // Format floating point like %g.
    out.unsetf(std::ios_base::floatfield);

    StreamSeparator sep;

    auto endi = items->cend();
    if (is_closed) {
      --endi;
    }

    const Vec2D* current_pos{ previous ? &(previous->end) : nullptr};
    const Vec2D* end = &(items->back().get()->end);
    for (auto iter = items->cbegin(); iter != endi; ++iter) {
      const PathItem* item = iter->get();
      const Vec2D* start = &(item->start);

      if (current_pos && *current_pos == *start || (is_closed && *start == *end)) {
        out << sep << "M ";
        write_svg(out, *start);
      }

      out << sep;
      item->as_svg(out, previous);

      current_pos = &(item->end);
      previous = item;
    }

    return out;
  }

  Vec2D point(SvgType pos, const LengthComputationParams* params = nullptr)
      const override {
    if (pos <= 0) {
      return start;
    }
    initialize_lengths(params);

    if (pos >= total_length) {
      return end;
    }

    SvgType scaled_pos = pos * total_length;

    auto iter = std::upper_bound(lengths->begin(), lengths->end(), scaled_pos);

    SvgType len_np1 = 0;
    if (iter == lengths->end()) {
      len_np1 = total_length;
    } else {
      len_np1 = *iter;
    }

    --iter;

    SvgType len_np0 = *iter;
    SvgType item_pos = (scaled_pos - len_np0) / (len_np1 - len_np0);
    int item_loc = iter - lengths->begin();

    return items->at(item_loc)->point(item_pos, params);
  }

  SvgType length(const LengthComputationParams* params = nullptr) const override {
    initialize_lengths(params);
    return total_length;
  }

  const PathItem* get_last() const override {
    return items->back().get();
  }

 private:
  bool is_closeable() const {
    if (items->empty()) {
      return false;
    }
    const auto& last = items->back();
    for (const auto& item_ptr : *items) {
      if (item_ptr->start == last->end) {
        return true;
      }
    }
    return false;
  }

  void initialize_lengths(const LengthComputationParams* params) const {
    if (lengths) {
      return;
    }
    auto lengths = new std::vector<SvgType>(items->size());
    this->lengths.reset(lengths);
    auto iter = lengths->begin();
    SvgType sum = 0;
    for (auto item : *items) {
      auto len = item->length(params);
      *iter = sum;
      sum += len;
    }
    total_length = sum;
  }

  const std::shared_ptr<const PathBuilder::Container> items;
  const bool is_closed;
  mutable std::shared_ptr<const std::vector<SvgType>> lengths;
  mutable SvgType total_length;
};

}  // namespace svg_path

#endif  // __SVG_SVG_PATH_H__