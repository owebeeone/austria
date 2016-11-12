
#if !defined(__QLI_QLI_DIAGNOSTIC_H__)
#define __QLI_QLI_DIAGNOSTIC_H__

#include <string>

namespace qli {

enum class QliErrorId {
  SYNTAX_ERROR = 230,
  TOO_MANY_ERRORS,
  FUNC_NOT_FOUND
};

struct QliError {
  QliErrorId error_id;
  const char* error_level;
  const char* description;

  QliError (const QliError&) = delete;
  QliError operator=(const QliError&) = delete;

  static const QliError SYNTAX_ERROR;
  static const QliError TOO_MANY_ERRORS;
  static const QliError FUNC_NOT_FOUND;
};

// Describes source location. Start and end position may be
// off by a token.
struct SourceLocation {
  int line_number{ -1 };
  int start_position{ -1 };
  int end_position{ -1 };
};

// Diagnostic details.
struct Diagnostic {
  SourceLocation source_location;
  const QliError& error_id;
  std::string detail;
};

} // namespace qli

#endif // __QLI_QLI_DIAGNOSTIC_H__