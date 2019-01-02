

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
#include <boost/spirit/include/lex_lexertl.hpp>

namespace qli { namespace parser {
// Expression parser.

namespace lex = boost::spirit::lex;
namespace qi = boost::spirit::qi;
namespace phoenix = boost::phoenix;

using boost::spirit::_1;
using boost::spirit::_2;
using boost::spirit::_3;


struct ExpressionTokens
{
public:
  template <typename Lexer>
  ExpressionTokens(Lexer* lexer)
  {
    // define the tokens to match
    identifier = IDENTIFIER_REGEX;
    constant = CONSTANTS_REGEX;

    // Tokens used by expression and some others used by BMC
    lexer->self = lex::token_def<>('(') 
        | ')' | '+' | '-' | '*' | '/' | '[' | ']' 
        | ',' | '<' | '>' | '?';
    lexer->self += constant;
    lexer->self += identifier;

    // define the whitespace to ignore spaces, tabs, newlines
    lexer->self(WS.state()) = lex::token_def<>(SPACE_REGEX);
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
ArgType<T> deduce_params(T member);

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

template <typename I, typename L>
struct ParserWrapper {
  typedef I Iterator;

  typedef L LexerType;
  typedef typename LexerType::lexer_def Lexer;
  typedef qi::in_state_skipper<Lexer> skipper_type;
  typedef qi::rule<Iterator, skipper_type> RootRuleType;

  ParserWrapper() {}
  ParserWrapper(const ParserWrapper&) = delete;
  ParserWrapper operator=(const ParserWrapper&) = delete;

  void init() {
    grammar = new  qi::grammar<Iterator, skipper_type>(root);
  }

  RootRuleType root;
  LexerType lexer;
  qi::grammar<Iterator, skipper_type>* grammar;
};

template <typename PW>
struct ExpressionGrammar
{

  typedef typename PW::skipper_type skipper_type;
  typedef typename PW::Iterator Iterator;
  typedef typename PW::Lexer Lexer;

  template <typename TokenDef>
  ExpressionGrammar(TokenDef const& tok)
  {
    using boost::spirit::_val;

    expression =
      term                [_val = _1]
      >> *(('+' >> term		[_val = p_add(_val, _1)])
        | ('-' >> term    [_val = p_sub(_val, _1)])
        )
      ;

    term =
      factor              [_val = _1]
      >> *(('*' >> factor	[_val = p_mul(_val, _1)])
        | ('/' >> factor	[_val = p_div(_val, _1)])
        )
      ;

    factor =
      tok.constant			  [_val = p_literal(_1)]
      | (tok.identifier >> '[' >> expression >> ']')[_val = p_func(_1, _2)]
      | tok.identifier		[_val = p_reference(_1)]
      | ('(' >> expression >> ')')[_val = _1]
      | '-' >> factor		  [_val = p_minus(_1)]
      | '+' >> factor		  [_val = p_plus(_1)]
      ;

    BOOST_SPIRIT_DEBUG_NODE(expression);
    BOOST_SPIRIT_DEBUG_NODE(term);
    BOOST_SPIRIT_DEBUG_NODE(factor);
  }

  qi::rule<Iterator, Expression(), skipper_type>  expression, factor, term;
};



} } // namespace qli namespace parser


#endif
