

#if !defined(__QLI_QLI_PARSER_DEF_H__)
#define __QLI_QLI_PARSER_DEF_H__

#include "qli_model.h"

#include <boost/config/warning_disable.hpp>
#include <boost/spirit/include/qi.hpp>
#include <boost/spirit/include/lex_lexertl.hpp>
#include <boost/spirit/include/phoenix_operator.hpp>

#include <memory>
#include <string>
#include <tuple>
#include <vector>

namespace qli { namespace parser {
namespace lex = boost::spirit::lex;

struct MatchingType {

};

struct QliRuleBuilder {
  virtual void prefixRegex(const std::string& prefix, bool atBolOnly) = 0;

};

struct QliRule {
  virtual void build(QliRuleBuilder* bulder) = 0;

};


template <typename ItypeType>
struct InstructionWrapper {
  InstructionWrapper()
    : command_ptr(new ItypeType())
  {}

  std::shared_ptr<ItypeType> command_ptr;
};

extern const MatchingType& MatchAllArg;

struct Syntax {
  Syntax(const std::string& prefix_regex, const std::string& alt_name)
    : matcher(prefix_regex),
      name(alt_name)
  {}

  Syntax onlyAtBol(bool only_at_bol = true) const {
    Syntax result = *this;
    result.only_at_bol = only_at_bol;
  }

  lex::token_def<std::string> matcher;
  const std::string name;
  bool only_at_bol = false;
};

template <typename I>
class SyntaxSpec : public Syntax {
public:
  typedef I IType;  // Instruction type.
  typedef SyntaxSpec<I> BaseType;

  SyntaxSpec(const std::string& prefix_regex)
    : Syntax(prefix_regex, prefix_regex)
  {}

  SyntaxSpec(const std::string& prefix_regex, const std::string& alt_name)
    : Syntax(prefix_regex, alt_name)
  {}

  struct MatcherType {

  };

  struct MatchAllType : public MatcherType {
    MatchAllType(std::string IType::* dest) {

    }
  };

  template <typename V>
  std::shared_ptr<MatcherType> matchAll(V IType::* dest) {
    return new MatchAllType(dest);
  }


  template <typename TMatcher>
  void addMatcher(const TMatcher& matcher) {
//    matchers
  }

