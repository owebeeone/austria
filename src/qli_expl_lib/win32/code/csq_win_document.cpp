
#include "qli_win_document.h"
#include "tokenizer.h"

using namespace qli_expl_internal;

#undef min
#undef max

#include "csq_parser.h"
#include "gdi_qli_render.h"
#include "csq_extents.h"
#include "csq_render_visitor.h"

#include "streambuf_adapter.h"

#include <algorithm>
#include <sstream>

namespace {

class CsqExplorerDocImpl : public qli_expl::QliExplorerDoc {

  virtual std::string createSearchString() override {
    // Grab all the tokens.
    tokenizer tokens;
    prog->scanComments([&](const std::string& str) -> void { tokens.add(str); });
    return tokens.get();
  }

  void load(IStream* pStream) override {
    // Adapt an IStream to a std::istream
    strm::istream_adapted<IStream, strm::com_istream_proxy<IStream>, char> is(pStream);

    std::shared_ptr<csq::Parser> parser = csq::createParser();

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

  double clamp_gte0(double val) {
    return val < 0 ? 0 : val;
  }

  void render(HDC hdc, bool is_preview, const RECT& rect) override {

    qli::Extents extents = csq::computeExtents(*prog);
    qli_expl::GdiQliRenderArgs args = 
        qli_expl::GdiQliRender::DefaultArgs(is_preview, rect);

    qli_expl::GdiQliRender gdi_render(hdc, extents, args);

    csq::CsqRenderVisitor visitor{ extents, gdi_render };

    prog->run(&visitor);
  }

  std::shared_ptr<csq::CsqProgram> prog;
  std::string errors_str;
};

} // anon namespace


namespace qli_expl {

std::shared_ptr<QliExplorerDoc> newCsqExplorerDoc() {
  return std::shared_ptr<QliExplorerDoc>(new CsqExplorerDocImpl());
}

}
