

#if !defined(__QLI_QLI_MODEL_H__)
#define __QLI_QLI_MODEL_H__

#include "qli_expression_model.h"
#include "qli_diagnostic.h"

#include <cmath>
#include <functional>
#include <memory>
#include <unordered_map>
#include <tuple>
#include <type_traits>

namespace qli {

class RemComment;
class Circle;
class VectorPosition;
class QuoteComment;
class NeedleOn;
class NeedleOff;
class NoOperation;
class Label;
class ClearSequence;
class VectorMotion;
class VectorSequenceEnd;
class Begin;
class AfterMove;
class End;
class WW;
class AN;
class AssignVariable;

class Const;
class NonConst;

template <typename T, typename is_const=NonConst>
struct SelectConst;

template <typename T>
struct SelectConst<T, NonConst> {
  typedef T type;
};

template <typename T>
struct SelectConst<T, Const> {
  typedef const T type;
};

class QliException {};

class QliResult {
public:
  QliResult() = default;
  QliResult(const QliException& exception)
    : exception(new QliException(exception)) {}

  bool hasError() {
    return exception.operator bool();
  }

  std::shared_ptr<const QliException> exception;
};

template <typename constness>
class Visitor {
public:
  virtual ~Visitor() {}
  virtual void visit(typename SelectConst<RemComment, constness>::type* instruction) {}
  virtual void visit(typename SelectConst<Circle, constness>::type* instruction) {}
  virtual void visit(typename SelectConst<VectorPosition, constness>::type* instruction) {}
  virtual void visit(typename SelectConst<QuoteComment, constness>::type* instruction) {}
  virtual void visit(typename SelectConst<NeedleOn, constness>::type* instruction) {}
  virtual void visit(typename SelectConst<NeedleOff, constness>::type* instruction) {}
  virtual void visit(typename SelectConst<NoOperation, constness>::type* instruction) {}
  virtual void visit(typename SelectConst<Label, constness>::type* instruction) {}
  virtual void visit(typename SelectConst<ClearSequence, constness>::type* instruction) {}
  virtual void visit(typename SelectConst<VectorMotion, constness>::type* instruction) {}
  virtual void visit(typename SelectConst<VectorSequenceEnd, constness>::type* instruction) {}
  virtual void visit(typename SelectConst<Begin, constness>::type* instruction) {}
  virtual void visit(typename SelectConst<AfterMove, constness>::type* instruction) {}
  virtual void visit(typename SelectConst<End, constness>::type* instruction) {}
  virtual void visit(typename SelectConst<WW, constness>::type* instruction) {}
  virtual void visit(typename SelectConst<AN, constness>::type* instruction) {}
  virtual void visit(typename SelectConst<AssignVariable, constness>::type* instruction) {}

  // Called on termination.
  virtual void result(const QliResult& result) {};
};

class QliProgram;

// Provided by clients, one per file.
class ProcessorResource {
public:
  virtual ~ProcessorResource() {}

  virtual const std::string& filename() = 0;
  virtual std::istream& inputStream() = 0;
  virtual std::ostream& errorOutStream() = 0;

  virtual void parseResult(const std::shared_ptr<QliProgram>& result) = 0;
};

// Provided by client to create context for processing a single file.
template <typename constness>
class VisitorFactory {
 public:
   virtual ~VisitorFactory() {}

   virtual std::shared_ptr<Visitor<constness>> create(
     std::shared_ptr<ProcessorResource> resource) = 0;
};

class Instruction {
public:
  virtual ~Instruction() {}
  virtual void doVisit(Visitor<NonConst>* visitor) = 0;
  virtual void doVisit(Visitor<Const>* visitor) const = 0;

  SourceLocation source_location;
};

#define VISITOR_FUNCS \
virtual void doVisit(Visitor<NonConst>* visitor) { \
  visitor->visit(this); \
} \
virtual void doVisit(Visitor<Const>* visitor) const { \
  visitor->visit(this); \
} \
// End Macro

class RemComment : public Instruction
{
public:
  VISITOR_FUNCS

  std::string comment;
};

class QuoteComment : public Instruction { 
public: 
  VISITOR_FUNCS 

  std::string comment;
};

class Circle : public Instruction {
public:
  VISITOR_FUNCS

  Expression radius;
  Expression start_angle;
  Expression angle_range;
  Expression start_speed;
  Expression o;
};

class NeedleOn : public Instruction {
public:
  VISITOR_FUNCS

  std::string comment;
};

class NeedleOff : public Instruction {
public:
  VISITOR_FUNCS

  std::string comment;
};

class NoOperation : public Instruction {
public:
  VISITOR_FUNCS

  std::string comment;
};

class Label : public Instruction {
public:
  VISITOR_FUNCS

