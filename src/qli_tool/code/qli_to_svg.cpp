
#include "qli_tool_interface.h"

#include "qli_file_collector.h"
#include "qli_syntax_checker.h"
#include "qli_extents.h"
#include "qli_render_visitor.h"
#include "qli_svg_render.h"
#include "qli_init_list.h"

#include "csq_model.h"
#include "csq_extents.h"

#include "linear_simple.h"
#include "linear_simple_io.h"
#include "cmdline_utils.h"

#include "at_factory.h"
#include "at_file.h"
#include "cmdoptns.h"

#include "fmt/format.h"

#include <regex>
#include <cstdlib>
#include <memory>
#include <sstream>
#include <vector>
#include <locale>
#include <map>

namespace qlit { namespace {
// Command Line Options

std::regex* const dimen_regex = new std::regex("([0-9]+)x([0-9]+)");

ost::CommandOption* command_option_list = 0;

using Dimension = ls::vec<2, long>;

class DimentionArg : public ost::CommandOptionArg {
public:
  DimentionArg(
    const char* inOptionName,
    const char* inOptionLetter,
    const char* inDescription,
    bool inRequired = false,
    ost::CommandOption** ppNext = & ost::defaultCommandOptionList
  ) : ost::CommandOptionArg(inOptionName, inOptionLetter, inDescription, inRequired, ppNext)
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
  "The max image width (inside margin). Aspect ratio is maintained.",
  false, &command_option_list
);

ost::CommandOptionArg heightArg(
  "height", nullptr, 
  "The max image height (inside margin). (0 indicates no max).",
  false, &command_option_list
);

ost::CommandOptionArg lineWidthArg(
  "linewidth", nullptr, 
  "The relative width of lines (stroke width).",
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
  false, &command_option_list
);

ost::CommandOptionArg outFilenameFormatArg(
  "out_name", nullptr, "Output file name format - e.g. {base_name}.svg",
  false, &command_option_list
);

// Pattern to match QLI files when recursively tracersing files.
ost::CommandOptionArg qliMatchExtensionArg(
  "name", "p", "QLI file matching pattern. e.g. -p *.qli -p *.csq",
  false, &command_option_list
);

// Default parser use.
ost::CommandOptionArg defaultParserArg(
  "default", "d", "default parser to use - CSQ for csq parser, QLI for qli parser",
  false, &command_option_list
);

// Do not use file extension to select parser.
ost::CommandOptionNoArg noExtensionParserArg(
  "noext", "x", "Do not use file extension to select parser",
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

struct ArgValues;

class ParserDetail {
public:
  virtual ~ParserDetail() = default;

  virtual std::string name() const = 0;

  virtual std::shared_ptr<const qli::ProcessorFileTypeHandler> getHandler(
    const ArgValues& argValues, const qli::QliSvgParams& params) const = 0;
};

class ArgDefaults {
public:
  ArgDefaults();

  std::map<std::string, const ParserDetail*> parserMap;
  const ParserDetail* defaultdefaultParserDetail;
};

const ArgDefaults& argDefaults = *new ArgDefaults();

// Returns the selected parser given the parser names.
const ParserDetail* getDefaultParser(
  const char* arg, const ParserDetail* defaultdefaultParserDetail) {
  if (arg == nullptr) {
    return defaultdefaultParserDetail;
  }
  auto result = argDefaults.parserMap.find(arg);

  if (result == argDefaults.parserMap.cend()) {
    return nullptr;
  }

  auto value = *result;

  return value.second;
}

struct SvgArgValues {
  void outputVerbose() const {
    if (verbose) {
      std::cout << "Svg output parameters:" << "\n";
      std::cout << "\tonColor = " << onColor << "\n";
      std::cout << "\toffColor = " << offColor << "\n";
      std::cout << "\tmargin = " << margin << "\n";
      std::cout << "\twidth = " << width << "\n";
      std::cout << "\theight = " << height << "\n";
      std::cout << "\tlineWidth = " << lineWidth << "\n";
    }
  }

  int verbose{ verboseArg.numSet };
  std::string onColor{ onColorArg.LastValue("#000000") };
  std::string offColor{ offColorArg.LastValue("#ff1010") };
  Dimension margin{ marginArg.LastValue(Dimension{50, 50}) };
  double width{ double(std::atof(widthArg.LastValue("700"))) };
  double height{ double(std::atof(heightArg.LastValue("0"))) };
  double lineWidth{ double(std::atof(lineWidthArg.LastValue("1"))) };
};

struct ArgValues {

  void outputVerbose() const {
    if (verbose) {
      std::cout << "Operation information:" << "\n";
      std::cout << "\trecursive scan directories = " << recursive << "\n";
      std::cout << "\tout dir format = " << out_dir_format << "\n";
      std::cout << "\tout file name format = " << out_file_format << "\n";
      std::cout << "\tqli match pattern = ";
      qli::container_out(std::cout, qliMatchPattern) << "\n";
      std::cout << "\tignore extension = " << (noExtension ? "true" : "false") << "\n";
      std::cout << "\tdefault parser = " << (defaultParser ? defaultParser->name() : "none") << "\n";
      std::cout << "\tfiles and folders to be processed:\n";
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

  std::vector<std::string> qliMatchPattern{ 
    qli::convert_initializer<std::string>(
      qliMatchExtensionArg.allValues({"*.[qQ][lL][iI]", "*.[Cc][Ss][Qq]"})) };

  bool noExtension = noExtensionParserArg.numSet;

  const ParserDetail* defaultParser = 
    getDefaultParser(
        defaultParserArg.LastValue(nullptr), 
        argDefaults.defaultdefaultParserDetail);

  std::vector<std::string> foldersOrFilesToCheck{
    foldersOrFilesToProcessArg.values, 
    foldersOrFilesToProcessArg.values + foldersOrFilesToProcessArg.numValue };
};


class SvgStlProcessorResource : public qli::StlProcessorResource<qli::SyntaxCheckerBase> {
public:
  using Base = qli::StlProcessorResource<qli::SyntaxCheckerBase>;

  SvgStlProcessorResource(const std::string& filename, qli::SyntaxCheckerBase* syntaxChecker)
    : Base(filename, syntaxChecker)
  {}

  void parseResult(const std::shared_ptr<qli::ParseResult>& result) override {
    Base::parseResult(result);
  }
};

class SvgCoverterResourceFactory : public qli::SyntaxCheckerBase {
public:
  std::shared_ptr<qli::ProcessorResource> newProcessorResource(
    const std::string& filename) override {
    return std::shared_ptr<qli::ProcessorResource>(new SvgStlProcessorResource(filename, this));
  }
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

class SvgRenderVisitorContext {
public:
  SvgRenderVisitorContext(
    const qli::Extents& extents,
    const qli::QliSvgParams& params,
    const ArgValues& argValues,
    const std::shared_ptr<qli::ProcessorResource>& resource) 
    : params(params), 
      argValues(argValues),
      extents(extents),
      resource(resource)
  {}

  void sendErrorMessage(const std::string& message) {
    resource->errorOutStream() << message << "\n";
  }

  void sendErrorMessageWithLastError(const std::string& message) {
    sendErrorMessage(message + ": " + at::BaseFile::GetLastStaticError()->What());
  }

  void writeSvg() {
    std::shared_ptr<qli::SvgPattern> pattern = renderer.getPattern();

    at::FilePath file(resource->filename());

    std::string path_name = file.Head().StlString();
    std::string base_name = file.Tail().Root().StlString();

    std::function<at::FilePath(const std::string&)> convert = [&](const std::string& fmtstr) {
      return at::FilePath(
        fmt::format(fmtstr, fmt::arg("path_name", path_name), fmt::arg("base_name", base_name)));
    };

    at::FilePath outName = convert(argValues.out_dir_format) / convert(argValues.out_file_format);

    if (argValues.verbose) {
      resource->logOutStream() << "create SVG: " << outName.StlString() << "\n";
    }

    if (argValues.testOnly) {
      // If we're only doing a test, then jump out here before we create the file.
      return;
    }

    try {
      if (!at::CreatePath(outName, "")) {
        sendErrorMessage(
          "SVG output: Directory creation failed: " + outName.Head().StlString());
        return;
      }
    }
    catch (at::ExceptionDerivation<at::DirectoryCreateFailed>& ex) {
      sendErrorMessageWithLastError(
        "SVG output: Directory creation failed: " + outName.Head().StlString());
      return;
    }

    std::ofstream outf(outName.StlString());

    if (outf.fail()) {
      // Failed to open/create output file for svg.
      sendErrorMessageWithLastError("SVG output: Failed to create output: " + outName.StlString());
      return;
    }

    pattern->out(outf);
    outf.close();
  }

  const qli::QliSvgParams& params;
  const ArgValues& argValues;
  qli::Extents extents;
  qli::ExprContext exprContext;
  qli::QliProgramContext progContext;
  std::shared_ptr<qli::ProcessorResource> resource;

  qli::QliSvgRender renderer{ extents, params };
};

class QliSvgRenderVisitor : public SvgRenderVisitorContext, public qli::QliRenderVisitor {
public:
  QliSvgRenderVisitor(
      qli::QliExecutorBase* executor, 
      const qli::QliSvgParams& params,
      const ArgValues& argValues,
      const std::shared_ptr<qli::ProcessorResource>& resource) 
    : SvgRenderVisitorContext(
          qli::computeExtents(executor), params, argValues, resource),
      qli::QliRenderVisitor(executor, &exprContext, &progContext, &renderer)
  {}

  void result(const qli::QliResult& result) override {
    if (result.hasError()) {
      return;
    }
    writeSvg();
  }
};

// SVG renderer for CSQ files.
class CsqSvgRenderVisitor : public SvgRenderVisitorContext, public csq::Visitor {
public:
  CsqSvgRenderVisitor(
    const csq::CsqProgram& program,
    const qli::QliSvgParams& params,
    const ArgValues& argValues,
    const std::shared_ptr<qli::ProcessorResource>& resource)
    : SvgRenderVisitorContext(
          csq::computeExtents(program), params, argValues, resource)
  {}

  bool visit(const csq::MoveTo* command) override {
    moveTo(command, false);
    return true;
  }

  void moveTo(const csq::CsqCommand* command, bool isVisible) {
    const csq::Vec& loc = command->getStartPoint();
    if (is_cur_loc_set) {
      is_cur_loc_set = true;
    } else if (cur_loc != loc) {
      renderer.needle(false);
      needle_down = false;
      renderer.line(cur_loc, loc);
    }
    cur_loc = command->getEndPoint();
    if (isVisible && !needle_down) {
      renderer.needle(true);
      needle_down = true;
    }
  }

  bool visit(const csq::LineTo* command) override {
    moveTo(command, true);
    renderer.line(command->getStartPoint(), command->getEndPoint());
    return true;
  }

  bool visit(const csq::CurveTo* command) override {
    moveTo(command, true);
    renderer.cubicBezier(command->getControlVector());
    return true;
  }

  void result() override {
    writeSvg();
  }

  bool is_cur_loc_set{ false };
  bool needle_down{ false };
  csq::Vec cur_loc{ 0, 0 };
};

class SvgRenderVisitorFactory : public qli::VisitorFactory<qli::Const> {
public:

  SvgRenderVisitorFactory(
    const qli::QliSvgParams& params, const ArgValues& argValues) 
    : params(params), argValues(argValues)
  {}

  std::shared_ptr<qli::Visitor<qli::Const>> create(
    const std::shared_ptr<qli::ProcessorResource>& resource,
    qli::QliExecutorBase* executor) override {

    std::shared_ptr<qli::QliRenderVisitor> visitor{
      new QliSvgRenderVisitor(executor, params, argValues, resource) };

    return visitor;
  }

  const qli::QliSvgParams& params;
  const ArgValues& argValues;
};

class SvgCsqRenderVisitorFactory : public csq::VisitorFactory {
public:
  SvgCsqRenderVisitorFactory(
    const qli::QliSvgParams& params,
    const ArgValues& argValues)
    : params(params), argValues(argValues)
  {}

  std::shared_ptr<csq::Visitor> create(
    const csq::CsqProgram& program,
    const std::shared_ptr<qli::ProcessorResource>& processorResource) const override {

    std::shared_ptr<csq::Visitor> visitor{
      new CsqSvgRenderVisitor(program, params, argValues, processorResource) };
    return visitor;
  }

  const qli::QliSvgParams& params;
  const ArgValues& argValues;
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

  class QliParserDetail : public ParserDetail {
  public:

    std::string name() const override {
      return "qli";
    }

    std::shared_ptr<const qli::ProcessorFileTypeHandler> getHandler(
      const ArgValues& argValues, const qli::QliSvgParams& params) const override {

      std::shared_ptr<qli::VisitorFactory<qli::Const>> factory{
        new SvgRenderVisitorFactory(params, argValues) };

      qli::VisitorFactoryList<qli::Const> factList{
        new qli::VisitorFactoryListImpl<qli::Const> };
      factList->push_back(factory);

      std::shared_ptr<SvgCoverterResourceFactory> sc{ new SvgCoverterResourceFactory() };

      std::shared_ptr<qli::ProcessorFileTypeHandler> handler =
        qli::createQliProcessorFileTypeHandler(nullptr, factList, sc);

      return handler;
    }

    static const QliParserDetail* get() {
      static const QliParserDetail* parserDetail = new QliParserDetail();
      return parserDetail;
    }
  };


  class CsqParserDetail : public ParserDetail {
  public:

    std::string name() const override {
      return "csq";
    }

    virtual std::shared_ptr<const qli::ProcessorFileTypeHandler> getHandler(
      const ArgValues& argValues, const qli::QliSvgParams& params) const override {

      std::shared_ptr<csq::VisitorFactory> factory{
        new SvgCsqRenderVisitorFactory(params, argValues) };

      std::shared_ptr<csq::VisitorFactoryList> factList{
        new csq::VisitorFactoryList() };
      factList->push_back(factory);

      std::shared_ptr<SvgCoverterResourceFactory> sc{ new SvgCoverterResourceFactory() };

      std::shared_ptr<qli::ProcessorFileTypeHandler> handler =
          qli::createCsqProcessorFileTypeHandler(factList, sc);

      return handler;
    }

    static const CsqParserDetail* get() {
      static const CsqParserDetail* parserDetail = new CsqParserDetail();
      return parserDetail;
    }
  };

  int performConversion(const ArgValues& argValues, const SvgArgValues& svgArgValues) {
    argValues.outputVerbose();
    svgArgValues.outputVerbose();

    qli::QliSvgRenderArgs svgRenderArgs{
      svgArgValues.width,     // svg_path::SvgType width;
      svgArgValues.height,    // svg_path::SvgType height;
      svgArgValues.margin,    // svg_path::Vec2D margin;
      svgArgValues.onColor,   // std::string on_color;
      svgArgValues.offColor,  // std::string off_color;
      svgArgValues.lineWidth  // svg_path::SvgType line_width;
    };
    qli::QliSvgParams qliSvgParams{ svgRenderArgs };

    std::shared_ptr<SvgCoverterResourceFactory> sc{ new SvgCoverterResourceFactory() };

    std::shared_ptr<qli::FileCollector> files = qli::createFileCollector(
      { argValues.qliMatchPattern });

    for (auto& value : argValues.foldersOrFilesToCheck) {
      files->addFileSpec(value);
    }

    files->setRecursive(argValues.recursive);

    std::shared_ptr<qli::ProcessorFileTypeHandlerList> fileTypeHandlerList;
    if (!argValues.noExtension) {
      fileTypeHandlerList.reset(new qli::ProcessorFileTypeHandlerList());
      for (auto i : argDefaults.parserMap) {
        fileTypeHandlerList->push_back(
          i.second->getHandler(argValues, qliSvgParams));
      }
    } else if (argValues.defaultParser == nullptr) {
      // No parsers selected. No point continuing.
      std::cerr << "No parsers selected. --noext and --default <parser> not found.";
      return 1;
    }

    auto defaultHandler = argValues.defaultParser
      ? argValues.defaultParser->getHandler(argValues, qliSvgParams) 
      : qli::createUnknownProcessorFileTypeHandler(sc);

    std::shared_ptr<qli::FilesProcessor> processor =
        qli::createFilesProcessor(files, defaultHandler, fileTypeHandlerList);

    processor->processAllFiles();

    return sc->errorCount || sc->openErrorCount ? 1 : 0;
  }

  int argc;
  const char** argv;
};

ArgDefaults::ArgDefaults()
  : parserMap{
      { 
        ConvertFilesToSvgImpl::CsqParserDetail::get()->name(), 
        ConvertFilesToSvgImpl::CsqParserDetail::get() 
      },
      { 
        ConvertFilesToSvgImpl::QliParserDetail::get()->name(),
        ConvertFilesToSvgImpl::QliParserDetail::get() 
      },
    },
  defaultdefaultParserDetail{ ConvertFilesToSvgImpl::QliParserDetail::get() }
{}

AT_MakeFactory2P("to_svg", ConvertFilesToSvgImpl, ToolInterface, std::string, int, const char**);

} }  // namespace qlit namespace 'anon'