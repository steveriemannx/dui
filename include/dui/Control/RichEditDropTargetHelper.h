#ifndef UI_CONTROL_RICHEDIT_DROP_TARGET_HELPER_H_
#define UI_CONTROL_RICHEDIT_DROP_TARGET_HELPER_H_

#include "dui/Core/ControlDropTarget.h"

namespace ui
{

class RichEdit2;

/** Helper functions for the RichEdit control drop target class
 */
class RichEditDropTargetHelper
{
public:
    /** Constructor
     * @param [in] pRichEdit Pointer to the associated RichEdit2 control
     */
    explicit RichEditDropTargetHelper(RichEdit2* pRichEdit, const std::vector<std::string>& dropTextList);

public:
    /** Check whether the text meets the drop conditions
     * @param [in] clientPt Client-area coordinates
     * @return true if the text is valid, otherwise false
     * @note Checks single-line/multi-line mode, numeric mode, restricted characters, etc.
     */
    bool CheckDropText(const UiPoint& clientPt) const;

    /** Check whether the view needs to scroll and scroll on demand
     * @param [in] clientPt Client-area coordinates
     */
    void CheckTextScroll(const UiPoint& clientPt);

private:
    /** Pointer to the associated RichEdit2 control
    */
    RichEdit2* m_pRichEdit;

    /** List of dropped text
    */
    const std::vector<std::string>& m_dropTextList;
};

} // namespace ui

#endif // UI_CONTROL_RICHEDIT_DROP_TARGET_HELPER_H_