  std::string labelId;
};

class VectorPosition : public Instruction {
public:
  VISITOR_FUNCS

  Expression d1;
  Expression d2;
  Expression start_speed;
  Expression o;
};

class ClearSequence : public Instruction {
public:
  VISITOR_FUNCS

  std::string axis;
}; 

class VectorMotion : public Instruction {
public:
  VISITOR_FUNCS

  std::string planes;
};


class VectorSequenceEnd : public Instruction {
public:
  VISITOR_FUNCS
  bool arg{ false };
};

// This is not a Galil documented function.
class WW : public Instruction {
public:
  VISITOR_FUNCS

  Expression unknown1;
  Expression unknown2;
  Expression unknown3;
};

// This is not a Galil documented function.
class AN : public Instruction {
public:
  VISITOR_FUNCS

  Expression unknown1;
  Expression unknown2;
  Expression unknown3;
};

class Begin : public Instruction {
public:
  VISITOR_FUNCS

    std::string axis;
};

class End : public Instruction {
public:
  VISITOR_FUNCS

  Expression m;
  Expression n;
  Expression r;
};

class AfterMove : public Instruction {
public:
  VISITOR_FUNCS

  std::string axis;
};

class AssignVariable : public Instruction {
public:
  VISITOR_FUNCS
    
  std::string varname;
  Expression rhs;
};

#undef VISITOR_FUNCS


// Contains a QLI program.
class QliProgram {
public:
  virtual ~QliProgram() {}

  virtual QliResult run(Visitor<NonConst>* visitor) {
    return runQli(this, visitor);
  }

  virtual QliResult run(Visitor<Const>* visitor) const {
    return runQli(this, visitor);
  }

  void add(const std::shared_ptr<Instruction>& instruction) {
    instructions.push_back(instruction);
  }

  bool has_errors() {
    return !errors.empty();
  }

  void report_error(
    SourceLocation location, const QliError& error, const std::string detail) {
    errors.push_back(Diagnostic{ location, error, detail });
  }

  int instruction_count() {
    return instructions.size();
  }

  void print_error(int error_index, std::ostream& err_out) {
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

private:
  template <typename P, typename V>
  static QliResult runQli(P* qliProgram, V visitor) {
    for (auto v : qliProgram->instructions) {
      try {
        v->doVisit(visitor);
      } catch (const QliException& exception) {
        return QliResult(exception);
      }
    }
    return QliResult();
  }

 public:
  // The source file name (if generated from file).
  std::string filename;
  std::vector<Diagnostic> errors;

 private:
  typedef std::list<std::shared_ptr<Instruction> > IListType;
  IListType instructions;
};


// Provides the QliParser methods to build a QliProgram.
struct QliProgramBuilder {
  virtual ~QliProgramBuilder() {}

  // Fills the SourceLocation with the line and position details.
  virtual void fill_source_location(SourceLocation& source_location) = 0;

  // Set last position for the next instruction on current line.
  virtual void set_last_position() = 0;

  // Adds an Instuction, also fills source location.
  virtual void add(const std::shared_ptr<Instruction>& instruction) = 0;
};


struct QliProgramBuilderString : QliProgramBuilder {
  typedef std::string::const_iterator base_iterator_type;
  
  QliProgramBuilderString(const std::string& filename)
  {
    qliProg->filename = filename;
  }

  void start_next_line(const std::string& line) {
    ++current_line_number;
    begin = last_position = current_position = line.begin();
    end = line.end();
  }

  virtual void fill_source_location(SourceLocation& source_location) override {
    // Fill the instruction source location.
    source_location.line_number = current_line_number;
    source_location.start_position = last_position - begin;
    source_location.end_position = current_position - begin;
  }

  virtual void set_last_position() override {
    last_position = current_position;
  }

  virtual void add(const std::shared_ptr<Instruction>& instruction) override {
    fill_source_location(instruction->source_location);
    set_last_position();
    qliProg->add(instruction);
  }

  void add_syntax_error() {
    add_diag(QliError::SYNTAX_ERROR, std::string(last_position, current_position));
  }

  void add_too_many_errors() {
    add_diag(QliError::TOO_MANY_ERRORS, "");
  }

  void add_diag(const QliError& error_id, const std::string& detail) {
    SourceLocation source_location;
    fill_source_location(source_location);
    qliProg->report_error(source_location, error_id, detail);
  }

  int current_line_number{ 0 };
  base_iterator_type begin;
  base_iterator_type last_position;
  base_iterator_type current_position;
  base_iterator_type end;

  std::shared_ptr<QliProgram> qliProg{ new QliProgram() };
};

} // namespace qli

#endif //!defined(__QLI_QLI_MODEL_H__)
