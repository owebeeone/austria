

#if !defined(__QLI_QLI_EXPRESSION_PARSER_H__)
#define __QLI_QLI_EXPRESSION_PARSER_H__

#include "qli_expression_constants.h"
#include <qli_expression_model.h>

#include <string>

#include <boost/spirit/include/qi.hpp>
#include <boost/phoenix/function.hpp>
#include <boost/spirit/include/phoenix_operator.hpp>
#include <boost/spirit/include/phoenix_object.hpp>
#include <boost/phoenix/bind/bind_member_function.hpp>

namespace qli { namespace parser {
// Expression parser.

namespace lex = boost::spirit::lex;
namespace qi = boost::spirit::qi;
namespace phoenix = boost::phoenix;


template <typename Lexer>
struct ExpressionTokens
{
public:
  void add_token_definitions(lex::lexer<Lexer>* lexer)
  {
    // define the tokens to match
    identifier = IDENTIFIER_REGEX;
    constant = CONSTANTS_REGEX;

    // associate the tokens and the token set with the lexer
    lexer->self += lex::token_def<>('(') | ')' | '+' | '-' | '*' | '/' | '[' | ']';
    lexer->self += constant;
    lexer->self += identifier;

    // define the whitespace to ignore spaces, tabs, newlines
    lexer->self(WS) = lex::token_def<>(SPACE_REGEX);
  }

  // The following two tokens have an associated attribute type, 'identifier'
  // carries a string (the identifier name) and 'constant' carries the 
  // matched double value.
  //
  // Note: any token attribute type explicitly specified in a token_def<>
  //       declaration needs to be listed during token type definition as 
  //       well (see the typedef for the token_type below).
  //
  // The conversion of the matched input to an instance of this type occurs
  // once (on first access), which makes token attributes as efficient as 
  // possible. Moreover, token instances are constructed once by the lexer
  // library. From this point on tokens are passed by reference only, 
  // avoiding them being copied around.

  lex::token_def<std::string> identifier;
  lex::token_def<double> constant;
};


template <int N>
struct Ntype {
  enum { value = N };
};

template <
  typename Args,
  typename Cls,
  typename T,
  T M,
  typename nargs = typename Args::args_ntype>
  struct accessor;

template <
  typename Args,
  typename Args::stype M>
  struct accessor<Args, typename Args::ctype, typename Args::stype, M, Ntype<1> > {
  using ctype = typename Args::ctype;
  using type0 = typename Args::type0;
  using nargs = typename Args::args_ntype;

  template <typename T>
  struct result { typedef T type; };

  template <typename T>
  ctype operator()(T v) const {
    return (ctype().*M)(v);
  }
};

template <
  typename Args,
  typename Args::stype M>
  struct accessor<Args, typename Args::ctype, typename Args::stype, M, Ntype<2> > {
  using ctype = typename Args::ctype;
  using type0 = typename Args::type0;
  using type1 = typename Args::type1;
  using nargs = typename Args::args_ntype;

  template <typename T>
  struct result { typedef T type; };

  template <typename T, typename U>
  ctype operator()(T v, U w) const {
    return (ctype().*M)(v, w);
  }
};


template <typename T>
struct ArgType;

template <typename Ret, typename Cls, typename P0>
struct ArgType<Ret(Cls::*)(P0&)> {
  typedef Ntype<1> args_ntype;
  typedef P0 type0;
  typedef Cls ctype;
  typedef Ret(Cls::*stype)(P0&);
};

template <typename Ret, typename Cls, typename P0, typename P1>
struct ArgType<Ret(Cls::*)(P0&, P1&)> {
  typedef Ntype<2> args_ntype;
  typedef P0 type0;
  typedef P1 type1;
  typedef Cls ctype;
  typedef Ret(Cls::*stype)(P0&, P1&);
};

template <typename T>
typename ArgType<T> deduce_params(T member);


#define DEF_FUNC(member, name) \
boost::phoenix::function<accessor< \
decltype(deduce_params(&Expression::member)), \
decltype(deduce_params(&Expression::member))::ctype, \
decltype(deduce_params(&Expression::member))::stype, \
&Expression::member>> name;

DEF_FUNC(binary<qli::MulExpr>, p_mul)
DEF_FUNC(binary<qli::DivExpr>, p_div)
DEF_FUNC(binary<qli::AddExpr>, p_add)
DEF_FUNC(binary<qli::SubExpr>, p_sub)
DEF_FUNC(unary<qli::MinusUnaryExpr>, p_minus)
DEF_FUNC(unary<qli::PlusUnaryExpr>, p_plus)
DEF_FUNC(func<qli::FunctionExpr>, p_func)
DEF_FUNC(lit<qli::LiteralExpr>, p_literal)
DEF_FUNC(reference<qli::SymbolLookupExpr>, p_reference)

#undef DEF_FUNC



template <typename Iterator, typename Lexer>
struct GrammmerWrapper {

  typedef qi::in_state_skipper<Lexer> skipper_type;

  GrammmerWrapper(qi::rule<Iterator, skipper_type>& final_term)
    : grammar(final_term)
  {}

  GrammmerWrapper(const GrammmerWrapper&) = delete;
  GrammmerWrapper operator=(const GrammmerWrapper&) = delete;

  qi::grammar<Iterator, skipper_type> grammar;
};


template <typename Iterator, typename Lexer>
struct ExpressionGrammar
{
  typedef typename GrammmerWrapper<Iterator, Lexer>::skipper_type skipper_type;

  template <typename TokenDef>
  ExpressionGrammar(TokenDef const& tok)
  {
    using boost::spirit::_val;

    program = expression
      [bind(
        [this](const Expression& expr) {
            this->emit_expr(expr); 
        }, 
        _1)
      ];

    expression =
      term[_val = _1]
      >> *(('+' >> term		[_val = p_add(_val, _1)])
        | ('-' >> term	[_val = p_sub(_val, _1)])
        )
      ;

    term =
      factor[_val = _1]
      >> *(('*' >> factor	[_val = p_mul(_val, _1)])
        | ('/' >> factor	[_val = p_div(_val, _1)])
        )
      ;

    factor =
      tok.constant			[_val = p_literal(_1)]
      | (tok.identifier >> '[' >> expression >> ']')[_val = p_func(_1, _2)]
      | tok.identifier		[_val = p_reference(_1)]
      | ('(' >> expression >> ')')[_val = _1]
      | '-' >> factor		[_val = p_minus(_1)]
      | '+' >> factor		[_val = p_plus(_1)]
      ;

  }

  void emit_expr(const Expression& expr) const {
    ExprContext context;
    std::cout << expr.exprAst->evaluate(&context) << std::endl;
  }
  void emit_val(int i) const {
    std::cout << i << std::endl;
  }

  void (ExpressionGrammar::*emit_expr_func)(const Expression& expr) const;// = &emit_expr;

  qi::rule<Iterator, skipper_type> program;

  qi::rule<Iterator, Expression(), skipper_type>  expression, factor, term;
};

} } // namespace qli namespace parser


#endif