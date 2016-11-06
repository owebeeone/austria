

#if !defined(__QLI_QLI_PARSER_DEF_H__)
#define __QLI_QLI_PARSER_DEF_H__

#include "qli_model.h"

#include <boost/config/warning_disable.hpp>
#include <boost/spirit/include/qi.hpp>
#include <boost/spirit/include/lex_lexertl.hpp>
#include <boost/spirit/include/phoenix_operator.hpp>
#include <boost/phoenix/bind/bind_function_object.hpp>

#include <memory>
#include <string>
#include <tuple>
#include <vector>

namespace qli { namespace parser {
namespace lex = boost::spirit::lex;
namespace phoenix = boost::phoenix;

using boost::spirit::_1;
using boost::spirit::_2;
using boost::spirit::_val;
using boost::phoenix::val;

struct MatchingType {

};

struct QliRuleBuilder {
  virtual void prefixRegex(const std::string& prefix, bool atBolOnly) = 0;

};

struct QliRule {
  virtual void build(QliRuleBuilder* bulder) = 0;

};


template <typename Itype>
struct InstructionWrapper {
  typedef InstructionWrapper value_type;

  InstructionWrapper()
    : instructionPtr(new Itype())
  {}

  InstructionWrapper(const InstructionWrapper& expr) = default;

  Itype* operator->() const {
    return &*instructionPtr;
  }

  Itype& operator*() const {
    return *instructionPtr;
  }

  template <typename T>
  T& operator->*(T Itype::* memberPtr) const {
    return (*instructionPtr).*memberPtr;
  }

  std::shared_ptr<Itype> instructionPtr;
};

extern const MatchingType& MatchAllArg;



#if 1

template <typename Attribute = boost::spirit::unused_type>
struct TokenStates {
  TokenStates(
    const std::string& regex, 
    const std::initializer_list<LexerState> startStates,
    const LexerState& endState = INITIAL)
    : token(regex), startStates(startStates), endState(endState) {
    definitiions().push_back(this);
  }  
  
  TokenStates(
    const std::string& regex,
    const std::vector<LexerState>& startStates,
    const LexerState& endState = INITIAL)
    : token(regex), startStates(startStates), endState(endState) {
    definitiions().push_back(this);
  }

  template <typename Lexer>
  void add_token_definition(Lexer& lexer) const
  {
    for (auto state : startStates) {
      auto& defFunc = lexer.self(state.state(), endState.state());
      defFunc += token;
    }
  }

  template <typename Lexer>
  static void add_all_token_definitions(Lexer& lexer)
  {
    for (auto ts : definitiions()) {
      ts->add_token_definition(lexer);
    }
  }

  static std::vector<const TokenStates*>& definitiions() {
    static std::vector<const TokenStates*> states;
    return states;
  }

  lex::token_def<Attribute> token;
  std::vector<LexerState> startStates;
  LexerState endState;
};

struct Constants {

  const std::vector<LexerState> COMMAND_START = { MID_LINE, BOL };
  const std::vector<LexerState> BOL_ONLY = { BOL };

  TokenStates<std::string> MATCH_ALL{ "[^\n]*", { COMMENT }, INITIAL};
};

Constants& KVals() {
  static Constants constants;
  return constants;
}

struct Syntax {
  Syntax(const std::string& prefix_regex, 
         const std::string& alt_name,
         const std::vector<LexerState>& startStates,
         const LexerState endState)
    : startToken(prefix_regex, startStates, endState), name(alt_name) {}

  TokenStates<> startToken;
  const std::string name;

  static std::string nameToRegex(const std::string& name) {
    return std::string("(?i:") + name + ")";
  }

//  typedef decltype(startToken.token [
//    lex::_state = startToken.endState.state()]) StartRuleResultType;

  //auto start() {
  //  return startToken.token [ /*lex::_state = startToken.endState.state()*/ lex::_val ];
  //}
};

template <typename P>
class SyntaxParsertWrapper : public Syntax {
public:
  typedef P Wrapper;
  typedef typename P::skipper_type skipper_type;
  typedef typename P::Iterator Iterator;
  typedef typename P::RootRuleType RootRuleType;

  SyntaxParsertWrapper(const std::string& prefix_regex,
    const std::string& alt_name,
    const std::vector<LexerState>& startStates,
    const LexerState endState)
    : Syntax(prefix_regex, name, startStates, endState) {}

  virtual void initialize(
    P& parserWrapper, ExpressionGrammar<P>& eg, QliProgram& program) = 0;

  RootRuleType commandRule;
};

template <typename I, typename P>
class SyntaxSpec : public SyntaxParsertWrapper<P> {
public:
  typedef I IType;  // Instruction type.
  typedef SyntaxSpec<I, P> BaseType;

  typedef InstructionWrapper<IType> RuleValueType;
  typedef qi::rule<Iterator, RuleValueType(), skipper_type> IRuleType;

