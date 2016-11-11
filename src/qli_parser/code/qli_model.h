

#if !defined(__QLI_QLI_MODEL_H__)
#define __QLI_QLI_MODEL_H__

#include "qli_expression_model.h"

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
class EmptyLine;
class UnicodeBom;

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
  virtual void visit(typename SelectConst<EmptyLine, constness>::type* instruction) {}
  virtual void visit(typename SelectConst<UnicodeBom, constness>::type* instruction) {}
};

class Instruction {
public:
  virtual ~Instruction() {}
  virtual void doVisit(Visitor<NonConst>* visitor) = 0;
  virtual void doVisit(Visitor<Const>* visitor) const = 0;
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

class EmptyLine : public Instruction { public: VISITOR_FUNCS };
class UnicodeBom : public Instruction { public: VISITOR_FUNCS };

#undef VISITOR_FUNCS

class QliResult {
public:
  QliResult() = default;
  QliResult(const QliException& exception) {}
};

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
    instructions->push_back(instruction);
  }
private:
  template <typename P, typename V>
  static QliResult runQli(P qliProgram, V visitor) {
    for (auto v : *(qliProgram->instructions)) {
      try {
        v->doVisit(visitor);
      } catch (const QliException& exception) {
        return QliResult(exception);
      }
    }
    return QliResult();
  }

  typedef std::list<std::shared_ptr<Instruction> > IListType;
  std::shared_ptr<IListType> instructions{ new IListType() };
};

} // namespace qli

#endif //!defined(__QLI_QLI_MODEL_H__)