  std::list<std::shared_ptr<MatcherType>> matchers;
};

class RemCommentSyntax : public SyntaxSpec<RemComment> {
public:
  RemCommentSyntax()
    : BaseType("REM")
  {
    onlyAtBol();
    //addMatcher(matchAll(&IType::comment));
  }

//  const Syntax& SYNTAX = Syntax{ "REM", MatchAllArg }.onlyAtBol();
};

class QuoteComment : public SyntaxSpec<QuoteComment> {
public:
//  const Syntax& SYNTAX{ "'|\"", MatchAllArg, "quote" };  // A single ' or " to the end of line.
};

class NeedleOn : public SyntaxSpec<NeedleOn> {
public:
//  const Syntax& SYNTAX{ "NO NEEDLE ON", MatchAllArg, "needle_on" };
};

class NeedleOff : public SyntaxSpec<NeedleOff> {
public:
//  const Syntax& SYNTAX{ "NO NEEDLE OFF", MatchAllArg, "needle_off" };
};

class NoOperation : public SyntaxSpec<NoOperation> {
public:
//  const Syntax& SYNTAX{ "NO", MatchAllArg };
};

class Label : public SyntaxSpec<Label> {
public:
//  const Syntax& SYNTAX{ '#', LabelArg("label"), "label" };
};

class ClearSequence : public SyntaxSpec<ClearSequence> {
public:
//  const Syntax& SYNTAX{ "CS" };
};

class VectorMotion : public SyntaxSpec<VectorMotion> {
public:
  //const Syntax& SYNTAX{ "VM", AxiiArg('axes') };
};

class Circle : public SyntaxSpec<Circle> {
public:
  //const Syntax& SYNTAX{ "CR", NumberArg('radius'), CommaNumberArg('start_angle'),
  //CommaNumberArg('angle_range'), OptionalLtArg('speed'),
  //OptionalGtArg('o') };
};

class VectorPosition : public SyntaxSpec<VectorPosition> {
public:
  //const Syntax& SYNTAX{ "VP", NumberArg('d1'), CommaNumberArg('d2'),
  //OptionalLtArg('speed'), OptionalGtArg('o') };
};

class WW : public SyntaxSpec<WW> {
public:
  //const Syntax& SYNTAX{ "WW", NumberArg('unk1'), CommaNumberArg('unk2'),
  //CommaNumberArg('unk3') };
};

class AN : public SyntaxSpec<AN> {
public:
  //const Syntax& SYNTAX{ "AN", NumberArg('unk1', required = False), CommaNumberArg('unk2', required = False),
  //CommaNumberArg('unk3', required = False) };
};

class VectorSequenceEnd : public SyntaxSpec<VectorSequenceEnd> {
public:
//  const Syntax& SYNTAX{ "VE", QueryArg() };
};

class Begin : public SyntaxSpec<Begin> {
public:
//  const Syntax& SYNTAX{ "BG", AxiiArg('axes') };
};

class End : public SyntaxSpec<End> {
public:
//  const Syntax& SYNTAX{ "EN", BitMaskArg('mask')};
};

class AfterMove : public SyntaxSpec<AfterMove> {
public:
//  const Syntax& SYNTAX{ "AM", AxiiArg('axes')};
};

class AssignVariable : public SyntaxSpec<AssignVariable> {
public:
//  const Syntax& SYNTAX{ "([A-Za-z0-9]+)=", MatchAllArg(), name = 'assign'};
};

class EmptyLine : public SyntaxSpec<EmptyLine> {
public:
//  const Syntax& SYNTAX{ "", name = 'empty'};
};

class UnicodeBom : public SyntaxSpec<UnicodeBom> {
public:
  // Some files contain a UTF8 BOM character which technically is illegal but some unicode
  // conversions incorrectly insert them.Let's eat them and ignore them.
//  const Syntax& SYNTAX{ "\xEF\xBB\xBF", name = 'unicode_bom', terminator = '' };
};


template <typename T>
struct CommandImpl : public T {

};
/*
struct LexSpecBase {
  LexSpecBase(const SyntaxSpec<>& command) : command(command) {}

  const SyntaxSpec<>& command;
};

template <typename T>
struct LexSpec : LexSpecBase  {
  LexSpec() : LexSpecBase(* new CommandImpl<T>() ) {}
};

inline std::vector<LexSpecBase> getCommands() {
  static std::vector<LexSpecBase> commands = {
    LexSpec<RemComment>(),
    LexSpec<Circle>(),
    LexSpec<VectorPosition>(),
    LexSpec<QuoteComment>(),
    LexSpec<NeedleOn>(),
    LexSpec<NeedleOff>(),
    LexSpec<NoOperation>(),
    LexSpec<Label>(),
    LexSpec<ClearSequence>(),
    LexSpec<VectorMotion>(),
    LexSpec<VectorSequenceEnd>(),
    LexSpec<Begin>(),
    LexSpec<AfterMove>(),
    LexSpec<End>(),
    LexSpec<WW>(),
    LexSpec<AN>(),
    LexSpec<AssignVariable>(),
    LexSpec<EmptyLine>(),
    LexSpec<UnicodeBom>()
  };

  return commands;
}

*/
using COMMANDS = std::tuple<
  Circle,
  VectorPosition,
  RemComment,
  QuoteComment,
  NeedleOn,
  NeedleOff,
  NoOperation,
  Label,
  ClearSequence,
  VectorMotion,
  VectorSequenceEnd,
  Begin,
  AfterMove,
  End,
  WW,
  AN,
  AssignVariable,
  EmptyLine,
  UnicodeBom>;


template <typename Iterator, typename Lexer, typename ItypeType>
struct QliCommandBuilder {
  typedef typename GrammmerWrapper<Iterator, Lexer>::skipper_type skipper_type;

