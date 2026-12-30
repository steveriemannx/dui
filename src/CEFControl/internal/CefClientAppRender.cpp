#include "include/dui/CEFControl/internal/CefClientApp.h"

#ifdef DUI_BUILD_FOR_CEF

#include "dui/CEFControl/internal/CefJsHandler.h"
#include "dui/CEFControl/internal/CefIPCStringDefs.h"
#include "dui/CEFControl/internal/CefJSBridge.h"
#include "dui/Utils/StringUtil.h"
#include <memory>

namespace ui
{
//////////////////////////////////////////////////////////////////////////////////////////

void CefClientApp::OnWebKitInitialized() 
{
    if (!m_renderJsBridge.get()) {
        m_renderJsBridge = std::make_shared<CefJSBridge>();
    }
#if CEF_VERSION_MAJOR <= 109
    /**
     * JavaScript extension code. Define a NimCefWebFunction object that provides a call method so the Web side can trigger native CefV8Handler processing code
     * param[in] functionName    Name of the C++ method to call
     * param[in] params            Parameters passed to the method; specified as an Object on the frontend, but converted to a string when forwarded to Native
     * param[in] callback        Callback function executed after the method runs
     * Frontend call example
     * NimCefWebHelper.call('showMessage', { message: 'Hello C++' }, (arguments) => {
     *    console.log(arguments)
     * })
     */
    std::string extensionCode = R"(
        var NimCefWebInstance = {};
        (() => {
            NimCefWebInstance.call = (functionName, arg1, arg2) => {
                if (typeof arg1 === 'function') {
                    native function call(functionName, arg1);
                    return call(functionName, arg1);
                } else {
                    const jsonString = JSON.stringify(arg1);
                    native function call(functionName, jsonString, arg2);
                    return call(functionName, jsonString, arg2);
                }
            };
            NimCefWebInstance.register = (functionName, callback) => {
                native function register(functionName, callback);
                return register(functionName, callback);
            };
        })();
    )";
    CefRefPtr<CefJSHandler> handler = new CefJSHandler();
    handler->AttachJSBridge(m_renderJsBridge);
    CefRegisterExtension("v8/extern", extensionCode, handler);
#endif
}

void CefClientApp::OnBrowserCreated(CefRefPtr<CefBrowser> /*browser*/, CefRefPtr<CefDictionaryValue> /*extra_info*/)
{
    if (!m_renderJsBridge.get()) {
        m_renderJsBridge = std::make_shared<CefJSBridge>();
    }
}

void CefClientApp::OnBrowserDestroyed(CefRefPtr<CefBrowser> /*browser*/) 
{
}

CefRefPtr<CefLoadHandler> CefClientApp::GetLoadHandler()
{
    return nullptr;
}

void CefClientApp::OnContextCreated(CefRefPtr<CefBrowser> /*browser*/,
                                    CefRefPtr<CefFrame> /*frame*/,
                                    CefRefPtr<CefV8Context> context)
{
#if CEF_VERSION_MAJOR > 109
    // Starting with CEF 156 (API 15400), CefRegisterExtension was removed: instead, bind the native
    // functions (call/register) in each V8 context, then inject NimCefWebInstance wrapper code
    // equivalent to the original extension, keeping the Web-side calling convention unchanged.
    if (context == nullptr) {
        return;
    }
    CefRefPtr<CefV8Value> global = context->GetGlobal();
    if (global == nullptr) {
        return;
    }
    if (!m_renderJsBridge.get()) {
        m_renderJsBridge = std::make_shared<CefJSBridge>();
    }
    CefRefPtr<CefJSHandler> handler = new CefJSHandler();
    handler->AttachJSBridge(m_renderJsBridge);

    global->SetValue("__nimCefNativeCall",
                     CefV8Value::CreateFunction("call", handler),
                     V8_PROPERTY_ATTRIBUTE_DONTENUM);
    global->SetValue("__nimCefNativeRegister",
                     CefV8Value::CreateFunction("register", handler),
                     V8_PROPERTY_ATTRIBUTE_DONTENUM);

    std::string extensionCode = R"(
        var NimCefWebInstance = {};
        (() => {
            NimCefWebInstance.call = (functionName, arg1, arg2) => {
                if (typeof arg1 === 'function') {
                    return __nimCefNativeCall(functionName, arg1);
                } else {
                    const jsonString = JSON.stringify(arg1);
                    return __nimCefNativeCall(functionName, jsonString, arg2);
                }
            };
            NimCefWebInstance.register = (functionName, callback) => {
                return __nimCefNativeRegister(functionName, callback);
            };
        })();
    )";
    CefRefPtr<CefV8Value> retval;
    CefRefPtr<CefV8Exception> exception;
    context->Eval(extensionCode, CefString(), 0, retval, exception);
