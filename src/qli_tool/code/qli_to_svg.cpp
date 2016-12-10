
#include "qli_tool_interface.h"

#include "qli_file_collector.h"

#include "linear_simple.h"
#include "linear_simple_io.h"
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

/*
Help usage from qli_to_svg.py...

optional arguments:
-h, --help            show this help message and exit
--oncolor ONCOLOR     The color of the "on" path default: black
--offcolor OFFCOLOR   The color of the "off" path default: red
--line_width LINE_WIDTH
Bigger numbers means thicker lines default: 1.0
--margin MARGIN       Margin around image default: 50x50
--width WIDTH         The image width (inside margin). Aspect ratio is
maintained. default: 700.0
--borders BORDERS     Comma separated list of borders default: blue:1
--recursive           Perform recursive scan on directories. default: False
--no-recursive        See --recursive
--continue_on_error   Ignore parsing errors and omit the offending file.
default: False
--no-continue_on_error
See --continue_on_error
--out_dir OUT_DIR     Output directory format. default: {path_name}
--out_name OUT_NAME   Output file name format. default: {base_name}.svg
--suffix SUFFIX       Suffix filter for recursive search. default: qli
--print_progress      Show progress of parsing. default: False
--no-print_progress   See --print_progress
--raster_image RASTER_IMAGE
Add conversion to . default: <type 'str'>
--raster_out RASTER_OUT
Comma separated list of raster types to generate
default:

*/

using Dimension = ls::vec<2, long>;

std::regex* const dimen_regex = new std::regex("([0-9]+)x([0-9]+)");

class DimentionArg : public ost::CommandOptionArg {
public:
  DimentionArg(
    const char* inOptionName,
    const char* inOptionLetter,
    const char* inDescription,
    bool inRequired = false,
    ost::CommandOption** ppNext = & ost::defaultCommandOptionList
  ) : ost::CommandOptionArg(inOptionLetter, inOptionLetter, inDescription, inRequired, ppNext)
  {}

  bool addDimension(const char* arg) {
    std::cmatch match;
    if (!std::regex_match(arg, match, *dimen_regex)) {

      dimen_values.push_back({});
      return false;
    }
    
    dimen_values.push_back({ std::atol(match[1].str().c_str()), std::atol(match[2].str().c_str()) });
    return true;
  }

  void parseDone(ost::CommandOptionParse* cop) override {
    for (int i = 0; i < numValue; ++i) {
      if (!addDimension(values[i])) {
        std::stringstream err;
        err << optionName << ": invalid value: '" << values[i] << "'";
        cop->registerError(err.str().c_str());
      }
    }
  }

  Dimension LastValue(const Dimension& defaultValue) {
    if (dimen_values.empty()) {
      return defaultValue;
    }
    return dimen_values.back();
  }

  std::vector<Dimension> dimen_values;
};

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

ost::CommandOptionArg onColorArg(
  "oncolor", nullptr, "Color used when needle is 'on'.",
  false, &command_option_list
);

ost::CommandOptionArg offColorArg(
  "offcolor", nullptr, "Color used when needle is 'off'.",
  false, &command_option_list
);

DimentionArg marginArg(
  "margin", nullptr, 
  "Margin around image. (format WxH)",
  false, &command_option_list
);

ost::CommandOptionArg widthArg(
  "width", nullptr, 
  "The image width (inside margin). Aspect ratio is maintained.",
  false, &command_option_list
);

ost::CommandOptionNoArg recursiveArg(
  "recursive", "R", "Recursively scan input dir.",
  false, &command_option_list
);

ost::CommandOptionNoArg noRecursiveArg(
  "no-recursive", nullptr, "Do not recursively scan input dir.",
  false, &command_option_list
);

ost::CommandOptionNoArg continueOnErrorArg(
  "continue_on_error", "i", "Ignore files that have errors.",
  false, &command_option_list
);

ost::CommandOptionNoArg noContinueOnErrorArg(
  "no-continue_on_error", nullptr, "Stop processing when processing a file results in errors.",
  false, &command_option_list
);

ost::CommandOptionArg outDirectoryFormatArg(
  "out_dir", "o", "Output directory format - e.g. {path_name}",
  true, &command_option_list
);

ost::CommandOptionArg outFilenameFormatArg(
  "out_name", nullptr, "Output file name format - e.g. {base_name}.svg",
  false, &command_option_list
);

// Pattern to match QLI files when recursively tracersing files.
ost::CommandOptionArg qliMatchExtensionArg(
  "suffix", nullptr, "QLI file matching pattern. e.g. *.qli",
  false, &command_option_list
);

