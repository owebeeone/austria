#include "cmdline_utils.h"

#include <iostream>

namespace qlit {

void qlit::error_exit(const std::string & msg1, const std::string & msg2)
{
  std::cerr << "qlitool: error: " << msg1;
  if (!msg2.empty())
  {
    std::cerr << ": " << msg2;
  }
  std::cerr << std::endl;
  std::exit(1);
}

void qlit::warning(const std::string & msg1, const std::string & msg2)
{
  std::cerr << "qlitool: warning: " << msg1;
  if (!msg2.empty())
  {
    std::cerr << ": " << msg2;
  }
  std::cerr << std::endl;
}

}  // namespace qlit