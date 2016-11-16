#include "qli_clean_files.h"

#include "qli_tool_interface.h"
#include "cmdline_utils.h"

#include "at_factory.h"

namespace qlit { namespace {

class CleanFilesImpl : public ToolInterface {
 public:
  CleanFilesImpl(int argc, const char** argv) 
    : argc(argc), argv(argv) {}

  virtual int run() override {
    warning("runnung", "");
    return 1;
  }

  int argc;
  const char** argv;
};

AT_MakeFactory2P("clean_files", CleanFilesImpl, ToolInterface, std::string, int, const char**);

} }  // namespace qlit namespace 'anon'