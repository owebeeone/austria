
#include "qli_tool_interface.h"

#include "system_file.h"  // deduper

#include "qli_file_collector.h"

#include "cmdline_utils.h"

#include "at_factory.h"
#include "at_file.h"
#include "cmdoptns.h"

#include <boost/filesystem.hpp>

#include <cstdlib>
#include <memory>
#include <regex>
#include <sstream>
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <locale>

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

std::string lowercase(const std::string& str) {
  std::locale loc;
  std::string result;

  for(auto ch : str) {
    result.push_back(std::tolower(ch, loc));
  }
  return result;
}

// Filenames of the form "xxx-99.xxx" - extract the 99.
std::regex& NAME_SCAN = *new std::regex(".*-n([0-9]+)\\..*");

class Arranger {
public:
  Arranger(const ArgValues& argValues) 
    : argValues(argValues) {
    arrangeDir.Clean();
    arrangeDirStr = arrangeDir.StlString();
    arrangeDirStrPrefix = arrangeDirStr + at::FilePath::s_directory_separator;
  }

  void computeCollisionData(const std::string& arrangeDirStr) {

    std::shared_ptr<qli::FileCollector> files{ 
      qli::createFileCollector(argValues.qliMatchPattern) };

    // We need to scan files in the arrangement directory as well so
    // we don't add files already in there.
    files->addFileSpec(arrangeDirStr);
    for (auto& value : argValues.foldersOrFilesToCheck) {
      files->addFileSpec(value);
    }

    collisionData.reset(new sfhash::CollisionDataMem());
    std::shared_ptr<ArrangementFilesProvider> fileProvider{ new ArrangementFilesProvider(files) };
    std::shared_ptr<sfhash::FileUtilsStream> fileUtils{ new sfhash::FileUtilsStream() };

    sfhash::Deduper deduper{ fileProvider, collisionData, fileUtils };

    // This can take a long time to run.
    deduper.run();

  }

  void scanUniqueFilesSets(void (Arranger::*performer)(const std::set<std::string>&)) {
    std::shared_ptr<sfhash::CollisionDataIter> iter = collisionData->iter();

    while (iter->hasNext()) {
      auto files = iter->next();
      (this->*performer)(files);
    }
  }

  // Placing a single copy of each set of identical files into the arrangement
  // directory.
  // First we need to collect all file names in use in the arrangement directory
  // to avoid clobering an existing file. When files are found to collide, we 
  // add an integer suffix to the filename which is incremented. The stating 
  // integer is found by parsing all file names and extracting the suffix for 
  // all existing files.
  // 
  bool perform() {
    computeCollisionData(arrangeDirStr);

    scanUniqueFilesSets(&Arranger::collectUsedNames);
    scanUniqueFilesSets(&Arranger::arrangeFiles);

    std::cout << "Arranged files: " << countArranged << "\n";
    std::cout << "Copy errors:    " << copyErrors << "\n";
    std::cout << "Unique files:   " << countUniqueFiles << "\n";
    std::cout << "Duplicates (not in arrangement dir): " << duplicateFiles << "\n";
    return true;
  }

  // There might be file name collision. This allows for creating new file
  // names for files that collide with existing files.
  void collectUsedNames(const std::set<std::string>& files) {
    ++countUniqueFiles;  // May as well count the unique file names.

    // Scan all files for collisionNumber so that generated names don't collide.
    auto it = files.begin();
    while (it != files.end()) {
      const std::string& fullname = *it;

      at::FilePath path(fullname);
      
      std::string name = path.Tail().StlString();
      std::smatch match;
      if (std::regex_match(name, match, NAME_SCAN)) {
        std::string numberStr = match[1];
        int collisionNumber = std::atoi(numberStr.c_str());
        if (collisionNumber > maxCollisionNumber) {
          maxCollisionNumber = collisionNumber;
        }
      }
      auto loc = fullname.find(arrangeDirStrPrefix);
      if (loc == 0) {
        // Some file systems ignore case so we store all names in lowecase.
        used_names.insert(lowercase(name));
      }
      ++it;
    }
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
      duplicateFiles += files.size() - count;
    }
  }

  // Create a new file name that does not collide with any other
  // name in the arrangement 
  std::string decollide(const at::FilePath& file) {
    at::FilePath namePath = file.Tail();
    std::string name = namePath.StlString();

    if (used_names.find(lowercase(name)) == used_names.end()) {
      used_names.insert(lowercase(name));
      return name;  // Name is not used.
    }

    std::string folder = file.Head().StlString();
    int suffixNumber = getCollisionNumberForFolder(folder);

    std::string extension = namePath.Extension();
    std::string basename = namePath.Root().StlString();
    
    std::ostringstream strout;

    strout << basename << "-n" << suffixNumber << '.' << extension;
    std::string newName = strout.str();

    used_names.insert(lowercase(newName));
    return newName;
  }


  void arrangeFile(const std::string& file) {
    ++countArranged;

    at::FilePath oldFile(file);
    std::string newName = decollide(oldFile);
    auto dest = arrangeDir / newName;

    if (argValues.verbose) {
      if (!mentioned) {
        mentioned = true;
        std::cout << "Arranging:\n";
      }
      std::cout << file << " to " << dest.StlString() << "\n";
    }

    if (!argValues.testOnly) {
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

  // Returns a number to append to file names that collide.
  int getCollisionNumberForFolder(const std::string& folder) {
    auto iter = folderToCollisionNumber.find(folder);

    if (iter != std::end(folderToCollisionNumber)) {
      return iter->second;
    }
    int newNumber = ++maxCollisionNumber;
    folderToCollisionNumber.insert(std::make_pair(folder, newNumber));
    return newNumber;
  }

  const ArgValues& argValues;
  at::FilePath arrangeDir{ argValues.arrangementDirectory };
  std::string arrangeDirStr;
  std::string arrangeDirStrPrefix;
  std::unordered_map<std::string, std::string> name_map;
  std::unordered_set<std::string> used_names;  // Set of used file names
  std::shared_ptr<sfhash::CollisionDataMem> collisionData;
  int countUniqueFiles{ 0 };
  int countArranged{ 0 };
  int duplicateFiles{ 0 };
  int copyErrors{ 0 };
  bool mentioned{ false };
  int maxCollisionNumber = { 0 };
  std::unordered_map<std::string, int> folderToCollisionNumber;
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
        "\tat least one instance exists in the arrangement directory.\n"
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