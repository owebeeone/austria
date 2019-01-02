

#if !defined(__QLI_QLI_PARSER_DEF_H__)
#define __QLI_QLI_PARSER_DEF_H__


#include "qli_model.h"
#include "qli_expression_constants.h"
#include "qli_expression_parser.h"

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
namespace qi = boost::spirit::qi;
namespace phoenix = boost::phoenix;

using boost::spirit::_1;
using boost::spirit::_2;
using boost::spirit::_3;
using boost::spirit::_4;
using boost::spirit::_val;
using boost::spirit::qi::on_error;
using boost::spirit::qi::retry;
using boost::phoenix::val;

// Wraps a qli instruction for passing within the parser.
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

// A generic post construction initializer.
template <typename P>
struct Initializable {
  virtual ~Initializable() {}

  virtual void initialize(P& p) = 0;
};

// Collector for initializeables.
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

// Defines a token that can be have multiple start states.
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

  // The rule that encapsulates the given start states.
  RuleType& rule() const {
    return tokenRules.back()->rule;
  }

  // Initialize this TokenState.
  virtual void initialize(P& wrapper) override {
    for (auto tokenRule : tokenRules) {
      // Note: MSVC has trouble without first taking a reference.
      auto&& lexer_state = wrapper.lexer.self(tokenRule->startState.state(), endState.state());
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

// Terminals that are used by multiple instructions.
template <typename P>
struct SharedTerms {
  typedef typename P::RootRuleType RootRuleType;

  SharedTerms(P& pw) {
    tsc.initializeAll(pw);
  }

  InitializableCollection<P> tsc;

  // MATCH_ALL starts at the COMMENT state only.
  TokenStates<P, std::string> MATCH_ALL{ tsc, "[^\n]*", { COMMENT }, INITIAL };

  // Semicolon terminates a command. This should match all states but we can't
  // use "*" here because "*" only recognizes previously declared states and
  // some of those are yet to be used.
  TokenStates<P> SEMI{ tsc,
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

// Base class for syntax definitions. Exposes the initializer parameter classes.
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
    std::shared_ptr<QliProgramBuilder>& program;
    RootRuleType* previousRule;
  };
};

// Base class for syntax definitions.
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

  // Creates a regex that ignores case.
  static std::string nameToRegex(const std::string& name) {
    return std::string("(?i:") + name + ")";
  }

  InitializableCollection<P> tsc;
  TokenStates<P, Attribute> startToken;
  const std::string name;
  RootRuleType commandRule;
};

template <typename I, typename P, typename Attribute = boost::spirit::unused_type>
class SyntaxSpec : public Syntax<P, Attribute> {
public:
  using IType = I;  // Instruction type.
  using BaseType = SyntaxSpec<I, P, Attribute>;
  using Iterator = typename BaseType::Iterator;
  using skipper_type = typename BaseType::skipper_type;

  using RuleValueType = InstructionWrapper<IType>;
  using RuleType = qi::rule<Iterator, RuleValueType(), skipper_type>;
  using SyntaxCollection = typename BaseType::SyntaxCollection;
  using InitParams = typename BaseType::InitParams;
  using ProgramInitParams = typename BaseType::ProgramInitParams;
  using IRuleType = qi::rule<Iterator, RuleValueType(), skipper_type>;

  SyntaxSpec(
      SyntaxCollection& sc,
      const std::string& name,
      const std::vector<LexerState>& startStates,
      const LexerState endState = INITIAL)
    : Syntax<P, Attribute>( sc, BaseType::nameToRegex(name), name, startStates, endState)
  {}

  SyntaxSpec(
      SyntaxCollection& sc,
      const std::string& prefix_regex, 
      const std::string& name,
      const std::vector<LexerState>& startStates,
      const LexerState endState = INITIAL)
    : Syntax<P, Attribute>(sc, prefix_regex, name, startStates, endState)
  {}

  SyntaxSpec(const SyntaxSpec&) = delete;
  SyntaxSpec& operator=(const SyntaxSpec&) = delete;

  virtual void initializeInstruction(InitParams& ip) = 0;

  // Only used by WorkAroundMsvcOptimizerBug.
  virtual SyntaxSpec* from() {
    return this;
  }

  // Optimized (release) builds using MSVC Compiler Version 19.00.24215.1
  // fail because the val() parameter results in providing a corrupted
  // value to the calling lambda. This struct seems to work around
  // the problem optimizations.
  struct WorkAroundMsvcOptimizerBug {
    WorkAroundMsvcOptimizerBug(SyntaxSpec* phis) : phis(phis) {}
    
#if 1 // Make 0 to show bug.
    struct Pointer {
      Pointer(SyntaxSpec* phis) : phis(phis->from()) {}
      Pointer(const Pointer& other)
        : phis(other.phis ? other.phis->from() : nullptr) {}
      virtual Pointer& operator=(const Pointer& other) {
        phis = other.phis ? other.phis->from() : nullptr;
        return *this;
      }
      virtual ~Pointer() {}

      virtual SyntaxSpec* operator->() const {
        return phis;
      }
      SyntaxSpec* phis{ nullptr };
    };
#else
    typedef SyntaxSpec* Pointer;
#endif
    virtual Pointer get() const {
      return phis;
    }
  private:
    Pointer phis;
  };


  virtual void initialize(ProgramInitParams& pip) override {
    this->tsc.initializeAll(pip.initParams.parserWrapper);
    initializeInstruction(pip.initParams);

    // This rule extracts the instruction and adds it to the program.
    program = &(pip.program);

    auto ruleDef = iRule [
        builder_adder_func(val(WorkAroundMsvcOptimizerBug(this)), _1)
      ];

    // Cascade the rules together.
    if (pip.previousRule == nullptr) {
      this->commandRule = ruleDef;
    } else {
      this->commandRule = ruleDef | (*pip.previousRule);
    }
    pip.previousRule = &(this->commandRule);
  }

  // Helper method for creating lambdas for filling in fields.
  template <typename S, typename R>
  inline auto field_lambda(R IType::* memberPtr) {
    return [memberPtr](InstructionWrapper<IType>& result, const S& value) {
      result->*memberPtr = value;
    };
  }

  // Create a phoenix lambda for filling in field with _1.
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

  struct builder_adder {
    void operator()(const WorkAroundMsvcOptimizerBug& waob, RuleValueType& value) const {
      // std::cout << "name=" << waob.phis->name << " program=" << waob.phis->program << std::endl;
      // std::cout << "name=" << waob.phis->name << " this=" << waob.phis.phis << std::endl;
      (*(waob.get()->program))->add(value.instructionPtr);
    }
  };

  std::shared_ptr<QliProgramBuilder>* program;
  boost::phoenix::function<builder_adder> builder_adder_func;
  IRuleType iRule;
};

template <typename P>
class RemCommentSyntax : public SyntaxSpec<RemComment, P> {
public:
  using BaseType = SyntaxSpec<RemComment, P>;
  using SyntaxCollection = typename BaseType::SyntaxCollection;
  using InitParams = typename BaseType::InitParams;
  using IType = typename BaseType::IType;

  RemCommentSyntax(SyntaxCollection& sc)
    : BaseType(sc, "REM", { BOL }, COMMENT)
  {}

  virtual void initializeInstruction(InitParams& ip) override {
    this->iRule = this->startToken.rule() >> -(ip.terms.MATCH_ALL.rule() [
      this->template field_fill<std::string>(&IType::comment)
    ]);
  }

};

template <typename P>
class CircleSyntax : public SyntaxSpec<Circle, P> {
public:
  using BaseType = SyntaxSpec<Circle, P>;
  using InitParams = typename BaseType::InitParams;
  using IType = typename BaseType::IType;
  using SyntaxCollection = typename BaseType::SyntaxCollection;

  CircleSyntax(SyntaxCollection& sc)
    : BaseType(sc, "CR", { BOL, MID_LINE }, INITIAL)
  {}

  virtual void initializeInstruction(InitParams& ip) override {
    this->iRule = this->startToken.rule() 
      >> ip.eg.expression[
        this->template field_fill<Expression>(&IType::radius)
      ]
      >> ',' >> ip.eg.expression[
        this->template field_fill<Expression>(&IType::start_angle)
      ]
      >> ',' >> ip.eg.expression[
        this->template field_fill<Expression>(&IType::angle_range)
      ] 
      >> -(
        '<' >> ip.eg.expression[
          this->template field_fill<Expression>(&IType::start_speed)
        ]
      )
      >> -(
        '>' >> ip.eg.expression[
          this->template field_fill<Expression>(&IType::o)
        ]
      );
  }

};

template <typename P>
class VectorPositionSyntax : public SyntaxSpec<VectorPosition, P> {
public:
  using BaseType = SyntaxSpec<VectorPosition, P>;
  using InitParams = typename BaseType::InitParams;
  using IType = typename BaseType::IType;
  using SyntaxCollection = typename BaseType::SyntaxCollection;

  VectorPositionSyntax(SyntaxCollection& sc)
    : BaseType(sc, "VP", { BOL, MID_LINE }, INITIAL)
  {}

  virtual void initializeInstruction(InitParams& ip) override {
    this->iRule = this->startToken.rule() 
      >> ip.eg.expression[
        this->template field_fill<Expression>(&IType::d1)
      ]
      >> ',' >> ip.eg.expression[
        this->template field_fill<Expression>(&IType::d2)
      ]
      >> -(
        '<' >> ip.eg.expression[
          this->template field_fill<Expression>(&IType::start_speed)
        ]
      )
      >> -(
        '>' >> ip.eg.expression[
          this->template field_fill<Expression>(&IType::o)
        ]
      );
  }
};

template <typename P>
class QuoteCommentSyntax : public SyntaxSpec<QuoteComment, P> {
public:
  using BaseType = SyntaxSpec<QuoteComment, P>;
  using InitParams = typename BaseType::InitParams;
  using IType = typename BaseType::IType;
  using SyntaxCollection = typename BaseType::SyntaxCollection;

  QuoteCommentSyntax(SyntaxCollection& sc)
    : BaseType(sc, "['\\\"]", "quote_comment", { BOL, MID_LINE }, COMMENT)
  {}

  virtual void initializeInstruction(InitParams& ip) override {
    this->iRule = this->startToken.rule() >> -(ip.terms.MATCH_ALL.rule()[
      this->template field_fill<std::string>(&IType::comment)
    ]);
  }
};

template <typename P>
class NeedleOnSyntax : public SyntaxSpec<NeedleOn, P> {
public:
  using BaseType = SyntaxSpec<NeedleOn, P>;
  using InitParams = typename BaseType::InitParams;
  using IType = typename BaseType::IType;
  using SyntaxCollection = typename BaseType::SyntaxCollection;

  NeedleOnSyntax(SyntaxCollection& sc)
    : BaseType(sc, "NO[ \\t]+NEEDLE[ \\t]+ON", "needle_on", { BOL, MID_LINE }, COMMENT)
  {}

  virtual void initializeInstruction(InitParams& ip) override {
    this->iRule = this->startToken.rule() >> -(ip.terms.MATCH_ALL.rule()[
      this->template field_fill<std::string>(&IType::comment)
    ]);
  }
};

template <typename P>
class NeedleOffSyntax : public SyntaxSpec<NeedleOff, P> {
public:
  using BaseType = SyntaxSpec<NeedleOff, P>;
  using InitParams = typename BaseType::InitParams;
  using IType = typename BaseType::IType;
  using SyntaxCollection = typename BaseType::SyntaxCollection;

  NeedleOffSyntax(SyntaxCollection& sc)
    : BaseType(sc, "NO[ \\t]+NEEDLE[ \\t]+OFF", "needle_off", { BOL, MID_LINE }, COMMENT)
  {}

  virtual void initializeInstruction(InitParams& ip) override {
    this->iRule = this->startToken.rule() >> -(ip.terms.MATCH_ALL.rule()[
      this->template field_fill<std::string>(&IType::comment)
    ]);
  }
};

template <typename P>
class NoOperationSyntax : public SyntaxSpec<NoOperation, P> {
public:
  using BaseType = SyntaxSpec<NoOperation, P>;
  using InitParams = typename BaseType::InitParams;
  using IType = typename BaseType::IType;
  using SyntaxCollection = typename BaseType::SyntaxCollection;

  NoOperationSyntax(SyntaxCollection& sc)
    : BaseType(sc, "NO", { BOL, MID_LINE }, COMMENT)
  {}

  virtual void initializeInstruction(InitParams& ip) override {
    this->iRule = this->startToken.rule() >> -(ip.terms.MATCH_ALL.rule()[
      this->template field_fill<std::string>(&IType::comment)
    ]);
  }
};

template <typename P>
class LabelSyntax : public SyntaxSpec<Label, P> {
public:
  using BaseType = SyntaxSpec<Label, P>;
  using InitParams = typename BaseType::InitParams;
  using IType = typename BaseType::IType;
  using SyntaxCollection = typename BaseType::SyntaxCollection;

  LabelSyntax(SyntaxCollection& sc)
    : BaseType(sc, "#", "label", { BOL }, INITIAL)
  {}

  virtual void initializeInstruction(InitParams& ip) override {
    this->iRule = this->startToken.rule() >> ip.exprTokens.identifier [
      this->template field_fill<std::string>(&IType::labelId)
    ];
  }
};

template <typename P>
class ClearSequenceSyntax : public SyntaxSpec<ClearSequence, P> {
public:
  using BaseType = SyntaxSpec<ClearSequence, P>;
  using InitParams = typename BaseType::InitParams;
  using IType = typename BaseType::IType; 
  using SyntaxCollection = typename BaseType::SyntaxCollection;

  ClearSequenceSyntax(SyntaxCollection& sc)
    : BaseType(sc, "CS", { BOL, MID_LINE }, COORD_SYSTEM)
  {}

  virtual void initializeInstruction(InitParams& ip) override {
    this->iRule = this->startToken.rule() >> -(ip.terms.COORD.rule()[
      this->template field_fill<std::string>(&IType::axis)
    ]);
  }
};

template <typename P>
class VectorMotionSyntax : public SyntaxSpec<VectorMotion, P> {
public:
  using BaseType = SyntaxSpec<VectorMotion, P>;
  using InitParams = typename BaseType::InitParams;
  using IType = typename BaseType::IType; 
  using SyntaxCollection = typename BaseType::SyntaxCollection;

  VectorMotionSyntax(SyntaxCollection& sc)
    : BaseType(sc, "VM", { BOL, MID_LINE }, PLANES_STATE)
  {}

  virtual void initializeInstruction(InitParams& ip) override {
    this->iRule = this->startToken.rule() >> -(ip.terms.PLANES.rule()[
      this->template field_fill<std::string>(&IType::planes)
    ]);
  }
};

template <typename P>
class VectorSequenceEndSyntax : public SyntaxSpec<VectorSequenceEnd, P> {
public:
  using BaseType = SyntaxSpec<VectorSequenceEnd, P>;
  using InitParams = typename BaseType::InitParams;
  using IType = typename BaseType::IType; 
  using SyntaxCollection = typename BaseType::SyntaxCollection;
  using RootRuleType = typename BaseType::RootRuleType;

  VectorSequenceEndSyntax(SyntaxCollection& sc)
    : BaseType(sc, "VE", { BOL, MID_LINE }, INITIAL)
  {}

  virtual void initializeInstruction(InitParams& ip) override {
    veArg = '?';

    this->iRule = this->startToken.rule() >> -(veArg[
      this->template field_fill_const(&IType::arg, true)
    ]);
  }

  RootRuleType veArg;
};

template <typename P>
class WWSyntax : public SyntaxSpec<WW, P> {
public:
  using BaseType = SyntaxSpec<WW, P>;
  using InitParams = typename BaseType::InitParams;
  using IType = typename BaseType::IType; 
  using SyntaxCollection = typename BaseType::SyntaxCollection;

  // Not sure what the correct syntax for this is as it's undocumented.
  WWSyntax(SyntaxCollection& sc)
    : BaseType(sc, "WW([ \\t]*=?)", "WW", { BOL, MID_LINE }, INITIAL)
  {}

  virtual void initializeInstruction(InitParams& ip) override {
    this->iRule = this->startToken.rule() 
      >> -(
        ip.eg.expression[
          this->template field_fill<Expression>(&IType::unknown1)
        ]
      )
      >> -(
        ',' >> ip.eg.expression[
          this->template field_fill<Expression>(&IType::unknown2)
        ]
      )
      >> -(
        ',' >> ip.eg.expression[
          this->template field_fill<Expression>(&IType::unknown3)
        ]
      );
  }
};

template <typename P>
class ANSyntax : public SyntaxSpec<AN, P> {
public:
  using BaseType = SyntaxSpec<AN, P>;
  using InitParams = typename BaseType::InitParams;
  using IType = typename BaseType::IType;
  using SyntaxCollection = typename BaseType::SyntaxCollection;

  // Not sure what the correct syntax for this is as it's undocumented.
  ANSyntax(SyntaxCollection& sc)
    : BaseType(sc, "AN", { BOL, MID_LINE }, INITIAL)
  {}

  virtual void initializeInstruction(InitParams& ip) override {
    this->iRule = this->startToken.rule() 
      >> -(
        ip.eg.expression[
          this->template field_fill<Expression>(&IType::unknown1)
        ]
      )
      >> -(
        ',' >> ip.eg.expression[
          this->template field_fill<Expression>(&IType::unknown2)
        ]
      )
      >> -(
        ',' >> ip.eg.expression[
          this->template field_fill<Expression>(&IType::unknown3)
        ]
      );
  }
};

template <typename P>
class BeginSyntax : public SyntaxSpec<Begin, P> {
public:
  using BaseType = SyntaxSpec<Begin, P>;
  using InitParams = typename BaseType::InitParams;
  using IType = typename BaseType::IType;
  using SyntaxCollection = typename BaseType::SyntaxCollection;

  BeginSyntax(SyntaxCollection& sc)
    : BaseType(sc, "BG", { BOL, MID_LINE }, COORD_SYSTEM)
  {}

  virtual void initializeInstruction(InitParams& ip) override {
    this->iRule = this->startToken.rule() >> -(ip.terms.COORD.rule()[
      this->template field_fill<std::string>(&IType::axis)
    ]);
  }
};

template <typename P>
class EndSyntax : public SyntaxSpec<End, P> {
public:
  using BaseType = SyntaxSpec<End, P>;
  using InitParams = typename BaseType::InitParams;
  using IType = typename BaseType::IType;
  using SyntaxCollection = typename BaseType::SyntaxCollection;

  EndSyntax(SyntaxCollection& sc)
    : BaseType(sc, "EN", { BOL, MID_LINE }, INITIAL)
  {}

  virtual void initializeInstruction(InitParams& ip) override {
    this->iRule = this->startToken.rule() 
      >> -(
        -(
          ip.eg.expression[
            this->template field_fill<Expression>(&IType::m)
          ]
        )
        >> -(
          ',' >> -(ip.eg.expression[
            this->template field_fill<Expression>(&IType::n)
          ])
        )
        >> -(
          ',' >> -(ip.eg.expression[
            this->template field_fill<Expression>(&IType::r)
          ])
        )
      );
  }
};

template <typename P>
class AfterMoveSyntax : public SyntaxSpec<AfterMove, P> {
public:
  using BaseType = SyntaxSpec<AfterMove, P>;
  using InitParams = typename BaseType::InitParams;
  using IType = typename BaseType::IType;
  using SyntaxCollection = typename BaseType::SyntaxCollection;

  AfterMoveSyntax(SyntaxCollection& sc)
    : BaseType(sc, "AM", { BOL, MID_LINE }, COORD_SYSTEM)
  {}

  virtual void initializeInstruction(InitParams& ip) override {
    this->iRule = this->startToken.rule() >> -(ip.terms.COORD.rule()[
      this->template field_fill<std::string>(&IType::axis)
    ]);
  }
};

template <typename P>
class AssignVariableSyntax : public SyntaxSpec<AssignVariable, P, std::string> {
public:
  using BaseType = SyntaxSpec<AssignVariable, P, std::string>;
  using InitParams = typename BaseType::InitParams;
  using IType = typename BaseType::IType;
  using SyntaxCollection = typename BaseType::SyntaxCollection;

  AssignVariableSyntax(SyntaxCollection& sc)
    : BaseType(sc, IDENTIFIER_REGEX + "[ \\t]*=", "assign", { BOL, MID_LINE }, INITIAL)
  {}

  virtual void initializeInstruction(InitParams& ip) override {
    this->iRule = this->startToken.rule() [
      bind(
        [](InstructionWrapper<IType>& result, const std::string& value) {
          // Removes the "[ \\t]*=" suffix. End must have at least '='.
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
      this->template field_fill<Expression>(&IType::rhs)
    ]);
  }
};

template <typename PW>
struct QliParser {

  QliParser(PW& pw, 
    ExpressionGrammar<PW>& eg, 
    ExpressionTokens& exprTokens
  ) : sharedTerms(pw) {

    typename Syntax<PW>::ProgramInitParams params{
      {pw, eg, exprTokens, sharedTerms}, builder, nullptr};

    sc.initializeAll(params);
    typename PW::RootRuleType& combo = *(params.previousRule);

    params.initParams.parserWrapper.root =
      -(combo >> *(sharedTerms.SEMI.rule() >> combo)) >> -sharedTerms.SEMI.rule();
  }

  std::shared_ptr<QliProgramBuilder> builder;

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

// Utility for running the parser.
// Note: Creation of ParserRunner can be costly, create once and use many
// times.
struct ParserRunner {
  // Iterator type used to expose the underlying input stream.
  typedef QliProgramBuilderString::base_iterator_type base_iterator_type;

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

  // Use the lexertl based lexer engine.
  typedef lex::lexertl::lexer<token_type> lexer_type;

  typedef lex::lexer<lexer_type> lexer;

  // Iterator type exposed by the lexer.
  typedef lexer_type::iterator_type iterator_type;

  typedef ParserWrapper<iterator_type, lexer> parser_wrapper;

  // The expression grammar used by rules using expressions.
  typedef ExpressionGrammar<parser_wrapper> ExpressionGrammarType;

  // A wrapper for the parser and lexer used to build rules.
  parser_wrapper wrapper;

  // The tokens used by expressions.
  ExpressionTokens expr_tokens;
  // Rules for expressions.
  ExpressionGrammarType expression_grammar;
  // Rules builder for qli parser.
  QliParser<parser_wrapper> qli_parser;
  // QLI program builder.
  std::shared_ptr<QliProgramBuilderString> builder;

  // Maximum number of errors in a single file before parse() gives up.
  int max_errors{ 5 };

  ParserRunner()
    : expr_tokens(&(wrapper.lexer)), 
      expression_grammar(expr_tokens), 
      qli_parser(wrapper, expression_grammar, expr_tokens)
  {
    wrapper.init();
  }

  // Starts a new QliProgramBuilderString
  void startFile(const std::string& filename) {
    builder.reset(new QliProgramBuilderString(filename));
    qli_parser.builder = builder;
  }

  // Clear the builder. Forces the next call to be startFile().
  void clearBuilder() {
    std::shared_ptr<QliProgramBuilderString> tmp;
    builder.swap(tmp);
    qli_parser.builder = builder;
  }

  // Parses one line of QLI program.
  // The str parameter must contain the entire line and
  // this must be called for each successive line.
  bool parse_next_line(const std::string& str)
  {
    builder->start_next_line(str);

    iterator_type iter = wrapper.lexer.begin(
      builder->current_position, builder->end, WS.state());
    iterator_type end = wrapper.lexer.end();
    ++iter; // Clean initial white space.
    builder->set_last_position();
    iter.set_state(iter.map_state(BOL.state()));

    // Parsing is done based on the the token stream, not the character 
    // stream read from the input.
    bool r = qi::phrase_parse(
      iter, 
      end, 
      *wrapper.grammar, 
      qi::in_state(WS.state())[wrapper.lexer.self]);

    bool ok = (r && iter == end);

    if (!ok) {
      builder->add_syntax_error();
    }
    return ok;
  }

  // Parse a qli file.
  std::shared_ptr<QliProgram>& parse(
    std::istream& infile, const std::string& filename, std::ostream& err_out) {
    startFile(filename);

    int next_error = 0;
    std::string line;
    while (std::getline(infile, line))
    {
      if (!parse_next_line(line)) {
        if (builder->qliProg->errors.size() > max_errors) {
          builder->add_too_many_errors();
        }

        while (next_error < builder->qliProg->errors.size()) {
          builder->qliProg->print_error(next_error, err_out);
          ++next_error;
        }

        if (builder->qliProg->errors.size() > max_errors) {
          return builder->qliProg;
        }
      }
    }

    return builder->qliProg;
  }
};


} } // namespace qli namespace parser

#endif //!defined(__QLI_QLI_PARSER_DEF_H__)
