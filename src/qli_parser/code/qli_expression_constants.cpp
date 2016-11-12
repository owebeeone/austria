#include "qli_debug_header.h"

#include "qli_expression_constants.h"


namespace qli { namespace parser {

// Expression parser constants;
const std::string& IDENTIFIER_REGEX = *new std::string("([@\\^]?[a-zA-Z_][a-zA-Z0-9_]*)");
const std::string& CONSTANTS_REGEX = *new std::string("([0-9]*\\.?[0-9]+)|([0-9]+\\.?[0-9]*)");

// The Unicode "signature" or BOM sequence is also considered ws \xEF\xBB\xBF
const std::string& SPACE_REGEX = *new std::string("((\\xEF\\xBB\\xBF)|[ \\t\\n\\r])+");

// States.
#define DEFINE_STATE(name) const LexerState& name(*new LexerStateValue(#name));
DEFINE_STATE(WS)
DEFINE_STATE(COMMENT)
DEFINE_STATE(BOL)
DEFINE_STATE(MID_LINE)
DEFINE_STATE(INITIAL)
DEFINE_STATE(COORD_SYSTEM)
DEFINE_STATE(PLANES_STATE)
} } // namespace qli namespace parser