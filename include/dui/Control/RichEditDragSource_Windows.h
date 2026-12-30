#ifndef UI_CONTROL_RICHEDIT_DRAG_SOURCE_WINDOWS_H_
#define UI_CONTROL_RICHEDIT_DRAG_SOURCE_WINDOWS_H_

#include "dui/Core/UiTypes.h"

#if defined(DUI_BUILD_FOR_WIN)

#include <objidl.h>

namespace ui
{

class RichEdit2;

/** Drag source class for the RichEdit control (Windows platform), main features:
 *  1. Implements the IDropSource interface to support dragging text out of RichEdit controls
 */
class RichEditDragSource_Windows : public IDropSource
{
public:
    /** Create a drag source object
     * @return Returns a pointer to the newly created drag source object
     */
    static RichEditDragSource_Windows* Create();

    /** Constructor
     * @param [in] pRichEdit Associated RichEdit2 control pointer
     */
    explicit RichEditDragSource_Windows(RichEdit2* pRichEdit);

    // IUnknown interface implementation
    /// Override parent class methods to provide customized behavior; refer to the parent class declarations
    HRESULT __stdcall QueryInterface(REFIID iid, void** object) override;
    ULONG __stdcall AddRef() override;
    ULONG __stdcall Release() override;

    // IDropSource interface implementation
    /** Provide feedback
     * @param [in] dwEffect Drag-and-drop effect
     * @return Returns DRAGDROP_S_USEDEFAULTCURSORS to use default cursors
     */
    HRESULT __stdcall GiveFeedback(DWORD dwEffect) override;

    /** Query whether to continue dragging
     * @param [in] fEscapePressed Whether the ESC key is pressed
     * @param [in] grfKeyState Keyboard state
     * @return Returns S_OK to continue dragging, DRAGDROP_S_CANCEL to cancel dragging, DRAGDROP_S_DROP to perform drop
     */
    HRESULT __stdcall QueryContinueDrag(BOOL fEscapePressed, DWORD grfKeyState) override;

    /** Whether the Ctrl key was held when the drag ended (mouse released)
     * @return Returns true if Ctrl was held
     * @note On some platforms the drop target always returns DROPEFFECT_COPY to OLE,
     *       so the drag source needs this state to distinguish "copy" from "move"
     */
    bool IsCtrlPressedAtDrop() const;

private:
    RichEditDragSource_Windows();
    virtual ~RichEditDragSource_Windows() = default;

private:
    /** Associated RichEdit2 control pointer (non-owning; observed during the drag only) */
    RichEdit2* m_pRichEdit;

    /** Whether the Ctrl key was held when the drag ended (mouse released) */
    bool m_bCtrlPressedAtDrop;

    /** Reference count */
    ULONG m_refCount;
};

/** Drag data object class for the RichEdit control (Windows platform), main features:
 *  1. Implements the IDataObject interface to encapsulate dragged text data
 */
class RichEditDataObject_Windows : public IDataObject
{
public:
    /** Create a data object
     * @param [in] text Dragged text content
     * @return Returns a pointer to the newly created data object
     */
    static RichEditDataObject_Windows* Create(const std::wstring& text);

    /** Constructor
     * @param [in] text Dragged text content
     */
    explicit RichEditDataObject_Windows(const std::wstring& text);

    // IUnknown interface implementation
    /// Override parent class methods to provide customized behavior; refer to the parent class declarations
    HRESULT __stdcall QueryInterface(REFIID iid, void** object) override;
    ULONG __stdcall AddRef() override;
    ULONG __stdcall Release() override;

