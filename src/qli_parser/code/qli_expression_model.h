
#if !defined(__QLI_QLI_EXPRESSION_MODEL_H__)
#define __QLI_QLI_EXPRESSION_MODEL_H__

#include <cmath>
#include <functional>
#include <memory>
#include <unordered_map>
#include <tuple>
#include <ostream>

namespace qli {

using ExprType = double;
using UnaryFunc = std::function<ExprType(ExprType)>;

enum class EvalError {
  FUNC_NOT_FOUND
};

class SourceLocation {
public:

};

class ExprContext {
public:

  ExprContext() {
    initialize();
  }

  ExprType* lookupVar(const std::string& identifier) {
    return &(variables[identifier]);
  }

  const UnaryFunc* lookupFunc(const std::string& identifier) {
    auto iter = unary_functions.find(identifier);
    if (iter == unary_functions.end()) {
      return nullptr;
    }
    return &(iter->second);
  }

  void report_error(SourceLocation location, EvalError error, const std::string detail) {
    errors.push_back(std::make_tuple(location, error, detail));
  }

private:
  void initialize() {
    variables.insert({ "SX", 1.0 });
    variables.insert({ "SY", 1.0 });
    variables.insert({ "SZ", 1.0 });
    variables.insert({ "SR", 0.0 });

    UnaryFunc roundFunc = [](ExprType value) {
      return std::round(value);
    };
    unary_functions.insert({ "@RND", roundFunc });

    UnaryFunc absFunc = [](ExprType value) {
      return std::abs(value);
    };
    unary_functions.insert({ "@ABS", absFunc });

    UnaryFunc intFunc = [](ExprType value) {
      double intpart;
      std::modf(value, &intpart);
      return intpart;
    };
    unary_functions.insert({ "@INT", intFunc });

    UnaryFunc fracFunc = [](ExprType value) {
      double intpart;
      return std::modf(value, &intpart);
    };
    unary_functions.insert({ "@FRAC", fracFunc });
  }

  std::vector<std::tuple<SourceLocation, EvalError, const std::string> > errors;
  std::unordered_map<std::string, ExprType> variables;
  std::unordered_map<std::string, UnaryFunc> unary_functions;
};

class ExprAst;

/**
 * Contains an ExprAst.
 */
struct Expression {
public:
  Expression() = default;
  Expression(ExprAst* exprAst) : exprAst(exprAst) {}
  Expression(const std::shared_ptr<ExprAst>& exprAst) : exprAst(exprAst) {}
  Expression(const Expression& expr) = default;

  template <typename T>
  Expression& unary(const Expression& e1) {
    exprAst.reset(new T(e1));
    return *this;
  }

  template <typename T>
  Expression& binary(const Expression& e1, const Expression& e2) {
    resetExpr(new T(e1, e2));
    return *this;
  }

  template <typename T>
  Expression& lit(const ExprType& value) {
    resetExpr(new T(value));
    return *this;
  }

  template <typename T>
  Expression& func(const std::string& identifier, const Expression& e1) {
    resetExpr(new T(identifier, e1));
    return *this;
  }

  template <typename T>
  Expression& reference(const std::string& identifier) {
    resetExpr(new T(identifier));
    return *this;
  }

  template <typename T>
  void resetExpr(T* val) {
    exprAst.reset(val);
  }

  std::shared_ptr<ExprAst> exprAst;
};

class ExprAst {
public:
  virtual ~ExprAst() {}
  virtual int args() = 0;
  virtual double evaluate(ExprContext* context) = 0;

  SourceLocation sourceLocation;
};

class LiteralExpr : public ExprAst {
public:
  LiteralExpr(ExprType value) : value(value) {}

  static Expression create(const ExprType& value) {
    return Expression(new LiteralExpr(value));
  }

  virtual int args() override {
    return 0;
  }

  virtual ExprType evaluate(ExprContext* context) override {
    return value;
  }

  const ExprType value;
};

class BinaryExpr : public ExprAst {
protected:
  BinaryExpr(
    const Expression& e1,
    const Expression& e2,
    std::function<ExprType(ExprType, ExprType)> func)
    : e1(e1), e2(e2), func(func) {}

public:

  virtual ExprType evaluate(ExprContext* context) override {
    ExprType v1 = e1.exprAst->evaluate(context);
    ExprType v2 = e2.exprAst->evaluate(context);
    return func(v1, v2);
  }

  virtual int args() override { return 2; }

  Expression e1;
  Expression e2;
  std::function<ExprType(ExprType, ExprType)> func;
};

class MulExpr : public BinaryExpr {
public:
  MulExpr(
    const Expression& e1,
    const Expression& e2)
    : BinaryExpr(
      e1,
      e2,
      [](ExprType v1, ExprType v2) {return v1 * v2; }) {}
};

class DivExpr : public BinaryExpr {
public:
  DivExpr(
    const Expression& e1,
    const Expression& e2)
    : BinaryExpr(
      e1,
      e2,
      [](ExprType v1, ExprType v2) {return v1 / v2; }) {}
};

class AddExpr : public BinaryExpr {
public:
  AddExpr(
    const Expression& e1,
    const Expression& e2)
    : BinaryExpr(
      e1,
      e2,
      [](ExprType v1, ExprType v2) {return v1 + v2; }) {}
};

class SubExpr : public BinaryExpr {
public:
  SubExpr(
    const Expression& e1,
    const Expression& e2)
    : BinaryExpr(
      e1,
      e2,
      [](ExprType v1, ExprType v2) {return v1 - v2; }) {}
};

class UnaryExpr : public ExprAst {
protected:
  UnaryExpr(
    const Expression& e1,
    std::function<ExprType(ExprType)> func)
    : e1(e1), func(func) {}

public:

  virtual ExprType evaluate(ExprContext* context) override {
    ExprType v1 = e1.exprAst->evaluate(context);
    return func(v1);
  }

  virtual int args() override { return 1; }

  Expression e1;
  std::function<ExprType(ExprType)> func;
};

class MinusUnaryExpr : public UnaryExpr {
public:
  MinusUnaryExpr(const Expression& e1)
    : UnaryExpr(
      e1,
      [](ExprType v1) { return -v1; }) {}
};

class PlusUnaryExpr : public UnaryExpr {
public:
  PlusUnaryExpr(const Expression& e1)
    : UnaryExpr(
      e1,
      [](ExprType v1) { return +v1; }) {}
};

class SymbolLookupExpr : public ExprAst {
public:

  SymbolLookupExpr(const std::string& identifier)
    : identifier(identifier) {}

  virtual int args() override { return 1; };

  virtual ExprType evaluate(ExprContext* context) override {
    ExprType* v1 = context->lookupVar(identifier);
    return *v1;
  }

  const std::string identifier;
};

class FunctionExpr : public ExprAst {
public:

  FunctionExpr(const std::string& identifier, const Expression& e1)
    : identifier(identifier), e1(e1) {}

  virtual int args() override { return 2; };

  virtual ExprType evaluate(ExprContext* context) override {
    ExprType v1 = e1.exprAst->evaluate(context);
    const UnaryFunc* func = context->lookupFunc(identifier);
    if (func) {
      return (*func)(v1);
    }
    context->report_error(sourceLocation, EvalError::FUNC_NOT_FOUND, identifier);
    return 0;
  }


  Expression e1;
  const std::string identifier;
};

} // namespace qli

namespace std {
ostream& operator << (ostream& out, const qli::Expression& expr) {
	out << "Expression";
	return out;
} // namespace std
}

#endif // __QLI_QLI_EXPRESSION_MODEL_H__