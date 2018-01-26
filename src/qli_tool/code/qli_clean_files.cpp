
#include "qli_clean_files.h"
#include "qli_tool_interface.h"
#include "cmdline_utils.h"

#include "qli_syntax_checker.h"

#include "at_factory.h"
#include "at_file.h"
#include "cmdoptns.h"

#include <memory>
#include <vector>

namespace qlit { namespace {
// Command Line Options

ost::CommandOption* command_option_list = 0;

ost::CommandOptionNoArg helpArg(
  "help", "?", "Print help usage.",
  false, &command_option_list
);

ost::CommandOptionNoArg testOnlyArg(
  "test", "t", "Test only, do not actually perform operations.",
  false, &command_option_list
);

ost::CommandOptionNoArg verboseArg(
  "verbose", "v", "Verbose output.",
  false, &command_option_list
);

// If a file is deemed to need cleaning, this suffix is added.
ost::CommandOptionArg cleanedSuffixArg(
  "cleaned_extension", "s", "Extension to add to cleaned files.",
  false, &command_option_list
);

// Pattern to match QLI files when recursively tracersing files.
ost::CommandOptionArg qliMatchPatternArg(
  "name", "p", "QLI file matching pattern.",
  false, &command_option_list
);

// List of files or directories to check. Folders are recuresively
// loaded. Only files matching qliMatchPattern are selected.
ost::CommandOptionCollect foldersOrFilesToCheckArg(
  nullptr, nullptr, "Files and/or folders to check.",
  false, &command_option_list
);

class NullBuffer : public std::streambuf
{
public:
  int overflow(int c) { return c; }
};

NullBuffer null_buffer;
std::ostream null_stream(&null_buffer);

struct ArgValues {

  void outputVerbose() const {
    if (verbose) {
      std::cout << "Operation information:" << "\n";
      std::cout << "\tsuffix for cleaned files = " << cleanedSuffix << "\n";
      std::cout << "\tqli match pattern = " << qliMatchPattern << "\n";
      std::cout << "\tfiles and folders to be checked:\n";
      for (auto& value : foldersOrFilesToCheck) {
        std::cout << "\t\t" << value << "\n";
      }
    }
  }

  bool testOnly{ testOnlyArg.numSet != 0 };
  int verbose{ verboseArg.numSet };
  std::string cleanedSuffix{ cleanedSuffixArg.LastValue(".qli_cleaned") };
  std::string qliMatchPattern{ qliMatchPatternArg.LastValue("*.[qQ][lL][iI]") };
  std::vector<std::string> foldersOrFilesToCheck{
    foldersOrFilesToCheckArg.values, 
    foldersOrFilesToCheckArg.values + foldersOrFilesToCheckArg.numValue };
};

class CleanFilesCheckerBase : public qli::SyntaxCheckerBase {
 public:
  int renameFileErrors{ 0 };
  const ArgValues* argValuesPtr;
};

class CleanFilesResource : public qli::StlProcessorResource<CleanFilesCheckerBase> {
public:
  typedef qli::StlProcessorResource<CleanFilesCheckerBase> BaseType;
  CleanFilesResource(const std::string& filename, CleanFilesCheckerBase* syntaxChecker) 
    : BaseType(filename, syntaxChecker)
  { }

  virtual void parseResult(const std::shared_ptr<qli::QliProgram>& result) override {
    BaseType::parseResult(result);

    if (result->has_errors()) {
      processErrorResult(result);
    }
  }

  virtual std::ostream& errorOutStream() override {
    if (syntaxChecker->argValuesPtr->verbose) {
      return std::cerr;
    } else {
      return null_stream;
    }
  }

  virtual void processErrorResult(const std::shared_ptr<qli::QliProgram>& result) {
    const ArgValues& argValues = *(syntaxChecker->argValuesPtr);

    at::FilePath newFilename{ filename() + argValues.cleanedSuffix };
    if (argValues.verbose || argValues.testOnly) {
      std::cout << "renaming : " << filename() << " to\n"
                << "\t " << newFilename << "\n";
    }
    if (!argValues.testOnly) {
      if (!at::BaseFile::Rename(filename(), newFilename)) {
        ++syntaxChecker->renameFileErrors;
        auto error = at::BaseFile::GetLastStaticError();
        std::cerr << "Failed rename :" << error->What() 
                  << " : " << newFilename.StlString() << "\n";
      }
    }
  }
};

class CleanFilesChecker : public qli::SyntaxChecker<CleanFilesCheckerBase> {
 public:
   CleanFilesChecker(const ArgValues* argValuesPtr) {
     this->argValuesPtr = argValuesPtr;
   }

   virtual std::shared_ptr<qli::ProcessorResource> newProcessorResource(
     const std::string& filename) override {
     return std::shared_ptr<qli::ProcessorResource>(new CleanFilesResource(filename, this));
   }
};

class CleanFilesImpl : public ToolInterface {
 public:
  CleanFilesImpl(int argc, const char** argv) 
    : argc(argc), argv(argv) {}

  virtual int run() override {
    // parse the command line options
    std::unique_ptr<ost::CommandOptionParse> args(
      ost::makeCommandOptionParse(
        argc, const_cast<char **>(argv),
        "[ options ]\n\n"
        "\tChecks files and recursively scans directories for QLI files.\n"
        "\tFiles are parsed for QLI syntax validity. If they fail, they\n"
        "\twill be renamed, adding a suffix. Hopefully avoiding crashes.\n",
        command_option_list
      )
    );

    // If the user requested help then suppress all the usage error messages.
    if (helpArg.numSet) {
      std::cerr << args->printUsage();
      return 0;
    }

    if (args->argsHaveError()) {
      std::cerr << args->printErrors();
      std::cerr << "Get help by --help\n";
      return 1;
    }


    if (foldersOrFilesToCheckArg.numValue == 0) {
      std::cerr << "no input files\n";
      return 1;
    }

    ArgValues argValues;

    return performFilesClean(argValues);
  }

  int performFilesClean(const ArgValues& argValues) {
    argValues.outputVerbose();
    std::shared_ptr<CleanFilesChecker> sc{ new CleanFilesChecker(&argValues) };

    std::shared_ptr<qli::FileCollector> files = qli::createFileCollector(
      { argValues.qliMatchPattern });

    for (auto& value : argValues.foldersOrFilesToCheck) {
      files->addFileSpec(value);
    }

    std::shared_ptr<qli::FilesProcessor> processor =
      qli::createFilesProcessor(files, nullptr, nullptr, sc);

    processor->processAllFiles();

    std::cerr << "count = " << sc->processCount << "\n";
    std::cerr << "errors = " << sc->errorCount << "\n";
    std::cerr << "open errors = " << sc->openErrorCount << "\n";
    std::cerr << "rename errors = " << sc->renameFileErrors << "\n";

    return 0;
  }


  int argc;
  const char** argv;
};

AT_MakeFactory2P("clean_files", CleanFilesImpl, ToolInterface, std::string, int, const char**);

} }  // namespace qlit namespace 'anon'