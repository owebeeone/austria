// qli_explorer_doc.cpp : Implementation of the qli_explorer_doc class

#include "stdafx.h"
#include <propkey.h>
#include "qli_explorer_doc.h"

HRESULT qli_explorer_doc::LoadFromStream(IStream* pStream, DWORD grfMode)
{
	// Load from stream your document data
	doc->load(pStream);
	return doc->hasErrors() ? S_SERDSR : S_OK;
  return S_OK;
}

void qli_explorer_doc::InitializeSearchContent()
{
	// initialise search content from document's data as the following value
  CString value;
  value = doc->createSearchString().c_str();
	SetSearchContent(value);
}

void qli_explorer_doc::SetSearchContent(CString& value)
{
	// Assigns search content to PKEY_Search_Contents key
	if (value.IsEmpty())
	{
		RemoveChunk(PKEY_Search_Contents.fmtid, PKEY_Search_Contents.pid);
	}
	else
	{
		CFilterChunkValueImpl *pChunk = NULL;
		ATLTRY(pChunk = new CFilterChunkValueImpl);
		if (pChunk != NULL)
		{
			pChunk->SetTextValue(PKEY_Search_Contents, value, CHUNK_TEXT);
			SetChunkValue(pChunk);
		}
	}
}

void qli_explorer_doc::OnDrawThumbnail(HDC hDrawDC, LPRECT lprcBounds)
{
	HBRUSH hDrawBrush = CreateSolidBrush(RGB(255, 255, 255));
	FillRect(hDrawDC, lprcBounds, hDrawBrush);
  DeleteObject(hDrawBrush);

	//HFONT hStockFont = (HFONT) GetStockObject(DEFAULT_GUI_FONT);
	//LOGFONT lf;

	//GetObject(hStockFont, sizeof(LOGFONT), &lf);
	//lf.lfHeight = 34;

	//HFONT hDrawFont = CreateFontIndirect(&lf);
	//HFONT hOldFont = (HFONT) SelectObject(hDrawDC, hDrawFont);

	//CString strText = _T("TODO: AA implement thumbnail drawing here");
	//DrawText(hDrawDC, strText, strText.GetLength(), lprcBounds, DT_CENTER | DT_WORDBREAK);

	//SelectObject(hDrawDC, hDrawFont);
	//SelectObject(hDrawDC, hOldFont);

	//DeleteObject(hDrawFont);

  doc->render(hDrawDC, false, *lprcBounds);
}
