
#include "qli_tool_interface.h"

#include "cmdline_utils.h"

#include "cmdoptns.h"

#include "at_file.h"
#include "at_factory.h"

#include <memory>
#include <boost/algorithm/string.hpp>

int main(int argc, const char** argv)
{
  const at::FilePath l_cmd_path(argv[0]);
  const at::FilePath fileName = l_cmd_path.Tail();

  std::string l_cmd_name;
  if (boost::iequals(fileName.Extension(), "EXE")) {
    l_cmd_name = fileName.Root().StlString();
  } else {
    l_cmd_name = fileName.String();
  }

  std::shared_ptr<qlit::ToolInterface> tool(
    at::FactoryRegister< qlit::ToolInterface, std::string, qlit::ToolInterface::CreateParams >
    ::Get().Create(l_cmd_name)(argc, argv));

  if (tool) {
    return tool->run();
  }

  if (argc > 1) {
    l_cmd_name = argv[1];

    tool.reset(at::FactoryRegister< qlit::ToolInterface, std::string, qlit::ToolInterface::CreateParams >
      ::Get().Create(l_cmd_name)(argc - 1, argv + 1));

    if (tool) {
      return tool->run();
    }

    qlit::warning("Unable to find command:", l_cmd_name);
  }

  auto& factory_reg = at::FactoryRegister< qlit::ToolInterface, std::string, qlit::ToolInterface::CreateParams >
    ::Get();

  qlit::warning("Expected a command as first parameter, list of possible commands:", "");
  for (auto& entry : factory_reg.m_map) {
    const std::string& key = *entry.first;
    std::cerr << "  " << key << "\n";
  }

  return 1;
}