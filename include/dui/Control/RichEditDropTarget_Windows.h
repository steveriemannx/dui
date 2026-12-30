#if !defined(UI_CONTROL_RICHEDIT_DROP_TARGET_WINDOWS_H_)
#define UI_CONTROL_RICHEDIT_DROP_TARGET_WINDOWS_H_

#include "dui/Core/ControlDropTarget.h"

#if defined(DUI_BUILD_FOR_WIN)

#include <cstddef>
#include <objidl.h>

namespace ui
{

class RichEdit2;

/**
 * @brief Drop target class for the RichEdit control (Windows platform)
 * @details Implements text and file drag-and-drop on Windows, supporting:
 *          - Text drag-and-drop: single-line/multi-line mode checks, numeric mode checks, restricted-character checks
 *          - File drag-and-drop: file type filtering
 *          - Cursor following: the cursor follows the mouse position during drag-and-drop
 *          - Auto-scroll: automatically scrolls the view when the drop position approaches the edit box edge
 */
class RichEditDropTarget_Windows : public ControlDropTarget_Windows
{
public:
    /** Constructor
     * @param [in] pRichEdit Pointer to the associated RichEdit2 control
     */
    explicit RichEditDropTarget_Windows(RichEdit2* pRichEdit);

    /** Destructor
     * @note Cleans up drag-and-drop state
     */
    virtual ~RichEditDropTarget_Windows() override;

public:
    /** IDropTarget::DragEnter
     * @param [in] pDataObj Data object pointer
     * @param [in] grfKeyState Keyboard state
     * @param [in] pt Screen coordinates
     * @param [out] pdwEffect Drop effect
     * @return Returns S_OK on success, S_FALSE on failure
     */
    virtual int32_t DragEnter(void* pDataObj, uint32_t grfKeyState, const UiPoint& pt, uint32_t* pdwEffect) override;

    /** IDropTarget::DragOver
     * @param [in] grfKeyState Keyboard state
     * @param [in] pt Screen coordinates
     * @param [out] pdwEffect Drop effect
     * @return Returns S_OK on success, S_FALSE on failure
     * @note Updates the cursor position based on the drop position and checks whether auto-scroll is needed
     */
    virtual int32_t DragOver(uint32_t grfKeyState, const UiPoint& pt, uint32_t* pdwEffect) override;

    /** IDropTarget::DragLeave
     * @return Returns S_OK on success
     * @note Restores the original selection state when the drag leaves
     */
    virtual int32_t DragLeave(void) override;

    /** IDropTarget::Drop
     * @param [in] pDataObj Data object pointer
     * @param [in] grfKeyState Keyboard state
     * @param [in] pt Screen coordinates
     * @param [out] pdwEffect Drop effect
     * @return Returns S_OK on success, S_FALSE on failure
     */
    virtual int32_t Drop(void* pDataObj, uint32_t grfKeyState, const UiPoint& pt, uint32_t* pdwEffect) override;

private:
    /** Cleans up drag-and-drop state
     */
    void ClearDragStatus();

    /** Checks whether text satisfies the drop conditions
     * @param [in] clientPt Client-area coordinates
     * @return Returns true if the text is valid, otherwise false
     * @note Checks single-line/multi-line mode, numeric mode, restricted characters, etc.
     */
    bool CheckDropText(const UiPoint& clientPt) const;

    /** Checks whether the view needs to scroll and scrolls as needed
     * @param [in] clientPt Client-area coordinates
     */
    void CheckTextScroll(const UiPoint& clientPt);

private:
    /** RAII holder for the dragged IDataObject reference.
     *  Keeps the legacy single-pointer storage and void* conversion contract used
     *  by RichEditDropTarget_Windows.cpp, while guaranteeing Release on destruction.
     */
    class OwnedDataObject
    {
    public:
        OwnedDataObject() = default;
        OwnedDataObject(std::nullptr_t) {}
        OwnedDataObject(const OwnedDataObject&) = delete;
        OwnedDataObject& operator=(const OwnedDataObject&) = delete;

        ~OwnedDataObject()
        {
            if (m_pDataObject != nullptr) {
                m_pDataObject->Release();
            }
        }

        OwnedDataObject& operator=(std::nullptr_t)
        {
            //Legacy ClearDragStatus releases the reference explicitly before clearing.
            m_pDataObject = nullptr;
            return *this;
        }

        OwnedDataObject& operator=(void* pDataObject)
        {
            IDataObject* pNewDataObject = static_cast<IDataObject*>(pDataObject);
            if (m_pDataObject != pNewDataObject) {
                if (m_pDataObject != nullptr) {
                    m_pDataObject->Release();
                }
                m_pDataObject = pNewDataObject;
            }
            return *this;
        }

        operator IDataObject*() const
        {
            return m_pDataObject;
        }

    private:
        IDataObject* m_pDataObject = nullptr;
    };

    /** Pointer to the associated RichEdit2 control (non-owning; owned by the control tree)
    */
    RichEdit2* m_pRichEdit;

    /** Owned IDataObject reference for the active drag operation
    */
    OwnedDataObject m_pDataObj;

    /** List of dropped text items
    */
    std::vector<std::string> m_dropTextList;

    /** List of dropped files
    */
    std::vector<std::string> m_dropFileList;

    /** Selection start position before drag-and-drop began
    */
    int32_t m_nStartChar;

    /** Selection end position before drag-and-drop began
    */
    int32_t m_nEndChar;

    /** Scroll position before drag-and-drop began
    */
    UiSize64 m_scrollPos;
};

} // namespace ui

#endif
#endif
