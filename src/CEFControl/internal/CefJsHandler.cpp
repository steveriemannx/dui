#include "dui/CEFControl/internal/CefJsHandler.h"

#ifdef DUI_BUILD_FOR_CEF

#include "dui/CEFControl/internal/CefIPCStringDefs.h"
#include "dui/CEFControl/internal/CefJSBridge.h"
#include "dui/Utils/StringUtil.h"

namespace ui
{

bool CefJSHandler::Execute(const CefString& name, CefRefPtr<CefV8Value> /*object*/, const CefV8ValueList& arguments, CefRefPtr<CefV8Value>& /*retval*/, CefString& exception)
{
    // When the "NimCefWebFunction" function is called in the Web, execution reaches here, and the parameters are saved and forwarded to the Browser process
    // The CefBrowserHandler class in the Browser process receives this message by handling the kJsCallbackMessage in the OnProcessMessageReceived interface

    if (arguments.size() < 2) {
        exception = "Invalid arguments.";
        return false;
    }

    CefRefPtr<CefV8Context> context = CefV8Context::GetCurrentContext();
    if (context == nullptr) {
        return false;
    }

    CefRefPtr<CefFrame> frame = context->GetFrame();
    if (frame == nullptr) {
        return false;
    }

    CefRefPtr<CefBrowser> browser = context->GetBrowser();
    if (browser == nullptr) {
        return false;
    }

    int64_t browserId = browser->GetIdentifier();
#if CEF_VERSION_MAJOR <= 109
    //CEF 109 version
    CefString frameId = CefJSBridge::Int64ToCefString(frame->GetIdentifier());
#else
    //CEF newer versions
    CefString frameId = frame->GetIdentifier();
#endif
    (void)browserId;
    (void)frameId;

    //参数个数校验：后续逻辑至少需要访问arguments[0]和arguments[1]，参数不足时直接返回，避免越界访问
    if (arguments.size() < 2) {
        exception = "Invalid arguments.";
        return false;
    }

    if (name == "call") {
        // Calls without an argument list are allowed; the second argument is the callback
        // If an argument list is passed, the callback is the third argument
        CefString function_name = arguments[0]->GetStringValue();
        CefString params = "{}";
        CefRefPtr<CefV8Value> callback;
        if (arguments[0]->IsString() && arguments[1]->IsFunction()) {
            callback = arguments[1];
        }
        else if ((arguments.size() >= 3) && arguments[0]->IsString() && arguments[1]->IsString() && arguments[2]->IsFunction()) {
            params = arguments[1]->GetStringValue();
            callback = arguments[2];
        }
        else {
            exception = "Invalid arguments.";
            return false;
        }

        // Execute the C++ method
        if (!m_jsBridge->CallCppFunction(function_name, params, callback)) {
            exception = ui::StringUtil::Printf("Failed to call function %s.", function_name.c_str()).c_str();
            return false;
        }
        return true;
    }
    else if (name == "register") {
        if (arguments[0]->IsString() && arguments[1]->IsFunction())
        {
            std::string function_name = arguments[0]->GetStringValue();
            CefRefPtr<CefV8Value> callback = arguments[1];
            if (!m_jsBridge->RegisterJSFunc(function_name, callback)) {
                exception = "Failed to register function.";
                return false;
            }
            return true;
        }
        else {
            exception = "Invalid arguments.";
            return false;
        }
    }

    return false;
}

} //namespace ui

#endif //DUI_BUILD_FOR_CEF
