
#include "qli_diagnostic.h"


namespace qli {

static const char level_error[] = "error";

#define DEF_QLI_ERROR(name, level, desc) \
const QliError QliError::name = { QliErrorId::name, level, desc }

DEF_QLI_ERROR(SYNTAX_ERROR, level_error, "Syntax error");
DEF_QLI_ERROR(TOO_MANY_ERRORS, level_error, "Too many errors");
DEF_QLI_ERROR(FUNC_NOT_FOUND, level_error, "Function not found");

}  // namespace qli