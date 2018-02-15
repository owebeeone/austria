

#if !defined(__QLI_EXPL_QLI_WIN_DOCUMENT_H__)
#define __QLI_EXPL_QLI_WIN_DOCUMENT_H__

#include <string>
#include <comsvcs.h>
#include <memory>

namespace qli_expl {

class QliExplorerDoc {
public:

  virtual std::string createSearchString() = 0;

  virtual void load(IStream* pStream) = 0;

  virtual bool hasErrors() = 0;

  virtual const std::string& errors() = 0;

  virtual void render(HDC hdc, bool is_preview, const RECT& rect) = 0;
};

std::shared_ptr<QliExplorerDoc> newQliExplorerDoc();

std::shared_ptr<QliExplorerDoc> newCsqExplorerDoc();

}

#endif  // __QLI_EXPL_QLI_WIN_DOCUMENT_H__