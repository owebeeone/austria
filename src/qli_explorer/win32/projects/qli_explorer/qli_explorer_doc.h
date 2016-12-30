// qli_explorer_doc.h : Declaration of the qli_explorer_doc class

#pragma once

#include "qli_win_document.h"

#include <atlhandlerimpl.h>
#include <memory>

using namespace ATL;

class qli_explorer_doc : public CAtlDocumentImpl
{
public:
	qli_explorer_doc(void)
    : doc(qli_expl::newQliExplorerDoc())
	{
	}

	virtual ~qli_explorer_doc(void)
	{
	}

	virtual HRESULT LoadFromStream(IStream* pStream, DWORD grfMode);
	virtual void InitializeSearchContent();

  const std::shared_ptr<qli_expl::QliExplorerDoc>& getDoc() {
    return doc;
  }

protected:
	void SetSearchContent(CString& value);
	virtual void OnDrawThumbnail(HDC hDrawDC, LPRECT lprcBounds);

  std::shared_ptr<qli_expl::QliExplorerDoc> doc;
};
