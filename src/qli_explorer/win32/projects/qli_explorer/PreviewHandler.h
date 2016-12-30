// PreviewHandler.h : Declaration of the preview handler

#pragma once
#include "resource.h"       // main symbols

#define AFX_PREVIEW_STANDALONE
#include <atlhandler.h>
#include <atlhandlerimpl.h>
#include "qli_explorer_doc.h"
#include <atlpreviewctrlimpl.h>

#include "qli_explorer_i.h"

using namespace ATL;

// CPreviewCtrl implementation
class CPreviewCtrl : public CAtlPreviewCtrlImpl
{
protected:
  typedef CAtlPreviewCtrlImpl Super;
	virtual void DoPaint(HDC hdc)
	{
		// you can obtain a pointer to IDocument as follows
		// CMyDoc* pDoc = (CMyDoc*)m_pDocument;
    qli_explorer_doc* pDoc = static_cast<qli_explorer_doc*>(m_pDocument);
    std::shared_ptr<qli_expl::QliExplorerDoc> doc = pDoc->getDoc();
    
    if (doc->hasErrors()) {
      std::string message = std::string("Errors in file:\n") + doc->errors();
		  CString strData = CString(message.c_str());
      DrawText(
          hdc, 
          strData, strData.GetLength(), 
          &rect,
          DT_LEFT | DT_EXTERNALLEADING | DT_WORDBREAK);
    } else {
      CString strData = _T("Success parsing doc.");
      TextOut(hdc, 10, 20, strData, strData.GetLength());
      doc->render(hdc, true, rect);
    }
	}

  void SetRect(
    _In_ const RECT* prc,
    _In_ BOOL bRedraw) override {
    rect = *prc;
    Super::SetRect(prc, bRedraw);
  }

  BOOL Create(
    _In_ HWND hWndParent,
    _In_ const RECT* prc) override {
    rect = *prc;
    return Super::Create(hWndParent, prc);
  }

  RECT rect{ 0, 0, 0, 0 };
};

// CPreviewHandler

class ATL_NO_VTABLE CPreviewHandler :
	public CComObjectRootEx<CComSingleThreadModel>,
	public CComCoClass<CPreviewHandler, &CLSID_Preview>,
	public CPreviewHandlerImpl <CPreviewHandler>
{
public:
	CPreviewHandler()
	{
	}

DECLARE_REGISTRY_RESOURCEID(IDR_PREVIEW_HANDLER)
DECLARE_NOT_AGGREGATABLE(CPreviewHandler)

BEGIN_COM_MAP(CPreviewHandler)
	COM_INTERFACE_ENTRY(IObjectWithSite)
	COM_INTERFACE_ENTRY(IOleWindow)
	COM_INTERFACE_ENTRY(IInitializeWithStream)
	COM_INTERFACE_ENTRY(IPreviewHandler)
	COM_INTERFACE_ENTRY(IPreviewHandlerVisuals)
END_COM_MAP()

	DECLARE_PROTECT_FINAL_CONSTRUCT()

	HRESULT FinalConstruct()
	{
		return S_OK;
	}

	void FinalRelease()
	{
		CPreviewHandlerImpl<CPreviewHandler>::FinalRelease();
	}

protected:
	virtual IPreviewCtrl* CreatePreviewControl()
	{
		// This class is defined at the beginning of this header
		CPreviewCtrl *pPreviewCtrl = NULL;
		ATLTRY(pPreviewCtrl = new CPreviewCtrl());
		return pPreviewCtrl;
	}

	virtual IDocument* CreateDocument()
	{
		qli_explorer_doc *pDocument = NULL;
		ATLTRY(pDocument = new qli_explorer_doc());
		return pDocument;
	}

};

OBJECT_ENTRY_AUTO(__uuidof(Preview), CPreviewHandler)
