#if !defined(__CSQ_CSQ_MODEL_H__)
#define __CSQ_CSQ_MODEL_H__

#include "qli_geometry.h"
#include "qli_diagnostic.h"

#include <vector>
#include <list>
#include <memory>

namespace csq {

using qli::ExprType;
using qli::Vec;
using qli::SourceLocation;
using qli::QliError;
using qli::Diagnostic;

class MoveTo;
class LineTo;
class CurveTo;

class Visitor {
public:
  virtual ~Visitor() = default;
  virtual void visit(const MoveTo* command) {}
  virtual void visit(const LineTo* command) {}
  virtual void visit(const CurveTo* command) {}

  // Called on termination.
  virtual void result() {}
};

// A CSQ file only has 3 types of elements. They are "Move" (0), "Line" (1),
// and Bezier Spline (3x3).

class CsqCommand {
public:
  virtual ~CsqCommand() = default;

  virtual void visit(Visitor* visitor) = 0;
};

class MoveTo : public CsqCommand {
public:
  MoveTo(const Vec& point)
    : point(point)
  {}

  virtual void visit(Visitor* visitor) {
    visitor->visit(this);
  }

  Vec point;
};

class LineTo : public CsqCommand {
 public:
  LineTo(const Vec& point)
    : point(point)
  {}

  virtual void visit(Visitor* visitor) {
    visitor->visit(this);
  }

  Vec point;
};

class CurveTo : public CsqCommand {
public:
  CurveTo(const Vec& controlStart, const Vec& controlEnd, const Vec& point)
    : controlStart(controlStart), controlEnd(controlEnd), point(point)
  {}

  virtual void visit(Visitor* visitor) {
    visitor->visit(this);
  }

  Vec controlStart;
  Vec controlEnd;
  Vec point;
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
class CsqProgram {
public:
  CsqProgram() = default;
  virtual ~CsqProgram() = default;

  void add(const std::shared_ptr<CsqCommand>& instruction) {
    commands.push_back(instruction);
  }

  void addComment(const std::string& comment) {
    comments.push_back(comment);
  }

  bool has_errors() {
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
  
  virtual void addLineTo(const Vec& point) {
    std::shared_ptr<CsqCommand> moveTo{ new MoveTo(point) };
    program->add(moveTo);
  }

  virtual void addMoveTo(const Vec& point) {
    std::shared_ptr<CsqCommand> lineTo{ new LineTo(point) };
    program->add(lineTo);
  }
  virtual void addCurveTo(
    const Vec& controlStart, const Vec& controlEnd, const Vec& point) {

    std::shared_ptr<CsqCommand> curveTo{ new CurveTo(controlStart, controlEnd, point) };
    program->add(curveTo);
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

  int errorCount() {
    return program->errors.size();
  }

  virtual void print_error(int errorIndex, std::ostream& errorOut) {
    program->print_error(errorIndex, errorOut);
  }

 private:
  std::shared_ptr<CsqProgram> program{ new CsqProgram() };
};

} // namespace qli

#endif // __CSQ_CSQ_MODEL_H__