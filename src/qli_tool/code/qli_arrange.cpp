
#include "qli_tool_interface.h"

#include "system_file.h"  // deduper

#include "qli_file_collector.h"

#include "cmdline_utils.h"

#include "at_factory.h"
#include "at_file.h"
#include "cmdoptns.h"

#include <boost/filesystem.hpp>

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

// The output directory where all files are arranged.
ost::CommandOptionArg arrangementDirectoryArg(
  "outdir", "o", "Arrangement directory.",
  true, &command_option_list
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

//class NullBuffer : public std::streambuf
//{
//public:
//  int overflow(int c) { return c; }
//};
//
//NullBuffer null_buffer;
//std::ostream null_stream(&null_buffer);

struct ArgValues {

  void outputVerbose() const {
    if (verbose) {
      std::cout << "Operation information:" << "\n";
      std::cout << "\tarrangement dir = " << arrangementDirectory << "\n";
      std::cout << "\tqli match pattern = " << qliMatchPattern << "\n";
      std::cout << "\tfiles and folders to be checked:\n";
      for (auto& value : foldersOrFilesToCheck) {
        std::cout << "\t\t" << value << "\n";
      }
    }
  }

  bool testOnly{ testOnlyArg.numSet != 0 };
  int verbose{ verboseArg.numSet };
  std::string arrangementDirectory{ arrangementDirectoryArg.LastValue("") };
  std::string qliMatchPattern{ qliMatchPatternArg.LastValue("*.[qQ][lL][iI]") };
  std::vector<std::string> foldersOrFilesToCheck{
    foldersOrFilesToCheckArg.values, 
    foldersOrFilesToCheckArg.values + foldersOrFilesToCheckArg.numValue };
};

class ArrangementFilesProvider : public sfhash::FileProvider {
public:
  ArrangementFilesProvider(const std::shared_ptr<qli::FileCollector>& collector) 
    : collector(collector) {}

  virtual bool hasNext() override {
    return collector->hasNext();
  }

  virtual std::shared_ptr<sfhash::File> next() override {
    return std::shared_ptr<sfhash::File>(
      new sfhash::FileStream(collector->get().StlString()));
  }

  std::shared_ptr<qli::FileCollector> collector;
};



class Arranger {
public:
  Arranger(const ArgValues& argValues) 
    : argValues(argValues) {
    arrangeDir.Clean();
    arrangeDirStr = arrangeDir.StlString();
    arrangeDirStrPrefix = arrangeDirStr + at::FilePath::s_directory_separator;
  }

  std::shared_ptr<sfhash::CollisionDataMem> computeCollisionData(const std::string& arrangeDirStr) {

    std::shared_ptr<qli::FileCollector> files{ 
      qli::createFileCollector(argValues.qliMatchPattern) };

    // We need to scan files in the arrangement directory as well so
    // we don't add files already in there.
    files->addFileSpec(arrangeDirStr);
    for (auto& value : argValues.foldersOrFilesToCheck) {
      files->addFileSpec(value);
    }

    std::shared_ptr<sfhash::CollisionDataMem> collisionData{ new sfhash::CollisionDataMem() };
    std::shared_ptr<ArrangementFilesProvider> fileProvider{ new ArrangementFilesProvider(files) };
    std::shared_ptr<sfhash::FileUtilsStream> fileUtils{ new sfhash::FileUtilsStream() };

    sfhash::Deduper deduper{ fileProvider, collisionData, fileUtils };

    // This can take a long time to run.
    deduper.run();

    return collisionData;
  }

  bool perform() {
    std::shared_ptr<sfhash::CollisionDataMem> collisionData = computeCollisionData(arrangeDirStr);

    std::shared_ptr<sfhash::CollisionDataIter> iter = collisionData->iter();

    while (iter->hasNext()) {
      auto files = iter->next();
      ++countUniqueFiles;
      arrangeFiles(files);
    }

    std::cout << "Arranged files: " << countArranged << "\n";
    std::cout << "Copy errors:    " << copyErrors << "\n";
    std::cout << "Unique files:   " << countUniqueFiles << "\n";
    std::cout << "Duplicates (not in arrangement dir): " << duplicateFiles << "\n";
    return true;
  }

  int countFilesInArrangeDir(const std::set<std::string>& files) const {
    auto it = files.lower_bound(arrangeDirStr);
    int count = 0;
    while (it != files.end()) {
      const std::string& name = *it;
      auto loc = name.find(arrangeDirStrPrefix);
      if (loc != 0) {
        break;
      }
      ++count;
      ++it;
    }

    return count;
  }

  void arrangeFiles(const std::set<std::string>& files) {
    int count = countFilesInArrangeDir(files);
    if (!count) {
      duplicateFiles += files.size() - 1;
      // File is not in arrangement dir.
      arrangeFile(*(files.begin()));
    } else {
      // This has an arranged file.
      duplicateFiles += files.size() - count - 1;
    }
  }

  void arrangeFile(const std::string& file) {
    ++countArranged;

    if (argValues.verbose) {
      if (!mentioned) {
        mentioned = true;
        std::cout << "Arranging:\n";
      }
      std::cout << file << "\n";
    }

    if (!argValues.testOnly) {
      at::FilePath oldFile(file);
      auto dest = arrangeDir / oldFile.Tail();

      // Try hard links. If it doesn't work, make a copy.
      if (!at::BaseFile::HardLink(oldFile, dest)) {
        // Failed to hard link.
        try {
          boost::filesystem::copy_file(
            file, 
            dest.StlString(), 
            boost::filesystem::copy_option::overwrite_if_exists);
        } catch (const boost::filesystem::filesystem_error& ex) {
          std::cerr << "error copying " << file << ":" << ex.what() << "\n";
          copyErrors++;
        }
      }
    }
  }

  const ArgValues& argValues;
  at::FilePath arrangeDir{ argValues.arrangementDirectory };
  std::string arrangeDirStr;
  std::string arrangeDirStrPrefix;
  int countUniqueFiles{ 0 };
  int countArranged{ 0 };
  int duplicateFiles{ 0 };
  int copyErrors{ 0 };
  bool mentioned{ false };
};

class ArrangeFilesImpl : public ToolInterface {
public:
  ArrangeFilesImpl(int argc, const char** argv) 
    : argc(argc), argv(argv) {}

  virtual int run() override {
    // parse the command line options
    std::unique_ptr<ost::CommandOptionParse> args(
      ost::makeCommandOptionParse(
        argc, const_cast<char **>(argv),
        "[ options ]\n\n"
        "\tLocates all files with names matching pattern (usually *.qli) in\n"
        "\tthe given directories, including the arrangement directory and ensures\n"
        "\tonly one instance exists in the arrangement directory.\n"
        "\tThis operation should be idempotent. i.e. running a subsequent time\n"
        "\tshould not add any new files.\n",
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

    return performArrangement(argValues);
  }

  int performArrangement(const ArgValues& argValues) {
    argValues.outputVerbose();

    Arranger arranger(argValues);

    return arranger.perform() ? 0 : 1;
  }

  int argc;
  const char** argv;
};

AT_MakeFactory2P("arrange", ArrangeFilesImpl, ToolInterface, std::string, int, const char**);

} }  // namespace qlit namespace 'anon'