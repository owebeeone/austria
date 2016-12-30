
#include "qli_win_document.h"

#undef min
#undef max

#include "qli_parser.h"

#include "streambuf_adapter.h"

#include <sstream>

namespace {

class QliExplorerDocImpl : public qli_expl::QliExplorerDoc {

  virtual std::string createSearchString() override {
    return "qli;pattern;gammil;";
  }

  void load(IStream* pStream) override {
    // Adapt an IStream to a std::istream
    strm::istream_adapted<IStream, strm::com_istream_proxy<IStream>, char> is(pStream);

    std::shared_ptr<qli::Parser> parser = qli::createParser();

    std::stringstream errors_stream;

    // Stash the result;
    prog = parser->parse(is, "istream", errors_stream);
    errors_str = errors_stream.str();
  }

  bool hasErrors() override {
    if (prog) {
      return prog->has_errors();
    }
    return false;
  }

  const std::string& errors() {
    return errors_str;
  }

  std::shared_ptr<qli::QliProgram> prog;
  std::string errors_str;
};

} // anon namespace


namespace qli_expl {

std::shared_ptr<QliExplorerDoc> newQliExplorerDoc() {
  return std::shared_ptr<QliExplorerDoc>(new QliExplorerDocImpl());
}

}
