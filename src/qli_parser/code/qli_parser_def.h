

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

#include <assert.h>

#pragma warning( disable : 4503 )

namespace qli { namespace parser {
namespace lex = boost::spirit::lex;
namespace phoenix = boost::phoenix;

using boost::spirit::_1;
using boost::spirit::_2;
using boost::spirit::_val;
using boost::phoenix::val;

struct MatchingType {

};
extern const MatchingType& MatchAllArg;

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

template <typename P>
struct Initializable {
  virtual ~Initializable() {}

  virtual void initialize(P& p) = 0;
};

template <typename P>
struct InitializableCollection {

  void initializeAll(P& wrapper) {
    for (auto item : collection) {
      item->initialize(wrapper);
    }
  }

  void add(Initializable<P>* item) {
    collection.push_back(item);
  }

  std::vector<Initializable<P>*> collection;
};

template <typename P, typename Attribute = boost::spirit::unused_type>
class TokenStates : public Initializable<P> {
public:
  typedef typename P::Lexer Lexer;
  typedef typename P::Iterator Iterator;
  typedef typename P::skipper_type skipper_type;

  typedef qi::rule<Iterator, Attribute(), skipper_type> RuleType;

  TokenStates(
    InitializableCollection<P>& tsi,
    const std::string& regex, 
    const std::initializer_list<LexerState> startStates,
    const LexerState& endState = INITIAL)
    : regex(regex), endState(endState) {
    construct(startStates);
    tsi.add(this);
  }  
  
  TokenStates(
    InitializableCollection<P>& tsi,
    const std::string& regex,
    const std::vector<LexerState>& startStates,
    const LexerState& endState = INITIAL)
    : regex(regex), endState(endState) {
    construct(startStates);
    tsi.add(this);
  }

  RuleType& rule() const {
    return tokenRules.back()->rule;
  }

  virtual void initialize(P& wrapper) override {
    for (auto tokenRule : tokenRules) {
      // Note: MSVC has trouble without first taking a reference.
      auto& lexer_state = wrapper.lexer.self(tokenRule->startState.state(), endState.state());
      lexer_state += tokenRule->token;
    }
  }

private:
  void construct(const std::vector<LexerState>& startStates) {
    assert(!startStates.empty());

    std::shared_ptr<TokenRule> prev_token_rule;
    for (auto state : startStates) {
      std::shared_ptr<TokenRule> tokenRule{ new TokenRule(regex, state) };
      tokenRules.push_back(tokenRule);

      if (prev_token_rule) {
        // Concatenate previous.
        tokenRule->rule = prev_token_rule->rule | tokenRule->token;
      } else {
        tokenRule->rule = tokenRule->token;
      }

      prev_token_rule = tokenRule;
    }
  }

  // Each token_def may only be associated with the lexer once.
  // To accomplish the goal of multiple states, a concatenation of
  // rules are made to associate all the token_defs with a single term.
  struct TokenRule {
    TokenRule(const std::string& regex, LexerState& startState)
      : token(regex), startState(startState) {}
    lex::token_def<Attribute> token;
    LexerState startState;
    RuleType rule;
  };

  const std::string regex;
  const LexerState endState;
  std::vector<std::shared_ptr<TokenRule>> tokenRules;
};

template <typename P>
struct SharedTerms {
  typedef typename P::RootRuleType RootRuleType;

  SharedTerms(P& pw) {
    tsc.initializeAll(pw);
  }

  InitializableCollection<P> tsc;

  // MATCH_ALL starts at the COMMENT state only.
  TokenStates<P, std::string> MATCH_ALL{ tsc, "[^\n]*", { COMMENT }, INITIAL };
  TokenStates<P> SEMI{ 
    tsc,
    ";", 
    { COMMENT, BOL, MID_LINE, INITIAL, COORD_SYSTEM, PLANES_STATE },
    MID_LINE 
  };

