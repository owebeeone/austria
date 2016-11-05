#if !defined(__QLI_QLI_EXPRESSION_CONSTANTS_H__)
#define __QLI_QLI_EXPRESSION_CONSTANTS_H__

#include <string>

namespace qli { namespace parser {
// Expression parser constants;
extern const std::string& IDENTIFIER_REGEX;
extern const std::string& CONSTANTS_REGEX;
extern const std::string& SPACE_REGEX;

struct LexerStateValue {
  LexerStateValue(const char* state) : state(state) {}
  const char* state;
};

struct LexerState {
  LexerState(const LexerStateValue& value) : value(value) {}
  const char* state() const {
    return value.state;
  }
  const LexerStateValue& value;
};

// White space state state.
extern const LexerState& WS;
// After having matched a comment type.
extern const LexerState& COMMENT;
// Beginning of line state.
extern const LexerState& BOL;
// Beginning of a command not at BOL.
extern const LexerState& MID_LINE;
// The "default" initial state;
extern const LexerState& INITIAL;

} } // namespace qli namespace parser

#endif  // __QLI_QLI_EXPRESSION_CONSTANTS_H__