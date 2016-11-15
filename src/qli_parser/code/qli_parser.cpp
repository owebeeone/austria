
#include "qli_parser.h"
#include "qli_parser_def.h"

#include "at_dir.h"

#include <memory>

namespace qli {

namespace {
  class ParserImpl : public Parser {

    virtual void startFile(const std::string& filename) override {
      runner.startFile(filename);
    }

    virtual bool parse_next_line(const std::string& str) override {
      return runner.parse_next_line(str);
    }

    virtual std::shared_ptr<QliProgram>& get_program() override {
      return runner.builder->qliProg;
    }

    virtual std::shared_ptr<QliProgram>& parse(
      std::istream& infile, const std::string& filename, std::ostream& err_out) override {
      return runner.parse(infile, filename, err_out);
    }

    parser::ParserRunner runner;
  };
}  // namepsace anon

std::shared_ptr<Parser> createParser() {
  return std::shared_ptr<Parser>(new ParserImpl());
}

}  // namespace qli