  // Matches a co-ordinate system.
  TokenStates<P, std::string> COORD{ tsc, 
    "(?i:[ABCDEFGHST]+)", { COORD_SYSTEM }, INITIAL };

  // Matches XY, X,Y A,X etc.
  TokenStates<P, std::string> PLANES{ tsc,
    "([a-zA-Z](,?[a-zA-Z])*)+", { PLANES_STATE }, INITIAL };
};


template <typename P>
struct SyntaxInitializeParams : public Initializable<P> {

  typedef typename P::RootRuleType RootRuleType;

  struct InitParams {
    P& parserWrapper;
    ExpressionGrammar<P>& eg;
    ExpressionTokens& exprTokens;
    const SharedTerms<P>& terms;
  };

  struct ProgramInitParams {
    InitParams initParams;
    QliProgram& program;
    RootRuleType* previousRule;
  };

};


template <typename P, typename Attribute = boost::spirit::unused_type>
struct Syntax : public Initializable<typename SyntaxInitializeParams<P>::ProgramInitParams> {

  typedef P Wrapper;
  typedef typename P::skipper_type skipper_type;
  typedef typename P::Iterator Iterator;
  typedef typename P::RootRuleType RootRuleType;
  typedef typename P::Lexer Lexer;

  typedef typename SyntaxInitializeParams<P>::ProgramInitParams ProgramInitParams;
  typedef typename SyntaxInitializeParams<P>::InitParams InitParams;
  typedef InitializableCollection<ProgramInitParams> SyntaxCollection;

  Syntax(
      SyntaxCollection& sc,
      const std::string& prefix_regex, 
      const std::string& alt_name,
      const std::vector<LexerState>& startStates,
      const LexerState endState)
    : startToken(tsc, prefix_regex, startStates, endState), name(alt_name) {
    sc.add(this);
  }

  virtual ~Syntax() {}

  virtual void initialize(ProgramInitParams& pip) override = 0;

  static std::string nameToRegex(const std::string& name) {
    return std::string("(?i:") + name + ")";
  }

  InitializableCollection<P> tsc;
  TokenStates<P, Attribute> startToken;
  const std::string name;
};

template <typename P, typename Attribute = boost::spirit::unused_type>
class SyntaxParsertWrapper : public Syntax<P, Attribute> {
public:

  SyntaxParsertWrapper(
    SyntaxCollection& sc, 
    const std::string& prefix_regex,
    const std::string& alt_name,
    const std::vector<LexerState>& startStates,
    const LexerState endState)
    : Syntax<P, Attribute>(sc, prefix_regex, name, startStates, endState) {}


  RootRuleType commandRule;
};

template <typename I, typename P, typename Attribute = boost::spirit::unused_type>
class SyntaxSpec : public SyntaxParsertWrapper<P, Attribute> {
public:
  typedef I IType;  // Instruction type.
  typedef SyntaxSpec<I, P, Attribute> BaseType;

  typedef InstructionWrapper<IType> RuleValueType;
  typedef qi::rule<Iterator, RuleValueType(), skipper_type> IRuleType;

  SyntaxSpec(
      SyntaxCollection& sc,
      const std::string& name,
      const std::vector<LexerState>& startStates = COMMAND_START,
      const LexerState endState = INITIAL)
    : SyntaxParsertWrapper<P, Attribute>(
      sc, nameToRegex(name), name, startStates, endState)
  {}

  SyntaxSpec(
      SyntaxCollection& sc,
      const std::string& prefix_regex, 
      const std::string& name,
      const std::vector<LexerState>& startStates = COMMAND_START,
      const LexerState endState = INITIAL)
    : SyntaxParsertWrapper<P, Attribute>(
      sc, prefix_regex, name, startStates, endState)
  {}

  virtual void initializeInstruction(InitParams& ip) = 0;

