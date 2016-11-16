#if !defined(__QLI_TOOL_QLI_TOOL_INTERFACE_H__)
#define __QLI_TOOL_QLI_TOOL_INTERFACE_H__

#include "at_factory.h"

namespace qlit {
//
class ToolInterface {
 public:
  virtual int run() = 0;

  typedef at::Creator2P< ToolInterface, std::string, int, const char **> CreateParams;
};

}


#endif  // __QLI_TOOL_QLI_TOOL_INTERFACE_H__