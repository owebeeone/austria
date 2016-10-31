#if !defined(__QLI_QLI_EXPRESSION_CONSTANTS_H__)
#define __QLI_QLI_EXPRESSION_CONSTANTS_H__

#include <string>

namespace qli { namespace parser {
// Expression parser constants;
extern const std::string& IDENTIFIER_REGEX;
extern const std::string& CONSTANTS_REGEX;
extern const std::string& SPACE_REGEX;

// White space state state.
extern const std::string& WS;
// Beginning of line state.
extern const std::string& BOL;
// The "default" initial state;
extern const std::string& INITIAL;

} } // namespace qli namespace parser

#endif  // __QLI_QLI_EXPRESSION_CONSTANTS_H__