  virtual void initialize(ProgramInitParams& pip) override {
    tsc.initializeAll(pip.initParams.parserWrapper);
    initializeInstruction(pip.initParams);
    // This rule extracts the instruction and adds it to the program.
    QliProgram& program = pip.program;
    auto ruleDef = iRule [
        bind(
            [&program](RuleValueType& value) {
              program.add(value.instructionPtr);
            }, 
            _1
        )
      ];

    // Cascade the rules together.
    if (pip.previousRule == nullptr) {
      commandRule = ruleDef;
    } else {
      commandRule = ruleDef | (*pip.previousRule);
    }
    pip.previousRule = &commandRule;
  }

  // Helper method for creating lambdas for filling in fields.
  template <typename S, typename R>
  inline auto field_lambda(R IType::* memberPtr) {
    return [memberPtr](InstructionWrapper<IType>& result, const S& value) {
      result->*memberPtr = value;
    };
  }

  // Create a phoenix lambda for filling in fields.
  template <typename S, typename R>
  inline auto field_fill(R IType::* memberPtr) {
    return bind(
      field_lambda<S>(memberPtr),
      _val,
      _1
    );
  }

  // Create a phoenix lambda for filling in field with a constant.
  template <typename S, typename R>
  inline auto field_fill_const(R IType::* memberPtr, const S& value) {
    return bind(
      field_lambda<S>(memberPtr),
      _val,
      val(value)
    );
  }

  IRuleType iRule;
};

template <typename P>
class RemCommentSyntax : public SyntaxSpec<RemComment, P> {
public:
  RemCommentSyntax(SyntaxCollection& sc)
    : BaseType(sc, "REM", { BOL }, COMMENT)
  {}

  virtual void initializeInstruction(InitParams& ip) override {
    iRule = startToken.rule() >> -(ip.terms.MATCH_ALL.rule() [
      field_fill<std::string>(&IType::comment)
    ]);
  }

};

template <typename P>
class CircleSyntax : public SyntaxSpec<Circle, P> {
public:

  CircleSyntax(SyntaxCollection& sc)
    : BaseType(sc, "CR", { BOL, MID_LINE }, INITIAL)
  {}

  virtual void initializeInstruction(InitParams& ip) override {
    iRule = startToken.rule() 
      >> ip.eg.expression[
        field_fill<Expression>(&IType::radius)
      ]
      >> ',' >> ip.eg.expression[
        field_fill<Expression>(&IType::start_angle)
      ]
      >> ',' >> ip.eg.expression[
        field_fill<Expression>(&IType::angle_range)
      ] 
      >> -(
        '<' >> ip.eg.expression[
          field_fill<Expression>(&IType::start_speed)
        ]
      )
      >> -(
        '>' >> ip.eg.expression[
          field_fill<Expression>(&IType::o)
        ]
      );
  }

};

template <typename P>
class VectorPositionSyntax : public SyntaxSpec<VectorPosition, P> {
public:
  VectorPositionSyntax(SyntaxCollection& sc)
    : BaseType(sc, "VP", { BOL, MID_LINE }, INITIAL)
  {}

  virtual void initializeInstruction(InitParams& ip) override {
    iRule = startToken.rule() 
      >> ip.eg.expression[
        field_fill<Expression>(&IType::d1)
      ]
      >> ',' >> ip.eg.expression[
        field_fill<Expression>(&IType::d2)
      ]
      >> -(
        '<' >> ip.eg.expression[
          field_fill<Expression>(&IType::start_speed)
        ]
      )
      >> -(
        '>' >> ip.eg.expression[
          field_fill<Expression>(&IType::o)
        ]
      );
  }
  //const Syntax& SYNTAX{ "VP", NumberArg('d1'), CommaNumberArg('d2'),
  //OptionalLtArg('speed'), OptionalGtArg('o') };
};

template <typename P>
class QuoteCommentSyntax : public SyntaxSpec<QuoteComment, P> {
public:
  QuoteCommentSyntax(SyntaxCollection& sc)
    : BaseType(sc, "['\\\"]", "quote_comment", { BOL, MID_LINE }, COMMENT)
  {}

