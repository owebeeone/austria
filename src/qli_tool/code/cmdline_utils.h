

#if !defined(__QLI_TOOL_CMDLINE_UTILS_H__)
#define __QLI_TOOL_CMDLINE_UTILS_H__

#include <string>

namespace qlit {


void error_exit(const std::string& msg1, const std::string& msg2);


void warning(const std::string& msg1, const std::string& msg2);


}  // namespace qlit

#endif  // __QLI_TOOL_CMDLINE_UTILS_H__