  SyntaxSpec(
    const std::string& name,
      const std::vector<LexerState>& startStates = COMMAND_START,
      const LexerState endState = INITIAL)
    : SyntaxParsertWrapper<P>(nameToRegex(name), name, startStates, endState)
  {}

  SyntaxSpec(
      const std::string& prefix_regex, 
      const std::string& name,
      const std::vector<LexerState>& startStates = COMMAND_START,
      const LexerState endState = INITIAL)
    : SyntaxParsertWrapper<P>(prefix_regex, name, startStates, endState)
  {}

  virtual void initialize(P& parserWrapper, ExpressionGrammar<P>& eg) = 0;

  virtual void initialize(
    P& parserWrapper, ExpressionGrammar<P>& eg, QliProgram& program) override {
    initialize(parserWrapper, eg);
    // This rule extracts the instruction and adds it to the program.
    commandRule = iRule [
        bind(
          [&program](RuleValueType& value) {
            program.add(value.instructionPtr);
          }, 
          _1
        )
    ];

    parserWrapper.root = commandRule;
  }

  IRuleType iRule;
};

template <typename P>
class RemCommentSyntax : public SyntaxSpec<RemComment, P> {
public:
  RemCommentSyntax()
    : BaseType("REM", KVals().BOL_ONLY, COMMENT)
  {}

  virtual void initialize(P& parserWrapper, ExpressionGrammar<P>& eg) override {
    iRule = startToken.token >> -(KVals().MATCH_ALL.token [
      bind(
        [&](InstructionWrapper<IType>& result, const std::string& value) {
          result->comment = value;
        },
        _val, 
        _1
      )
    ]);
  }

};

template <typename P>
class QuoteCommentSyntax : public SyntaxSpec<QuoteComment, P> {
public:
//  const Syntax& SYNTAX{ "'|\"", MatchAllArg, "quote" };  // A single ' or " to the end of line.
};

template <typename P>
class NeedleOnSyntax : public SyntaxSpec<NeedleOn, P> {
public:
//  const Syntax& SYNTAX{ "NO NEEDLE ON", MatchAllArg, "needle_on" };
};

template <typename P>
class NeedleOffSyntax : public SyntaxSpec<NeedleOff, P> {
public:
//  const Syntax& SYNTAX{ "NO NEEDLE OFF", MatchAllArg, "needle_off" };
};

template <typename P>
class NoOperationSyntax : public SyntaxSpec<NoOperation, P> {
public:
//  const Syntax& SYNTAX{ "NO", MatchAllArg };
};

template <typename P>
class LabelSyntax : public SyntaxSpec<Label, P> {
public:
//  const Syntax& SYNTAX{ '#', LabelArg("label"), "label" };
};

template <typename P>
class ClearSequenceSyntax : public SyntaxSpec<ClearSequence, P> {
public:
//  const Syntax& SYNTAX{ "CS" };
};

template <typename P>
class VectorMotionSyntax : public SyntaxSpec<VectorMotion, P> {
public:
  //const Syntax& SYNTAX{ "VM", AxiiArg('axes') };
};

template <typename P>
class CircleSyntax : public SyntaxSpec<Circle, P> {
public:
  //const Syntax& SYNTAX{ "CR", NumberArg('radius'), CommaNumberArg('start_angle'),
  //CommaNumberArg('angle_range'), OptionalLtArg('speed'),
  //OptionalGtArg('o') };
};

template <typename P>
class VectorPositionSyntax : public SyntaxSpec<VectorPosition, P> {
public:
  //const Syntax& SYNTAX{ "VP", NumberArg('d1'), CommaNumberArg('d2'),
  //OptionalLtArg('speed'), OptionalGtArg('o') };
};

template <typename P>
class WWSyntax : public SyntaxSpec<WW, P> {
public:
  //const Syntax& SYNTAX{ "WW", NumberArg('unk1'), CommaNumberArg('unk2'),
  //CommaNumberArg('unk3') };
};

template <typename P>
class ANSyntax : public SyntaxSpec<AN, P> {
public:
  //const Syntax& SYNTAX{ "AN", NumberArg('unk1', required = False), CommaNumberArg('unk2', required = False),
  //CommaNumberArg('unk3', required = False) };
};

template <typename P>
class VectorSequenceEndSyntax : public SyntaxSpec<VectorSequenceEnd, P> {
public:
//  const Syntax& SYNTAX{ "VE", QueryArg() };
};

template <typename P>
class BeginSyntax : public SyntaxSpec<Begin, P> {
public:
//  const Syntax& SYNTAX{ "BG", AxiiArg('axes') };
};

template <typename P>
class EndSyntax : public SyntaxSpec<End, P> {
public:
//  const Syntax& SYNTAX{ "EN", BitMaskArg('mask')};
};

template <typename P>
class AfterMoveSyntax : public SyntaxSpec<AfterMove, P> {
public:
//  const Syntax& SYNTAX{ "AM", AxiiArg('axes')};
};

template <typename P>
class AssignVariableSyntax : public SyntaxSpec<AssignVariable, P> {
public:
//  const Syntax& SYNTAX{ "([A-Za-z0-9]+)=", MatchAllArg(), name = 'assign'};
};

template <typename P>
class EmptyLineSyntax : public SyntaxSpec<EmptyLine, P> {
public:
//  const Syntax& SYNTAX{ "", name = 'empty'};
};

template <typename P>
class UnicodeBomSyntax : public SyntaxSpec<UnicodeBom, P> {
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

//
//template <typename Iterator, typename Lexer, typename ItypeType>
//struct QliCommandBuilder {
//  typedef typename GrammmerWrapper<Iterator, Lexer>::skipper_type skipper_type;
//
//  QliCommandBuilder(
//    lex::lexer<Lexer>* lexer,
//    ExpressionGrammar<Iterator, Lexer>& expression_grammer)
//    : lexer(lexer), expression_grammer(expression_grammer)
//  {
//
//  }
//
//  typedef InstructionWrapper<ItypeType> RuleValueType;
//
//  qi::rule<Iterator, RuleValueType(), skipper_type>  command;
//  lex::lexer<Lexer>* const lexer;
//  ExpressionGrammar<Iterator, Lexer>& expression_grammer;
//};
//
//template <typename Iterator, typename Lexer>
//struct QliProgramBuilder {
//
//  QliProgramBuilder(
//    lex::lexer<Lexer>* lexer,
//    ExpressionGrammar<Iterator, Lexer>& expression_grammer)
//    : lexer(lexer), expression_grammer(expression_grammer)
//  {
//  }
//
//  lex::lexer<Lexer>* const lexer;
//  ExpressionGrammar<Iterator, Lexer>& expression_grammer;
//};

#endif

template <typename PW>
struct TestProg1 {

