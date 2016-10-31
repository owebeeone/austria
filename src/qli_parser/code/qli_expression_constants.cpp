
#include "qli_expression_constants.h"


namespace qli { namespace parser {

// Expression parser constants;
const std::string& IDENTIFIER_REGEX = *new std::string("(@?[a-zA-Z_][a-zA-Z0-9_]*)");
const std::string& CONSTANTS_REGEX = *new std::string("([0-9]*\\.?[0-9]+)|([0-9]+\\.?[0-9]*)");
const std::string& SPACE_REGEX = *new std::string("[ \\t\\n\\r]+");

// States.
const std::string& WS = *new std::string("WS");
const std::string& BOL = *new std::string("BOL");
const std::string& INITIAL = *new std::string("INITIAL");

} } // namespace qli namespace parser