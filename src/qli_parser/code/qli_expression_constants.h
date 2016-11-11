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

#define DECLARE_STATE(name) extern const LexerState& name;

// White space state state.
DECLARE_STATE(WS)
// After having matched a comment type.
DECLARE_STATE(COMMENT)
// Beginning of line state.
DECLARE_STATE(BOL)
// Beginning of a command not at BOL.
DECLARE_STATE(MID_LINE)
// The "default" initial state;
DECLARE_STATE(INITIAL)
// Coordinate system. Usually after a CS BG or AM command.
DECLARE_STATE(COORD_SYSTEM)
// Selector for planes. Usually after a VM command.
DECLARE_STATE(PLANES_STATE)

#undef DECLARE_STATE

} } // namespace qli namespace parser

#endif  // __QLI_QLI_EXPRESSION_CONSTANTS_H__