  TestProg1(PW& parserWrapper, ExpressionGrammar<PW>& eg) {

    parserWrapper.root = eg.expression
      [bind(
        [this](const Expression& expr) {
          this->emit_expr(expr);
        },
        _1)
      ];
  }

  void emit_expr(const Expression& expr) const {
    ExprContext context;
    std::cout << expr.exprAst->evaluate(&context) << std::endl;
  }

  LexerState startState() {
    return INITIAL;
  }
};

template<class F, class...Ts, std::size_t...Is>
void for_each_in_tuple(std::tuple<Ts...> & tuple, F func, std::index_sequence<Is...>) {
  using expander = int[];
  (void)expander {
    0, ((void)func(std::get<Is>(tuple)), 0)...
  };
}

template<class F, class...Ts>
void for_each_in_tuple(std::tuple<Ts...> & tuple, F func) {
  for_each_in_tuple(tuple, func, std::make_index_sequence<sizeof...(Ts)>());
}

template <typename PW>
struct TestProg2 {

  TestProg2(PW& pw, ExpressionGrammar<PW>& eg) {
    KVals();
    // Initialize all token states with the lexer.
    TokenStates<>::add_all_token_definitions(pw.lexer);
    TokenStates<std::string>::add_all_token_definitions(pw.lexer);

    for_each_in_tuple(allSyntax, [&](SyntaxParsertWrapper<PW>& item) {
      item.initialize(pw, eg, qliProg);
    });
  }

  LexerState startState() {
    return BOL;
  }

  std::tuple<RemCommentSyntax<PW>> allSyntax;
  QliProgram qliProg;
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

  typedef ParserWrapper<iterator_type, lexer> parser_wrapper;

  // this is the type of the grammar to parse
  typedef ExpressionGrammar<parser_wrapper> expr_grammer;


  // Define vars.
  //lexer tokens;
  parser_wrapper wrapper;            // The actual parser.
  ExpressionTokens/*<lexer_type>*/ expr_tokens;

  expr_grammer calc;                  // Our parser definition.

  TestProg2<parser_wrapper> testProg;

  ParserRunner()
    : expr_tokens(&(wrapper.lexer)), calc(expr_tokens), testProg(wrapper, calc)
  {
    wrapper.init();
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
    const char* startState = testProg.startState().state();
    iterator_type iter = wrapper.lexer.begin(it, str.end(), startState);
    iterator_type end = wrapper.lexer.end();

    // Note how we use the lexer defined above as the skip parser. It must
    // be explicitly wrapped inside a state directive, switching the lexer 
    // state for the duration of skipping whitespace.

    // Parsing is done based on the the token stream, not the character 
    // stream read from the input.
    bool r = qi::phrase_parse(
      iter, 
      end, 
      *wrapper.grammar, 
      qi::in_state(WS.state())[wrapper.lexer.self]);

    return (r && iter == end);
  }
};


} } // namespace qli namespace parser

#endif //!defined(__QLI_QLI_PARSER_DEF_H__)