ost::CommandOptionNoArg printProgressArg(
  "print_progress", nullptr, "Print file names as they are processed.",
  false, &command_option_list
);

// List of files or directories to check. Folders are recuresively
// loaded. Only files matching qliMatchPattern are selected.
ost::CommandOptionCollect foldersOrFilesToProcessArg(
  nullptr, nullptr, "Files and/or folders to process",
  false, &command_option_list
);


struct SvgArgValues {
  void outputVerbose() const {
    if (verbose) {
      std::cout << "Svg output parameters:" << "\n";
      std::cout << "\tonColor = " << onColor << "\n";
      std::cout << "\toffColor = " << offColor << "\n";
      std::cout << "\tmargin = " << margin << "\n";
      std::cout << "\twidth = " << width << "\n";
    }
  }

  int verbose{ verboseArg.numSet };
  std::string onColor{ onColorArg.LastValue("#000000") };
  std::string offColor{ offColorArg.LastValue("#ff1010") };
  Dimension margin{ marginArg.LastValue(Dimension{50, 50}) };
  double width{ double(std::atof(widthArg.LastValue("700"))) };
};

struct ArgValues {

  void outputVerbose() const {
    if (verbose) {
      std::cout << "Operation information:" << "\n";
      std::cout << "\trecursive scan directories = " << recursive << "\n";
      std::cout << "\tqli match pattern = " << qliMatchPattern << "\n";
      std::cout << "\tfiles and folders to be checked:\n";
      for (auto& value : foldersOrFilesToCheck) {
        std::cout << "\t\t" << value << "\n";
      }
    }
  }

  bool testOnly{ testOnlyArg.numSet != 0 };
  int verbose{ verboseArg.numSet };


  bool recursive{ recursiveArg.numSet >= noRecursiveArg.numSet };

  bool continueOnError{ continueOnErrorArg.numSet >= noContinueOnErrorArg.numSet};

  std::string out_dir_format{ outDirectoryFormatArg.LastValue("{path_name}") };

  std::string out_file_format{ outFilenameFormatArg.LastValue("{base_name}.svg") };

  bool printProgress = printProgressArg.numSet;

  std::string qliMatchPattern{ qliMatchExtensionArg.LastValue("*.[qQ][lL][iI]") };

  std::vector<std::string> foldersOrFilesToCheck{
    foldersOrFilesToProcessArg.values, 
    foldersOrFilesToProcessArg.values + foldersOrFilesToProcessArg.numValue };
};

class ConvertToSvg {
public:
  ConvertToSvg(const ArgValues& argValues, const SvgArgValues svgArgValues) 
    : argValues(argValues), svgArgValues(svgArgValues)
  {
  }

  bool perform() {
    return true;
  }

  const ArgValues& argValues;
  const SvgArgValues& svgArgValues;
};

class ConvertFilesToSvgImpl : public ToolInterface {
public:
  ConvertFilesToSvgImpl(int argc, const char** argv) 
    : argc(argc), argv(argv) {}

  virtual int run() override {
    // parse the command line options
    std::unique_ptr<ost::CommandOptionParse> args(
      ost::makeCommandOptionParse(
        argc, const_cast<char **>(argv),
        "[ options ]\n\n"
        "\tScans given directories for files (usually *.qli) or just given files\n"
        "\tand converts them to SVG format in the given output directory.\n"
        "\tat least one instance exists in the arrangement directory.\n",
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

    SvgArgValues svgArgValues;
    ArgValues argValues;

    if (foldersOrFilesToProcessArg.numValue == 0) {
      std::cerr << "no input files\n";
      return 1;
    }

    return performConversion(argValues, svgArgValues);
  }

  int performConversion(const ArgValues& argValues, const SvgArgValues& svgArgValues) {
    argValues.outputVerbose();
    svgArgValues.outputVerbose();

    std::shared_ptr<SvgConverter> sc{ new CleanFilesChecker(&argValues) };

    std::shared_ptr<qli::FileCollector> files = qli::createFileCollector(
      argValues.qliMatchPattern);

    for (auto& value : argValues.foldersOrFilesToCheck) {
      files->addFileSpec(value);
    }

    std::shared_ptr<qli::FilesProcessor> processor =
      qli::createFilesProcessor(files, nullptr, nullptr, sc);

    processor->processAllFiles();

    ConvertToSvg ConvertToSvg(argValues, svgArgValues);

    return ConvertToSvg.perform() ? 0 : 1;
  }

  int argc;
  const char** argv;
};

AT_MakeFactory2P("to_svg", ConvertFilesToSvgImpl, ToolInterface, std::string, int, const char**);

} }  // namespace qlit namespace 'anon'