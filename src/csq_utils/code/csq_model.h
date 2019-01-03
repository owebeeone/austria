#if !defined(__CSQ_CSQ_MODEL_H__)
#define __CSQ_CSQ_MODEL_H__

#include "spline_cubic.h"
#include "qli_geometry.h"
#include "qli_diagnostic.h"
#include "qli_parse_result.h"

#include <vector>
#include <list>
#include <memory>
#include <iostream>

namespace csq {

using qli::ExprType;
using qli::Vec;
using qli::Extents;
using qli::SourceLocation;
using qli::QliError;
using qli::Diagnostic;

class MoveTo;
class LineTo;
class CurveTo;

class Visitor {
public:
  virtual ~Visitor() = default;
  virtual bool visit(const MoveTo* command) { return true; }
  virtual bool visit(const LineTo* command) { return true; }
  virtual bool visit(const CurveTo* command) { return true; }

  // Called on termination.
  virtual void result() {}
};

// A CSQ file only has 3 types of elements. They are "Move" (0), "Line" (1),
// and Bezier Spline (3x3).

class CsqCommand {
public:
  virtual ~CsqCommand() = default;

  virtual bool visit(Visitor* visitor) const = 0;

  virtual Extents extents() const = 0;

  virtual const Vec getStartPoint() const = 0;

  virtual const Vec getEndPoint() const = 0;
};

class MoveTo : public CsqCommand {
public:
  MoveTo(const Vec& point)
    : point(point)
  {}

  bool visit(Visitor* visitor) const override {
    return visitor->visit(this);
  }

  Extents extents() const override {
    return { point, point };
  }

  const Vec getStartPoint() const override {
    return point;
  }

  const Vec getEndPoint() const override {
    return point;
  }

  Vec point;
};

class LineTo : public CsqCommand {
 public:
  LineTo(const Vec& start, const Vec& point)
    : start(start), point(point)
  {}

  bool visit(Visitor* visitor) const override {
    return visitor->visit(this);
  }

  Extents extents() const override {
    return { ls::min(start, point), ls::max(start, point) };
  } 

  const Vec getStartPoint() const override {
    return start;
  }

  const Vec getEndPoint() const override {
    return point;
  }

  const Vec start;
  const Vec point;
};

class CurveTo : public CsqCommand {
public:
  CurveTo(const Vec& start, 
          const Vec& controlStart, 
          const Vec& controlEnd, 
          const Vec& point)
    : spline{ start, controlStart, controlEnd, point }
  {}

  bool visit(Visitor* visitor) const override {
    return visitor->visit(this);
  }
  
  Extents extents() const override {
    auto tmp = spline.extents();
    return { tmp(0), tmp(1) };
  }

  const Vec getStartPoint() const override {
    return spline.startPoint();
  }

  const Vec getEndPoint() const override {
    return spline.endPoint();
  }

  virtual const ls::vec<4, Vec>& getControlVector() const {
    return spline.controlVector();
  }

private:
  const sp::cubic_spline<Vec::type> spline;
};

class CsqException {
public:
  CsqException() = default;
  CsqException(const std::string& message) : message(message) {}
  const std::string message;
};

class CsqResult {
public:
  CsqResult() = default;
  CsqResult(const CsqException& exception)
    : exception(new CsqException(exception)) {}

  bool hasError() const {
    return exception.operator bool();
  }

  std::shared_ptr<const CsqException> exception;
};

// The result of parsing a CSQ file.
class CsqProgram : public qli::ParseResult {
public:
  CsqProgram() = default;

  CsqProgram(const std::string& filename)
    : filename(filename)
  {}

  virtual ~CsqProgram() = default;

  void add(const std::shared_ptr<CsqCommand>& instruction) {
    commands.push_back(instruction);
  }

  void addComment(const std::string& comment) {
    comments.push_back(comment);
  }

  bool has_errors() const override {
    return !errors.empty();
  }

  void report_error(
    SourceLocation location, const QliError& error, const std::string detail) {
    errors.push_back(Diagnostic{ location, error, detail });
  }

  int instruction_count() {
    return commands.size();
  }

  void print_error(int error_index, std::ostream& err_out) const {
    const Diagnostic& diag = errors.at(error_index);
    err_out
      << filename
      << ":" << diag.source_location.line_number
      << ":" << diag.source_location.start_position
      << ":" << diag.source_location.end_position
      << ": " << diag.error_id.error_level
      << ": " << diag.error_id.description
      << ": " << diag.detail
      << "\n";
  }

  typedef std::list<std::shared_ptr<CsqCommand> > IListType;

  IListType::const_iterator begin() const {
    return commands.begin();
  }

  IListType::const_iterator end() const {
    return commands.end();
  }

  // Runs sequentially through all commands. If a command visit returns
  // false, the traveral is terminated and false is returned.
  virtual bool run(Visitor* visitor) const {
    for (auto i = begin(); i != end(); ++i) {
      if (!(*i)->visit(visitor)) {
        return false;
      }
    }
    visitor->result();
    return true;
  }

  virtual void scanComments(std::function<void (const std::string&)> visitor) const {
    for (auto comment : comments) {
      visitor(comment);
    }
  }

  // The source file name (if generated from file).
  std::string filename;
  std::vector<Diagnostic> errors;

 private:
  std::list<std::string> comments;
  IListType commands;
};

// Builder for a CSQ program.
class CsqProgramBuilder {
 public:
  
  virtual void addMoveTo(const Vec& point) {
    std::shared_ptr<CsqCommand> moveTo{ new MoveTo(point) };
    program->add(moveTo);
    currentPoint = point;
  }

  virtual void addLineTo(const Vec& point) {
    std::shared_ptr<CsqCommand> lineTo{ new LineTo(currentPoint, point) };
    program->add(lineTo);
    currentPoint = point;
  }

  virtual void addCurveTo(
    const Vec& controlStart, const Vec& controlEnd, const Vec& point) {

    std::shared_ptr<CsqCommand> curveTo{ 
      new CurveTo(currentPoint, controlStart, controlEnd, point) };
    program->add(curveTo);
    currentPoint = point;
  }

  void report_error(
    SourceLocation location, const QliError& error, const std::string detail) {
    program->report_error(location, error, detail);
  }

  void addComment(const std::string& comment) {
    program->addComment(comment);
  }

  std::shared_ptr<CsqProgram> get() {
    return program;
  }

  void reset() {
    program.reset(new CsqProgram());
  }

  void reset(const std::string& filename) {
    program.reset(new CsqProgram(filename));
  }

  int errorCount() {
    return program->errors.size();
  }

  virtual void print_error(int errorIndex, std::ostream& errorOut) {
    program->print_error(errorIndex, errorOut);
  }

 private:
  std::shared_ptr<CsqProgram> program{ new CsqProgram() };
  Vec currentPoint{ 0, 0 };
};

class VisitorFactory {
public:
  virtual ~VisitorFactory() = default;
  virtual std::shared_ptr<Visitor> create(
    const csq::CsqProgram& program,
    const std::shared_ptr<qli::ProcessorResource>& processorResource) const = 0;
};

using VisitorFactoryList = std::list<std::shared_ptr<VisitorFactory>>;

} // namespace qli

#endif // __CSQ_CSQ_MODEL_H__