#else
    (void)context;
#endif
}

void CefClientApp::OnContextReleased(CefRefPtr<CefBrowser> /*browser*/, CefRefPtr<CefFrame> frame, CefRefPtr<CefV8Context> /*context*/)
{
    if (m_renderJsBridge != nullptr) {
        m_renderJsBridge->RemoveCallbackFuncWithFrame(frame);
        m_renderJsBridge->UnRegisterJSFuncWithFrame(frame);
    }
}

void CefClientApp::OnUncaughtException(CefRefPtr<CefBrowser> /*browser*/,
                                       CefRefPtr<CefFrame> /*frame*/,
                                       CefRefPtr<CefV8Context> /*context*/,
                                       CefRefPtr<CefV8Exception> /*exception*/,
                                       CefRefPtr<CefV8StackTrace> /*stackTrace*/)
{
}

void CefClientApp::OnFocusedNodeChanged(CefRefPtr<CefBrowser> /*browser*/,
                                        CefRefPtr<CefFrame> frame,
                                        CefRefPtr<CefDOMNode> node) 
{
    if (frame == nullptr){
        return;
    }
    CefDOMNode::Type type = (node != nullptr) ? node->GetType() : CefDOMNode::Type::DOM_NODE_TYPE_UNSUPPORTED;
    bool bText = (node != nullptr) ? node->IsText() : false;
    bool bEditable = (node != nullptr) ? node->IsEditable() : false;
    CefRect nodeRect = (node != nullptr) ? node->GetElementBounds() : CefRect();

    CefRefPtr<CefProcessMessage> message = CefProcessMessage::Create(kFocusedNodeChangedMessage);
    if (message != nullptr) {
        message->GetArgumentList()->SetInt(0, (int)type);
        message->GetArgumentList()->SetBool(1, bText);
        message->GetArgumentList()->SetBool(2, bEditable);

        message->GetArgumentList()->SetInt(3, nodeRect.x);
        message->GetArgumentList()->SetInt(4, nodeRect.y);
        message->GetArgumentList()->SetInt(5, nodeRect.width);
        message->GetArgumentList()->SetInt(6, nodeRect.height);

        frame->SendProcessMessage(PID_BROWSER, message);
    }
}

bool CefClientApp::OnProcessMessageReceived(CefRefPtr<CefBrowser> browser,
                                            CefRefPtr<CefFrame> /*frame*/,
                                            CefProcessId source_process,
                                            CefRefPtr<CefProcessMessage> message)
{
    (void)source_process;
    ASSERT(source_process == PID_BROWSER);
    ASSERT(message != nullptr);
    if (message == nullptr) {
        return false;
    }
    ASSERT(browser != nullptr);
    if (browser == nullptr) {
        return false;
    }

    // Received a message reply from the browser
    const CefString& message_name = message->GetName();
    if (message_name == kExecuteJsCallbackMessage) {
        int callback_id = message->GetArgumentList()->GetInt(0);
        bool has_error = message->GetArgumentList()->GetBool(1);
        CefString json_string = message->GetArgumentList()->GetString(2);

        // Pass the received parameters through the manager to the callback provided at call time
        m_renderJsBridge->ExecuteJSCallbackFunc(callback_id, has_error, json_string);
    }
    else if (message_name == kCallJsFunctionMessage) {
        CefString function_name = message->GetArgumentList()->GetString(0);
        CefString json_string = message->GetArgumentList()->GetString(1);
        int cpp_callback_id = message->GetArgumentList()->GetInt(2);
        CefString frame_id_string = message->GetArgumentList()->GetString(3);

        CefRefPtr<CefFrame> jsFrame;
        if (frame_id_string.empty()) {
            jsFrame = browser->GetMainFrame();
        }
        else {
#if CEF_VERSION_MAJOR <= 109
            //CEF 109 version
            jsFrame = browser->GetFrame(StringUtil::StringToInt64(frame_id_string.c_str()));
#else
            //Newer CEF versions
            jsFrame = browser->GetFrameByIdentifier(frame_id_string);
#endif
        }

        // Execute a previously registered JS method from C++
        // A frame_id less than 0 may mean the browser process's browser is invalid, so fetch a top-level frame to execute the code here to avoid errors
        m_renderJsBridge->ExecuteJSFunc(function_name, json_string, jsFrame, cpp_callback_id);
    }

    return false;
}
} //namespace ui

#endif //DUI_BUILD_FOR_CEF