  virtual void initializeInstruction(InitParams& ip) override {
    iRule = startToken.rule() >> -(ip.terms.MATCH_ALL.rule()[
      field_fill<std::string>(&IType::comment)
    ]);
  }
};

template <typename P>
class NeedleOnSyntax : public SyntaxSpec<NeedleOn, P> {
public:
  NeedleOnSyntax(SyntaxCollection& sc)
    : BaseType(sc, "NO[ \\t]+NEEDLE[ \\t]+ON", "needle_on", { BOL, MID_LINE }, COMMENT)
  {}

  virtual void initializeInstruction(InitParams& ip) override {
    iRule = startToken.rule() >> -(ip.terms.MATCH_ALL.rule()[
      field_fill<std::string>(&IType::comment)
    ]);
  }

//  const Syntax& SYNTAX{ "NO NEEDLE ON", MatchAllArg, "needle_on" };
};

template <typename P>
class NeedleOffSyntax : public SyntaxSpec<NeedleOff, P> {
public:
  NeedleOffSyntax(SyntaxCollection& sc)
    : BaseType(sc, "NO[ \\t]+NEEDLE[ \\t]+OFF", "needle_off", { BOL, MID_LINE }, COMMENT)
  {}

  virtual void initializeInstruction(InitParams& ip) override {
    iRule = startToken.rule() >> -(ip.terms.MATCH_ALL.rule()[
      field_fill<std::string>(&IType::comment)
    ]);
  }

//  const Syntax& SYNTAX{ "NO NEEDLE OFF", MatchAllArg, "needle_off" };
};

template <typename P>
class NoOperationSyntax : public SyntaxSpec<NoOperation, P> {
public:
  NoOperationSyntax(SyntaxCollection& sc)
    : BaseType(sc, "NO", { BOL, MID_LINE }, COMMENT)
  {}

  virtual void initializeInstruction(InitParams& ip) override {
    iRule = startToken.rule() >> -(ip.terms.MATCH_ALL.rule()[
      field_fill<std::string>(&IType::comment)
    ]);
  }
//  const Syntax& SYNTAX{ "NO", MatchAllArg };
};

template <typename P>
class LabelSyntax : public SyntaxSpec<Label, P> {
public:
  LabelSyntax(SyntaxCollection& sc)
    : BaseType(sc, "#", "label", { BOL }, INITIAL)
  {}

  virtual void initializeInstruction(InitParams& ip) override {
    iRule = startToken.rule() >> ip.exprTokens.identifier [
      field_fill<std::string>(&IType::labelId)
    ];
  }
//  const Syntax& SYNTAX{ '#', LabelArg("label"), "label" };
};

template <typename P>
class ClearSequenceSyntax : public SyntaxSpec<ClearSequence, P> {
public:
  ClearSequenceSyntax(SyntaxCollection& sc)
    : BaseType(sc, "CS", { BOL, MID_LINE }, COORD_SYSTEM)
  {}

  virtual void initializeInstruction(InitParams& ip) override {
    iRule = startToken.rule() >> -(ip.terms.COORD.rule()[
      field_fill<std::string>(&IType::axis)
    ]);
  }
//  const Syntax& SYNTAX{ "CS" };
};

template <typename P>
class VectorMotionSyntax : public SyntaxSpec<VectorMotion, P> {
public:
  VectorMotionSyntax(SyntaxCollection& sc)
    : BaseType(sc, "VM", { BOL, MID_LINE }, PLANES_STATE)
  {}

  virtual void initializeInstruction(InitParams& ip) override {
    iRule = startToken.rule() >> -(ip.terms.PLANES.rule()[
      field_fill<std::string>(&IType::planes)
    ]);
  }
  //const Syntax& SYNTAX{ "VM", AxiiArg('axes') };
};

template <typename P>
class VectorSequenceEndSyntax : public SyntaxSpec<VectorSequenceEnd, P> {
public:
  VectorSequenceEndSyntax(SyntaxCollection& sc)
    : BaseType(sc, "VE", { BOL, MID_LINE }, INITIAL)
  {}

