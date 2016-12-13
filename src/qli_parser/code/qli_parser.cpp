
#include "qli_parser.h"
#include "qli_parser_def.h"

#include "at_dir.h"

#include <memory>
#include <mutex>
#include <vector>

namespace qli {

namespace {
  class ParserImpl : public Parser {
  public:

    void startFile(const std::string& filename) override {
      runner.startFile(filename);
    }

    bool parse_next_line(const std::string& str) override {
      return runner.parse_next_line(str);
    }

    std::shared_ptr<QliProgram>& get_program() override {
      return runner.builder->qliProg;
    }

    std::shared_ptr<QliProgram>& parse(
      std::istream& infile, const std::string& filename, std::ostream& err_out) override {
      return runner.parse(infile, filename, err_out);
    }

    void clearBuilder() {
      runner.clearBuilder();
    }

    parser::ParserRunner runner;
  };
}  // namepsace anon


using PoolItemType = std::shared_ptr<ParserImpl>;
using ParserPoolType = std::vector<PoolItemType>;

std::shared_ptr<Parser> createParser() {
  static std::mutex m;
  static ParserPoolType* parserPool = new ParserPoolType();

  PoolItemType item_to_use;
  {
    std::lock_guard<std::mutex> guard(m);

    // Look through the pool and find elements with a use count of 1, this
    // indicates that there are no users left.
    // This *could* be an O(1) operation instead of O(n) as it is, however
    // we expect few elements in the pool and so this will suffice.
    for (auto& item : *parserPool) {
      if (item.use_count() == 1) {
        item_to_use = item; 
        item->clearBuilder();
        break;
      }
    }

    // No item found. Let's make one.
    if (!item_to_use) {
      item_to_use.reset(new ParserImpl());
      parserPool->push_back(item_to_use);
    }
  }

  return item_to_use;
}

}  // namespace qli