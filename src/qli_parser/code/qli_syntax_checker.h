

#if !defined(__QLI_QLI_SYNTAX_CHECKER_H__)
#define __QLI_QLI_SYNTAX_CHECKER_H__

#include "qli_files_processor.h"

#include <fstream>
#include <istream>
#include <iostream>

namespace qli {

// Syntax checker for QLI files.
class SyntaxChecker : public ProcessorResourceFactory {
 public:
  virtual std::shared_ptr<ProcessorResource> newProcessorResource(
    const std::string& filename) override;

  int processCount{ 0 };
  int errorCount{ 0 };
};

class StlProcessorResource : public ProcessorResource {
 public:
  StlProcessorResource(const std::string& filename, SyntaxChecker* syntaxChecker)
    : syntaxChecker(syntaxChecker), filename_(filename) {}

  virtual const std::string& filename() override {
    return filename_;
  }

  virtual std::istream& inputStream() override {
    return inputStream_;
  }

  virtual std::ostream& errorOutStream() override {
    return std::cerr;
  }

  virtual void parseResult(const std::shared_ptr<QliProgram>& result) override {
    if (result->has_errors()) {
      ++syntaxChecker->errorCount;
    }
  }

  SyntaxChecker* syntaxChecker;
  const std::string filename_;
  std::ifstream inputStream_{ filename_ };
};


inline std::shared_ptr<ProcessorResource> SyntaxChecker::newProcessorResource(
  const std::string& filename) {
  ++ processCount;
  return std::shared_ptr<ProcessorResource>(
    new StlProcessorResource(filename, this));
}


}  // namespace qli


#endif  // __QLI_QLI_SYNTAX_CHECKER_H__