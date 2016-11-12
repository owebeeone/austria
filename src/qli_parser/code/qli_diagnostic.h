
#if !defined(__QLI_QLI_DIAGNOSTIC_H__)
#define __QLI_QLI_DIAGNOSTIC_H__

#include <string>

namespace qli {

enum class QliError {
  SYNTAX_ERROR = 230,
  FUNC_NOT_FOUND
};

struct SourceLocation {
  int line_number{ -1 };
  int start_position{ -1 };
  int end_position{ -1 };
};

struct Diagnostic {
  SourceLocation source_location;
  QliError error_id;
  std::string detail;
};

} // namespace qli

#endif // __QLI_QLI_DIAGNOSTIC_H__