  virtual void initializeInstruction(InitParams& ip) override {
    veArg = '?';

    iRule = startToken.rule() >> -(veArg[
      //bind(
      //  [](InstructionWrapper<IType>& result) {
      //    result->arg = true;
      //  },
      //  _val
      //)
      field_fill_const(&IType::arg, true)
    ]);
  }

  RootRuleType veArg;
  //  const Syntax& SYNTAX{ "VE", QueryArg() };
};

template <typename P>
class WWSyntax : public SyntaxSpec<WW, P> {
public:
  // Not sure what the correct syntax for this is as it's undocumented.
  WWSyntax(SyntaxCollection& sc)
    : BaseType(sc, "WW([ \\t]*=?)", "WW", { BOL, MID_LINE }, INITIAL)
  {}

  virtual void initializeInstruction(InitParams& ip) override {
    iRule = startToken.rule() 
      >> -(
        ip.eg.expression[
          field_fill<Expression>(&IType::unknown1)
        ]
      )
      >> -(
        ',' >> ip.eg.expression[
          field_fill<Expression>(&IType::unknown2)
        ]
      )
      >> -(
        ',' >> ip.eg.expression[
          field_fill<Expression>(&IType::unknown3)
        ]
      );
  }

  //const Syntax& SYNTAX{ "WW", NumberArg('unk1'), CommaNumberArg('unk2'),
  //CommaNumberArg('unk3') };
};

template <typename P>
class ANSyntax : public SyntaxSpec<AN, P> {
public:
  // Not sure what the correct syntax for this is as it's undocumented.
  ANSyntax(SyntaxCollection& sc)
    : BaseType(sc, "AN", { BOL, MID_LINE }, INITIAL)
  {}

  virtual void initializeInstruction(InitParams& ip) override {
    iRule = startToken.rule() 
      >> -(
        ip.eg.expression[
          field_fill<Expression>(&IType::unknown1)
        ]
      )
      >> -(
        ',' >> ip.eg.expression[
          field_fill<Expression>(&IType::unknown2)
        ]
      )
      >> -(
        ',' >> ip.eg.expression[
          field_fill<Expression>(&IType::unknown3)
        ]
      );
  }
  //const Syntax& SYNTAX{ "AN", NumberArg('unk1', required = False), CommaNumberArg('unk2', required = False),
  //CommaNumberArg('unk3', required = False) };
};

template <typename P>
class BeginSyntax : public SyntaxSpec<Begin, P> {
public:
  BeginSyntax(SyntaxCollection& sc)
    : BaseType(sc, "BG", { BOL, MID_LINE }, COORD_SYSTEM)
  {}

  virtual void initializeInstruction(InitParams& ip) override {
    iRule = startToken.rule() >> -(ip.terms.COORD.rule()[
      field_fill<std::string>(&IType::axis)
    ]);
  }
  //  const Syntax& SYNTAX{ "BG", AxiiArg('axes') };
};

template <typename P>
class EndSyntax : public SyntaxSpec<End, P> {
public:
  EndSyntax(SyntaxCollection& sc)
    : BaseType(sc, "EN", { BOL, MID_LINE }, INITIAL)
  {}

  virtual void initializeInstruction(InitParams& ip) override {
    iRule = startToken.rule() 
      >> -(
        -(
          ip.eg.expression[
            field_fill<Expression>(&IType::m)
          ]
        )
        >> -(
          ',' >> -(ip.eg.expression[
            field_fill<Expression>(&IType::n)
          ])
        )
        >> -(
          ',' >> -(ip.eg.expression[
            field_fill<Expression>(&IType::r)
          ])
        )
      );
  }
//  const Syntax& SYNTAX{ "EN", BitMaskArg('mask')};
};

template <typename P>
class AfterMoveSyntax : public SyntaxSpec<AfterMove, P> {
public:
  AfterMoveSyntax(SyntaxCollection& sc)
    : BaseType(sc, "AM", { BOL, MID_LINE }, COORD_SYSTEM)
  {}

