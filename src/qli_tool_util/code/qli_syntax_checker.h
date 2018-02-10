

#if !defined(__QLI_QLI_SYNTAX_CHECKER_H__)
#define __QLI_QLI_SYNTAX_CHECKER_H__

#include "qli_files_processor.h"

#include <fstream>
#include <istream>
#include <iostream>

//
// The qli::SyntaxChecker class provides a simple error reporter. The
// code below shows how to syntax check a directory containing QLI files.
//
//int main() {
//
//
//  std::shared_ptr<qli::SyntaxChecker<>> sc{
//    new qli::SyntaxChecker<>() };
//
//  std::shared_ptr<qli::FileCollector> files = qli::createFileCollector(
//    argValues.qliMatchPattern);
//
//  for (auto& value : argValues.foldersOrFilesToCheck) {
//    files->addFileSpec(value);
//  }
//
//  std::shared_ptr<qli::FilesProcessor> processor =
//  qli::createFilesProcessor(files, nullptr, nullptr, sc);
//
//  processor->processAllFiles();
//
//  std::cerr << "count = " << sc->processCount << "\n";
//  std::cerr << "errors = " << sc->errorCount << "\n";
//  std::cerr << "open errors = " << sc->openErrorCount << "\n";
//
//
//  return 0;
//}

namespace qli {

class SyntaxCheckerBase : public ProcessorResourceFactory {
public:

  int processCount{ 0 };
  int errorCount{ 0 };
  int openErrorCount{ 0 };
};

// Syntax checker for QLI files.
template <typename B = SyntaxCheckerBase>
class SyntaxChecker : public B {
 public:
  virtual std::shared_ptr<ProcessorResource> newProcessorResource(
    const std::string& filename) override;
};

template <typename B = SyntaxCheckerBase>
class StlProcessorResource : public ProcessorResource {
 public:
  StlProcessorResource(const std::string& filename, B* syntaxChecker)
    : syntaxChecker(syntaxChecker), filename_(filename) {
    ++syntaxChecker->processCount;
    if (inputStream_.fail()) {
      ++syntaxChecker->openErrorCount;
      errorOutStream() << "failed to open \"" << filename << "\": " << strerror(errno) << "\n";
    }
  }

  const std::string& filename() override {
    return filename_;
  }

  std::istream& inputStream() override {
    return inputStream_;
  }

  std::ostream& errorOutStream() override {
    return std::cerr;
  }

  std::ostream& logOutStream() override {
    return std::cerr;
  }

  void parseResult(const std::shared_ptr<ParseResult>& result) override {
    inputStream_.close();
    if (result->has_errors()) {
      ++syntaxChecker->errorCount;
    }
  }

  B* syntaxChecker;
  const std::string filename_;
  std::ifstream inputStream_{ filename_ };
};


template <typename B>
inline std::shared_ptr<ProcessorResource> SyntaxChecker<B>::newProcessorResource(
  const std::string& filename) {
  return std::shared_ptr<ProcessorResource>(
    new StlProcessorResource<B>(filename, this));
}


}  // namespace qli


#endif  // __QLI_QLI_SYNTAX_CHECKER_H__