    // IDataObject interface implementation
    HRESULT __stdcall GetData(FORMATETC* pFormatEtc, STGMEDIUM* pMedium) override;
    HRESULT __stdcall GetDataHere(FORMATETC* pFormatEtc, STGMEDIUM* pMedium) override;
    HRESULT __stdcall QueryGetData(FORMATETC* pFormatEtc) override;
    HRESULT __stdcall GetCanonicalFormatEtc(FORMATETC* pFormatEtcIn, FORMATETC* pFormatEtcOut) override;
    HRESULT __stdcall SetData(FORMATETC* pFormatEtc, STGMEDIUM* pMedium, BOOL fRelease) override;
    HRESULT __stdcall EnumFormatEtc(DWORD dwDirection, IEnumFORMATETC** ppEnumFormatEtc) override;
    HRESULT __stdcall DAdvise(FORMATETC* pFormatEtc, DWORD advf, IAdviseSink* pAdvSink, DWORD* pdwConnection) override;
    HRESULT __stdcall DUnadvise(DWORD dwConnection) override;
    HRESULT __stdcall EnumDAdvise(IEnumSTATDATA** ppEnumAdvise) override;

private:
    RichEditDataObject_Windows();
    virtual ~RichEditDataObject_Windows();

    /** Look up a format index
     * @param [in] pFormatEtc Format description
     * @return Returns the format index, or -1 if not found
     */
    int LookupFormatEtc(FORMATETC* pFormatEtc);

    /** Duplicate global memory
     * @param [in] hMem Source memory handle
     * @return Returns the newly allocated memory handle
     */
    static HGLOBAL DupGlobalMem(HGLOBAL hMem);

private:
    /** Reference count */
    ULONG m_refCount;

    /** Number of formats */
    int m_nNumFormats;

    /** Format array (owned raw array; allocated new[] and manually released in the destructor.
     *  Migrate to an RAII array together with the matching destructor in RichEditDragSource_Windows.cpp)
     */
    FORMATETC* m_pFormatEtc;

    /** Storage medium array (owned raw array; allocated new[] and manually released in the destructor.
     *  Migrate to an RAII array together with the matching destructor in RichEditDragSource_Windows.cpp)
     */
    STGMEDIUM* m_pStgMedium;
};

/** Format enumerator class for the RichEdit control (Windows platform), main features:
 *  1. Implements the IEnumFORMATETC interface to enumerate supported clipboard formats
 */
class RichEditEnumFormatEtc_Windows : public IEnumFORMATETC
{
public:
    /** Create a format enumerator object
     * @param [in] cfmt Number of formats
     * @param [in] afmt Format array
     * @param [out] ppEnumFormatEtc Output enumerator object pointer
     * @return Returns S_OK on success
     */
    static HRESULT CreateEnumFormatEtc(UINT cfmt, FORMATETC* afmt, IEnumFORMATETC** ppEnumFormatEtc);

    /** Constructor
     * @param [in] pFormatEtc Format array
     * @param [in] nNumFormats Number of formats
     */
    RichEditEnumFormatEtc_Windows(FORMATETC* pFormatEtc, int nNumFormats);

    virtual ~RichEditEnumFormatEtc_Windows();

    // IUnknown interface implementation
    /// Override parent class methods to provide customized behavior; refer to the parent class declarations
    HRESULT __stdcall QueryInterface(REFIID iid, void** object) override;
    ULONG __stdcall AddRef() override;
    ULONG __stdcall Release() override;

    // IEnumFORMATETC interface implementation
    HRESULT __stdcall Next(ULONG celt, FORMATETC* pFormatEtc, ULONG* pceltFetched) override;
    HRESULT __stdcall Skip(ULONG celt) override;
    HRESULT __stdcall Reset() override;
    HRESULT __stdcall Clone(IEnumFORMATETC** ppEnumFormatEtc) override;

    /** Deep copy format descriptions
     * @param [out] dest Destination format
     * @param [in] source Source format
     */
    static void DeepCopyFormatEtc(FORMATETC* dest, FORMATETC* source);

private:
    RichEditEnumFormatEtc_Windows();

private:
    /** Reference count */
    ULONG m_refCount;

    /** Current index */
    ULONG m_nIndex;

    /** Number of formats */
    ULONG m_nNumFormats;

    /** Format array (owned raw array; allocated new[] and manually released in the destructor.
     *  Migrate to an RAII array together with the matching destructor in RichEditDragSource_Windows.cpp)
     */
    FORMATETC* m_pFormatEtc;
};

} // namespace ui

#endif // DUI_BUILD_FOR_WIN

#endif // UI_CONTROL_RICHEDIT_DRAG_SOURCE_WINDOWS_H_