  QliCommandBuilder(
    lex::lexer<Lexer>* lexer,
    ExpressionGrammar<Iterator, Lexer>& expression_grammer)
    : lexer(lexer), expression_grammer(expression_grammer)
  {

  }

  typedef InstructionWrapper<ItypeType> RuleValueType;

  qi::rule<Iterator, RuleValueType(), skipper_type>  command;
  lex::lexer<Lexer>* const lexer;
  ExpressionGrammar<Iterator, Lexer>& expression_grammer;
};

template <typename Iterator, typename Lexer>
struct QliProgramBuilder {

  QliProgramBuilder(
    lex::lexer<Lexer>* lexer,
    ExpressionGrammar<Iterator, Lexer>& expression_grammer)
    : lexer(lexer), expression_grammer(expression_grammer)
  {
  }

  lex::lexer<Lexer>* const lexer;
  ExpressionGrammar<Iterator, Lexer>& expression_grammer;
};

struct ParserRunner {
  // iterator type used to expose the underlying input stream
  typedef std::string::const_iterator base_iterator_type;

  // This is the lexer token type to use. The second template parameter lists 
  // all attribute types used for token_def's during token definition (see 
  // example5_base_tokens<> above). Here we use the predefined lexertl token 
  // type, but any compatible token type may be used instead.
  //
  // If you don't list any token attribute types in the following declaration 
  // (or just use the default token type: lexertl_token<base_iterator_type>)  
  // it will compile and work just fine, just a bit less efficient. This is  
  // because the token attribute will be generated from the matched input  
  // sequence every time it is requested. But as soon as you specify at 
  // least one token attribute type you'll have to list all attribute types 
  // used for token_def<> declarations in the token definition class above,  
  // otherwise compilation errors will occur.
  typedef lex::lexertl::token<
    base_iterator_type, boost::mpl::vector<double, std::string>
  > token_type;

  // Here we use the lexertl based lexer engine.
  typedef lex::lexertl::lexer<token_type> lexer_type;

  typedef lex::lexer<lexer_type> lexer;

  // This is the token definition type (derived from the given lexer type).
  //typedef example5_tokens<lexer_type> example5_tokens;

  // this is the iterator type exposed by the lexer 
  typedef lexer_type::iterator_type iterator_type;

  // this is the type of the grammar to parse
  typedef ExpressionGrammar<iterator_type, lexer::lexer_def> expr_grammer;

  typedef GrammmerWrapper<iterator_type, lexer::lexer_def> grammer_wrapper;

  // Define vars.
  lexer tokens;
  ExpressionTokens<lexer_type> expr_tokens;

  expr_grammer calc;                  // Our parser definition.
  grammer_wrapper wrapper;            // The actual parser.

  ParserRunner()
    : calc(expr_tokens), wrapper(calc.program)
  {
    expr_tokens.add_token_definitions(&tokens);
  }

  bool parse(const std::string& str)
  {

    // now we use the types defined above to create the lexer and grammar
    // object instances needed to invoke the parsing process
    //example5_tokens tokens;                         // Our lexer

    //lexer tokens;
    //ExpressionTokens<lexer_type> expr_tokens;
    //expr_tokens.add_token_definitions(&tokens);
    //grammer calc(expr_tokens);                  // Our parser


    // At this point we generate the iterator pair used to expose the
    // tokenized input stream.
    std::string::const_iterator it = str.begin();
    iterator_type iter = tokens.begin(it, str.end());
    iterator_type end = tokens.end();

    // Parsing is done based on the the token stream, not the character 
    // stream read from the input.
    // Note how we use the lexer defined above as the skip parser. It must
    // be explicitly wrapped inside a state directive, switching the lexer 
    // state for the duration of skipping whitespace.

    bool r = qi::phrase_parse(iter, end, wrapper.grammar, qi::in_state(WS)[tokens.self]);

    return (r && iter == end);
  }
};


} } // namespace qli namespace parser

#endif //!defined(__QLI_QLI_PARSER_DEF_H__)
