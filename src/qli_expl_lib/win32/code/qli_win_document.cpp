
#include "qli_win_document.h"

#undef min
#undef max

#include "qli_parser.h"
#include "gdi_qli_render.h"
#include "qli_extents.h"
#include "qli_render_visitor.h"

#include "streambuf_adapter.h"

#include <algorithm>
#include <cctype>
#include <sstream>
#include <unordered_set>

namespace {

class SearchVisitor : public qli::Visitor<qli::Const> {
public:
  void visit(const qli::RemComment* instruction) override {
    tokenize(instruction->comment);
  }

  void visit(const qli::QuoteComment* instruction) override {
    tokenize(instruction->comment);
  }

  void visit(const qli::NoOperation* instruction) override {
    tokenize(instruction->comment);
  }
  
  void tokenize(const std::string& str) {
    std::string builder;

    for (char ch : str) {
      if (std::isblank(ch)) {
        if (!builder.empty()) {
          tokens.insert(builder);
          builder.clear();
        }
      } else {
        builder.push_back(ch);
      }
    }
  }

  std::string get() const {
    std::string tokens_out;
    for (const std::string& i : tokens) {
      tokens_out.append(i);
      tokens_out.push_back(';');
    }
    return tokens_out;
  }

  std::unordered_set<std::string> tokens;
};

class QliExplorerDocImpl : public qli_expl::QliExplorerDoc {

  virtual std::string createSearchString() override {
    qli::QliExecutorBase executor(prog);

    SearchVisitor search_visitor;
    executor.run(&search_visitor);
    return search_visitor.get();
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

  double clamp_gte0(double val) {
    return val < 0 ? 0 : val;
  }

  void render(HDC hdc, bool is_preview, const RECT& rect) override {

    qli::QliExecutor executor(prog);
    qli::Extents extents = qli::computeExtents(&executor);
    double width = rect.right - rect.left;
    double height = rect.bottom - rect.top;
    double minside = std::min(width, height);
    double margin = std::ceil(minside * 0.075);
    double framed_width = clamp_gte0(width - 2 * margin);
    double framed_height = clamp_gte0(height - 2 * margin);
    qli_expl::GdiQliRenderArgs args {
        {width, height},  // size
        {(width - framed_width) / 2, (height - framed_height) / 2},  // margin
        {(rect.right + rect.left) / 2., (rect.bottom + rect.top) / 2.},  // centre
        RGB(0, 0, 0),
        is_preview ? RGB(255, 0, 0) : RGB(255, 255, 255),
        !is_preview
      };

    qli_expl::GdiQliRender gdi_render(hdc, extents, args);

    qli::ExprContext expr_context;
    qli::QliProgramContext program_context;
    program_context.extents = extents;

    qli::QliRenderVisitor qli_visitor(
      &executor, &expr_context, &program_context, &gdi_render);

    executor.run(&qli_visitor);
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
