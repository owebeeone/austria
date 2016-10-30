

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

extern const MatchingType& MatchAllArg;

struct Syntax {
  Syntax(const std::string& prefix_regex, const MatchingType& matchType)
    : matcher(prefix_regex), 
      matchType(matchType),
      name(name)
  {}
      
  Syntax(const std::string& prefix_regex, const MatchingType& matchType, const std::string& alt_name)
    : matcher(prefix_regex),
      matchType(matchType),
      name(alt_name)
  {}

  Syntax onlyAtBol(bool only_at_bol = true) const {
    Syntax result = *this;
    result.only_at_bol = only_at_bol;
  }

  lex::token_def<std::string> matcher;
  const MatchingType& matchType;
  bool only_at_bol = false;
  const std::string name;
};



class Command {

};

class RemComment : public Command {
public:
  const Syntax& SYNTAX = Syntax{ "REM", MatchAllArg }.onlyAtBol();
};

class QuoteComment : public Command {
public:
  const Syntax& SYNTAX{ "'|\"", MatchAllArg, "quote" };  // A single ' or " to the end of line.
};

class NeedleOn : public Command {
public:
  const Syntax& SYNTAX{ "NO NEEDLE ON", MatchAllArg, "needle_on" };
};

class NeedleOff : public Command {
public:
  const Syntax& SYNTAX{ "NO NEEDLE OFF", MatchAllArg, "needle_off" };
};

class NoOperation : public Command {
public:
  const Syntax& SYNTAX{ "NO", MatchAllArg };
};

class Label : public Command {
public:
  const Syntax& SYNTAX{ '#', LabelArg("label"), "label" };
};

class ClearSequence : public Command {
public:
  const Syntax& SYNTAX{ "CS" };
};

class VectorMotion : public Command {
public:
  const Syntax& SYNTAX{ "VM", AxiiArg('axes') };
};

class Circle : public Command {
public:
  const Syntax& SYNTAX{ "CR", NumberArg('radius'), CommaNumberArg('start_angle'),
  CommaNumberArg('angle_range'), OptionalLtArg('speed'),
  OptionalGtArg('o') };
};

class VectorPosition : public Command {
public:
  const Syntax& SYNTAX{ "VP", NumberArg('d1'), CommaNumberArg('d2'),
  OptionalLtArg('speed'), OptionalGtArg('o') };
};

class WW : public Command {
public:
  const Syntax& SYNTAX{ "WW", NumberArg('unk1'), CommaNumberArg('unk2'),
  CommaNumberArg('unk3') };
};

class AN : public Command {
public:
  const Syntax& SYNTAX{ "AN", NumberArg('unk1', required = False), CommaNumberArg('unk2', required = False),
  CommaNumberArg('unk3', required = False) };
};

class VectorSequenceEnd : public Command {
public:
  const Syntax& SYNTAX{ "VE", QueryArg() };
};

class Begin : public Command {
public:
  const Syntax& SYNTAX{ "BG", AxiiArg('axes') };
};

class End : public Command {
public:
  const Syntax& SYNTAX{ "EN", BitMaskArg('mask')};
};

class AfterMove : public Command {
public:
  const Syntax& SYNTAX{ "AM", AxiiArg('axes')};
};

class AssignVariable : public Command {
public:
  const Syntax& SYNTAX{ "([A-Za-z0-9]+)=", MatchAllArg(), name = 'assign'};
};

class EmptyLine : public Command {
public:
  const Syntax& SYNTAX{ "", name = 'empty'};
};

class UnicodeBom : public Command {
public:
  // Some files contain a UTF8 BOM character which technically is illegal but some unicode
  // conversions incorrectly insert them.Let's eat them and ignore them.
  const Syntax& SYNTAX{ "\xEF\xBB\xBF", name = 'unicode_bom', terminator = '' };
};


template <typename T>
struct CommandImpl : public T {

};

struct LexSpecBase {
  LexSpecBase(const Command& command) : command(command) {}

  const Command& command;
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

} } // namespace qli namespace parser

#endif //!defined(__QLI_QLI_PARSER_DEF_H__)
