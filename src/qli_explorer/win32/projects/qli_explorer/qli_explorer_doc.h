// qli_explorer_doc.h : Declaration of the qli_explorer_doc class

#pragma once

#include <atlhandlerimpl.h>

using namespace ATL;

class qli_explorer_doc : public CAtlDocumentImpl
{
public:
	qli_explorer_doc(void)
	{
	}

	virtual ~qli_explorer_doc(void)
	{
	}

	virtual HRESULT LoadFromStream(IStream* pStream, DWORD grfMode);
	virtual void InitializeSearchContent();

protected:
	void SetSearchContent(CString& value);
	virtual void OnDrawThumbnail(HDC hDrawDC, LPRECT lprcBounds);
};
