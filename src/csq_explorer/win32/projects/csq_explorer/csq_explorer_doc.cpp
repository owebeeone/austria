// csq_explorer_doc.cpp : Implementation of the csq_explorer_doc class

#include "stdafx.h"
#include <propkey.h>
#include "csq_explorer_doc.h"
#include "cleanup_utils.h"

HRESULT csq_explorer_doc::LoadFromStream(IStream* pStream, DWORD grfMode)
{
  // Load from stream your document data
  doc->load(pStream);
  return doc->hasErrors() ? S_SERDSR : S_OK;
}

void csq_explorer_doc::InitializeSearchContent()
{
	// initialise search content from document's data as the following value
  CString value;
  value = doc->createSearchString().c_str();
	SetSearchContent(value);
}

void csq_explorer_doc::SetSearchContent(CString& value)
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

void csq_explorer_doc::OnDrawThumbnail(HDC hDrawDC, LPRECT lprcBounds)
{
  {
    win_utils::handle_closer<HBRUSH> hDrawBrush{
      CreateSolidBrush(RGB(255, 255, 255)) };
    FillRect(hDrawDC, lprcBounds, hDrawBrush);
  }

  doc->render(hDrawDC, false, *lprcBounds);
}