  virtual void initializeInstruction(InitParams& ip) override {
    iRule = startToken.rule() >> -(ip.terms.COORD.rule()[
      field_fill<std::string>(&IType::axis)
    ]);
  }
//  const Syntax& SYNTAX{ "AM", AxiiArg('axes')};
};

template <typename P>
class AssignVariableSyntax : public SyntaxSpec<AssignVariable, P, std::string> {
public:

  AssignVariableSyntax(SyntaxCollection& sc)
    : BaseType(sc, IDENTIFIER_REGEX + "[ \\t]*=", "assign", { BOL, MID_LINE }, INITIAL)
  {}

  virtual void initializeInstruction(InitParams& ip) override {
    iRule = startToken.rule() [
      bind(
        [](InstructionWrapper<IType>& result, const std::string& value) {
          // Remove the "[ \\t]*=" suffix. End must have at least '='.
          for (auto end = value.end() - 1; end != value.begin();) {
            --end;
            switch (*end) {
              case ' ': case '\t': continue;
              default:
                result->varname = std::string(value.begin(), end + 1);
                return;
            }
          }
          result->varname = value;
        },
        _val,
        _1
      )
    ] >> -(ip.eg.expression[
      field_fill<Expression>(&IType::rhs)
    ]);
  }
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

template <typename PW>
struct TestProg1 {

  TestProg1(PW& parserWrapper, ExpressionGrammar<PW>& eg, ExpressionTokens& exprTokens) {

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

template <typename PW>
struct TestProg2 {

  TestProg2(PW& pw, ExpressionGrammar<PW>& eg, ExpressionTokens& exprTokens) : sharedTerms(pw) {

    Syntax<PW>::ProgramInitParams params{ {pw, eg, exprTokens, sharedTerms}, qliProg, nullptr};

    //remComment.initialize(params);
    //circle.initialize(params);

    //combo = remComment.commandRule | circle.commandRule;

    sc.initializeAll(params);
    typename PW::RootRuleType& combo = *(params.previousRule);

    params.initParams.parserWrapper.root =
      -(combo >> *(sharedTerms.SEMI.rule() >> combo)) >> -sharedTerms.SEMI.rule();
  }

  LexerState startState() {
    return BOL;
  }

  QliProgram qliProg;
  SharedTerms<PW> sharedTerms;
  typename Syntax<PW>::SyntaxCollection sc;
#define ADD_SYNTAX(C) C<PW> i ## C{ sc }
  ADD_SYNTAX(RemCommentSyntax);
  ADD_SYNTAX(QuoteCommentSyntax);
  ADD_SYNTAX(CircleSyntax);
  ADD_SYNTAX(VectorPositionSyntax);
  ADD_SYNTAX(NeedleOnSyntax);
  ADD_SYNTAX(NeedleOffSyntax);
  ADD_SYNTAX(NoOperationSyntax);
  ADD_SYNTAX(LabelSyntax);
  ADD_SYNTAX(ClearSequenceSyntax);
  ADD_SYNTAX(VectorMotionSyntax);
  ADD_SYNTAX(VectorSequenceEndSyntax);
  ADD_SYNTAX(WWSyntax);
  ADD_SYNTAX(ANSyntax);
  ADD_SYNTAX(BeginSyntax);
  ADD_SYNTAX(EndSyntax);
  ADD_SYNTAX(AfterMoveSyntax);
  ADD_SYNTAX(AssignVariableSyntax);
#undef ADD_SYNTAX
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
    : expr_tokens(&(wrapper.lexer)), calc(expr_tokens), testProg(wrapper, calc, expr_tokens)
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
