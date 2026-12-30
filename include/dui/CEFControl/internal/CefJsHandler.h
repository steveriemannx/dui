/**@brief Defines a JsHandler class for interaction between C++ and JS
 * @copyright (c) 2016, NetEase Inc. All rights reserved
 * @author Redrain
 * @date 2016/7/19
 */

#ifndef UI_CEF_CONTROL_JS_HANDLER_H_
#define UI_CEF_CONTROL_JS_HANDLER_H_

#include "dui/dui_config.h"

#ifdef DUI_BUILD_FOR_CEF

#include "dui/CEFControl/internal/CefJSBridge.h"

namespace ui
{
    
/** JS function handler for interaction between C++ and JS (corresponds to the CefV8Handler interface)
*   When a web page calls a registered C++ function, execution enters this class's Execute function,
*   and this class forwards the function name and arguments to CefBrowserHandler in the Browser process for handling.
*/
class CefJSHandler : public CefV8Handler
{
public:
    CefJSHandler() {}

    /** Execute a C++ function called from a web page
    * @param [in] name Name of the called function
    * @param [in] object Object to which the function belongs (currently unused by this implementation)
    * @param [in] arguments List of arguments passed in the call
    * @param [out] retval Function return value (currently unused by this implementation)
    * @param [out] exception Exception information returned when execution fails
    * @return Returns true if execution succeeded, false if execution failed
    */
    virtual bool Execute(const CefString& name, CefRefPtr<CefV8Value> object, const CefV8ValueList& arguments, CefRefPtr<CefV8Value>& retval, CefString& exception) override;

    /** Associate the JS bridge interface
    * @param [in] js_bridge JS bridge interface
    */
    void AttachJSBridge(std::shared_ptr<CefJSBridge> js_bridge) { m_jsBridge = js_bridge; }

    // CEF reference counting macro implementation
    IMPLEMENT_REFCOUNTING(CefJSHandler);

private:
    std::shared_ptr<CefJSBridge> m_jsBridge;
};
}

#endif //DUI_BUILD_FOR_CEF

#endif //UI_CEF_CONTROL_JS_HANDLER_H_
