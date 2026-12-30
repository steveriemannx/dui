#include "dui/Control/RichEditDropTarget_Windows.h"

#if defined (DUI_BUILD_FOR_WIN) && !defined (DUI_BUILD_FOR_SDL)

#include "dui/Control/RichEdit2.h"
#include "dui/Control/RichEditDropTargetHelper.h"
#include "dui/Core/ControlDropTargetImpl_Windows.h"
#include "dui/Core/ControlDropTargetUtils.h"
#include "dui/Core/DpiManager.h"

#include <oleidl.h>
#include <shellapi.h>

namespace ui
{
RichEditDropTarget_Windows::RichEditDropTarget_Windows(RichEdit2* pRichEdit) :
    m_pRichEdit(pRichEdit),
    m_pDataObj(nullptr),
    m_nStartChar(0),
    m_nEndChar(0)
{
}

RichEditDropTarget_Windows::~RichEditDropTarget_Windows()
{
    ClearDragStatus();
}

void RichEditDropTarget_Windows::ClearDragStatus()
{
    if (m_pDataObj != nullptr) {
        ((IDataObject*)m_pDataObj)->Release();
        m_pDataObj = nullptr;
    }
    m_dropTextList.clear();
    m_dropFileList.clear();
}

int32_t RichEditDropTarget_Windows::DragEnter(void* pDataObj, uint32_t /*grfKeyState*/, const UiPoint& /*pt*/, uint32_t* /*pdwEffect*/)
{
    HRESULT hr = S_FALSE;
    if ((m_pRichEdit == nullptr) || m_pRichEdit->IsReadOnly() || !m_pRichEdit->IsEnabled() || m_pRichEdit->IsPasswordMode()) {
        return hr;
    }
    IDataObject* pDataObject = (IDataObject*)pDataObj;
    if (pDataObject != nullptr) {
        pDataObject->AddRef();
    }
    ClearDragStatus();
    m_pDataObj = pDataObject;

    if (pDataObj != nullptr) {
        ControlDropTargetImpl_Windows::ParseWindowsDataObject(pDataObj, m_dropTextList, m_dropFileList);
    }

    m_pRichEdit->GetSel(m_nStartChar, m_nEndChar);
    m_scrollPos = m_pRichEdit->GetScrollPos();

    if (!m_dropFileList.empty()) {
        if (!m_pRichEdit->IsEnableDropFile()) {
            //File drag-and-drop is not supported
            return hr;
        }
        //File drag-and-drop is supported; return directly
        return S_OK;
    }
    else if (!m_dropTextList.empty()) {
        //Text drag-and-drop is supported; return directly
        return S_OK;
    }
    return hr;
}

int32_t RichEditDropTarget_Windows::DragOver(uint32_t grfKeyState, const UiPoint& pt, uint32_t* pdwEffect)
{
    //When rejecting a drop, the drop effect must be set to "none": otherwise OLE reuses the previous drop effect (such as DROPEFFECT_MOVE),
    //causing the drag source to treat it as a move and delete the original text (text loss)
    auto setNoDropEffect = [pdwEffect]() {
        if (pdwEffect != nullptr) {
            *pdwEffect = DROPEFFECT_NONE;
        }
    };

    HRESULT hr = S_FALSE;
    if ((m_pRichEdit == nullptr) || m_pRichEdit->IsReadOnly() || !m_pRichEdit->IsEnabled() || m_pRichEdit->IsPasswordMode()) {
        setNoDropEffect();
        return hr;
    }
    if (m_dropFileList.empty() && m_dropTextList.empty()) {
        setNoDropEffect();
        return hr;
    }

    if (!m_dropFileList.empty()) {
        if (!m_pRichEdit->IsEnableDropFile()) {
            //File drag-and-drop is not supported
            return hr;
        }
        //File drag-and-drop is supported; check whether the filter criteria are met
        std::string fileTypes = m_pRichEdit->GetDropFileTypes();
        if (!ControlDropTargetUtils::IsFilteredFileTypes(fileTypes, m_dropFileList)) {
            //File type does not satisfy the filter criteria
            return hr;
        }
        //File drag-and-drop is supported; return directly
        return S_OK;
    }

    UiPoint clientPt = pt;
    m_pRichEdit->ScreenToClient(clientPt);
    if (!CheckDropText(clientPt)) {
        //Text drop operation: validate (for example, reject the drop if the drop point is within the selected text being dragged)
        setNoDropEffect();
        return hr;
    }

    if (!m_pRichEdit->IsFocused()) {
        //Must be set as the focused control; otherwise CharFromPos will fail
        m_pRichEdit->SetFocus();
    }
    int32_t pos = m_pRichEdit->CharFromPos(clientPt);
    if (pos >= 0) {
        //clientPt is in window coordinates; call SetCaretPos(x, y) directly (it converts coordinates internally and handles soft-wrapped line ends)
        m_pRichEdit->SetCaretPos(clientPt.x, clientPt.y);
        m_pRichEdit->ShowCaret(true);

        //Check whether scrolling is needed
        CheckTextScroll(clientPt);

        if (pdwEffect != nullptr) {
            //Operation: copy when Control is held, otherwise move
            if (grfKeyState & MK_CONTROL) {
                *pdwEffect = DROPEFFECT_COPY;
            }
            else {
                *pdwEffect = DROPEFFECT_MOVE;
            }
        }
        return S_OK;
    }
    setNoDropEffect();
    return hr;
}

int32_t RichEditDropTarget_Windows::DragLeave(void)
{
    if (m_pRichEdit != nullptr) {
        //When the drag is canceled, restore the original scroll position
        m_pRichEdit->SetSel(m_nStartChar, m_nEndChar);
        m_pRichEdit->SetScrollPos(m_scrollPos);
    }
    ClearDragStatus();
    return S_OK;
}

int32_t RichEditDropTarget_Windows::Drop(void* pDataObj, uint32_t grfKeyState, const UiPoint& pt, uint32_t* pdwEffect)
{
    //When text insertion is not completed, the drop effect must be set to "none": otherwise OLE reuses the previous drop effect (such as DROPEFFECT_MOVE),
    //causing the drag source to treat it as a move and delete the original text (text loss)
    auto setNoDropEffect = [pdwEffect]() {
        if (pdwEffect != nullptr) {
            *pdwEffect = DROPEFFECT_NONE;
        }
    };

    ASSERT(m_pDataObj == pDataObj);
    if (m_pDataObj != pDataObj) {
        setNoDropEffect();
        return S_FALSE;
    }

    HRESULT hr = S_FALSE;
    if ((m_pRichEdit == nullptr) || m_pRichEdit->IsReadOnly() || !m_pRichEdit->IsEnabled() || m_pRichEdit->IsPasswordMode()) {
        ClearDragStatus();
        setNoDropEffect();
        return hr;
    }
    if (m_dropFileList.empty() && m_dropTextList.empty()) {
        ClearDragStatus();
        setNoDropEffect();
        return hr;
    }

    if (!m_dropFileList.empty()) {
        //File drop operation
        if (!m_pRichEdit->IsEnableDropFile()) {
            ClearDragStatus();
            setNoDropEffect();
			//File drag-and-drop is not supported
            return hr;
        }
        //File drag-and-drop is supported; check whether the filter criteria are met
        std::string fileTypes = m_pRichEdit->GetDropFileTypes();
        if (!ControlDropTargetUtils::IsFilteredFileTypes(fileTypes, m_dropFileList)) {
            ClearDragStatus();
            setNoDropEffect();
			//File type does not satisfy the filter criteria
            return hr;
        }

        //Remove unsupported files
        std::vector<std::string> filteredFileList = m_dropFileList;
        ControlDropTargetUtils::RemoveUnsupportedFiles(filteredFileList, fileTypes);
        if (filteredFileList.empty()) {
            ClearDragStatus();
            setNoDropEffect();
            return hr;
        }

        ControlDropData_Windows data;
        data.m_pDataObj = m_pDataObj;
        data.m_ptClientX = 0;
        data.m_ptClientY = 0;
        data.m_dwEffect = (pdwEffect != nullptr) ? *pdwEffect : 0;
        data.m_hResult = S_OK;
        data.m_bHandled = false;
        data.m_fileList = filteredFileList;

        EventArgs msg;
        msg.SetSender(m_pRichEdit);
        msg.eventType = EventType::kEventDropData;
        msg.vkCode = VirtualKeyCode::kVK_None;
        msg.wParam = kControlDropTypeWindows;
        msg.lParam = (LPARAM)&data;
        msg.modifierKey = 0;
        msg.eventData = 0;

        m_pRichEdit->SendEventMsg(msg);
        if (pdwEffect != nullptr) {
            *pdwEffect = data.m_dwEffect;
        }
        ClearDragStatus();
        return data.m_hResult;
    }

    UiPoint clientPt = pt;
    m_pRichEdit->ScreenToClient(clientPt);
    if (!CheckDropText(clientPt)) {
        //Validate the dropped text (for example, reject the drop if the drop point is within the selected text being dragged)
        ClearDragStatus();
        setNoDropEffect();
        return hr;
    }

    int32_t nDropPos = m_pRichEdit->CharFromPos(clientPt);
    uint32_t dwEffect = DROPEFFECT_NONE;
    if ((nDropPos >= 0) && !m_dropTextList.empty()) {
        std::string dropText;
        for (size_t i = 0; i < m_dropTextList.size(); ++i) {
            if (i > 0) {
                dropText += ("\n");
            }
            dropText += m_dropTextList[i];
        }
        m_pRichEdit->SetDropTextPosition(nDropPos);
        m_pRichEdit->SetSel(nDropPos, nDropPos);
        m_pRichEdit->ReplaceSel(dropText, true);
        hr = S_OK;

        //Operation: copy when Control is held, otherwise move
        if (grfKeyState & MK_CONTROL) {
            dwEffect = DROPEFFECT_COPY;
        }
        else {
            dwEffect = DROPEFFECT_MOVE;
        }
    }
    if (pdwEffect != nullptr) {
        *pdwEffect = dwEffect;
    }
    ClearDragStatus();
    return hr;
}

bool RichEditDropTarget_Windows::CheckDropText(const UiPoint& clientPt) const
{
    RichEditDropTargetHelper dropTargetHelper(m_pRichEdit, m_dropTextList);
    return dropTargetHelper.CheckDropText(clientPt);
}

void RichEditDropTarget_Windows::CheckTextScroll(const UiPoint& clientPt)
{
    RichEditDropTargetHelper dropTargetHelper(m_pRichEdit, m_dropTextList);
    dropTargetHelper.CheckTextScroll(clientPt);
}

} // namespace ui

#endif // defined (DUI_BUILD_FOR_WIN) && !defined (DUI_BUILD_FOR_SDL)
