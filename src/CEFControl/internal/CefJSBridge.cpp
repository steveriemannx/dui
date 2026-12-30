#include "include/dui/CEFControl/internal/CefJSBridge.h"

#ifdef DUI_BUILD_FOR_CEF

#include "include/dui/CEFControl/internal/CefIPCStringDefs.h"
#include "dui/Core/GlobalManager.h"
#include "dui/Utils/StringUtil.h"

namespace ui {

CefJSBridge::CefJSBridge()
{
}

CefJSBridge::~CefJSBridge()
{
    m_renderRegisteredFunctions.ClearAllJsFunctions();
    m_browserRegisteredFunctions.ClearAllCppFunctions();
}

bool CefJSBridge::CallCppFunction(const CefString& function_name, const CefString& params, CefRefPtr<CefV8Value> callback)
{
    auto it = m_renderCallbackMap.find(m_jsCallbackId);
    if (it == m_renderCallbackMap.cend()) {
        CefRefPtr<CefV8Context> context = CefV8Context::GetCurrentContext();
        if (context == nullptr) {
            //Without a valid V8 context the callback cannot be invoked; return failure directly
            return false;
        }
        CefRefPtr<CefProcessMessage> message = CefProcessMessage::Create(kCallCppFunctionMessage);

        message->GetArgumentList()->SetString(0, function_name);
        message->GetArgumentList()->SetString(1, params);
        message->GetArgumentList()->SetInt(2, m_jsCallbackId);

        m_renderCallbackMap.emplace(m_jsCallbackId++, std::make_pair(context, callback));

        // Send the message to the browser process
        CefRefPtr<CefFrame> frame = context->GetFrame();
        if (frame != nullptr) {
            frame->SendProcessMessage(PID_BROWSER, message);
        }
        return true;
    }

    return false;
}

void CefJSBridge::RemoveCallbackFuncWithFrame(CefRefPtr<CefFrame> frame)
{
    if (!m_renderCallbackMap.empty()) {
        CefRefPtr<CefV8Context> frameContext = (frame != nullptr) ? frame->GetV8Context() : nullptr;
        if (frameContext == nullptr) {
            return;
        }
        for (auto it = m_renderCallbackMap.begin(); it != m_renderCallbackMap.end();)  {
            if ((it->second.first != nullptr) && it->second.first->IsSame(frameContext)) {
                it = m_renderCallbackMap.erase(it);
            }
            else {
                ++it;
            }
        }
    }
}

bool CefJSBridge::ExecuteJSCallbackFunc(int js_callback_id, bool has_error, const CefString& json_result)
{
    auto it = m_renderCallbackMap.find(js_callback_id);
    if (it != m_renderCallbackMap.cend()) {
        auto context = it->second.first;
        auto callback = it->second.second;

        if (context.get() && callback.get()) {
            context->Enter();

            CefV8ValueList arguments;

            // The first argument indicates whether the function execution succeeded
            arguments.push_back(CefV8Value::CreateBool(has_error));

            // The second argument carries the data returned after function execution
            CefV8ValueList json_parse_args;
            json_parse_args.push_back(CefV8Value::CreateString(json_result));
            CefRefPtr<CefV8Value> json_object;
            CefRefPtr<CefV8Value> json_global = context->GetGlobal();
            if (json_global != nullptr) {
                CefRefPtr<CefV8Value> json = json_global->GetValue("JSON");
                if (json != nullptr) {
                    CefRefPtr<CefV8Value> json_parse = json->GetValue("parse");
                    if (json_parse != nullptr) {
                        json_object = json_parse->ExecuteFunction(nullptr, json_parse_args);
                    }
                }
            }
            if (json_object == nullptr) {
                //If JSON parsing fails, pass null to avoid passing an empty object into V8 and causing an exception
                json_object = CefV8Value::CreateNull();
            }
            arguments.push_back(json_object);

            // Execute the JS method
            CefRefPtr<CefV8Value> retval = callback->ExecuteFunction(nullptr, arguments);
            if (retval.get()) {
                if (retval->IsBool()) {
                    retval->GetBoolValue();
                }
            }

            context->Exit();

            // Remove the callback cache entry from the map
            m_renderCallbackMap.erase(js_callback_id);
            return true;
        }
        else {
            return false;
        }
    }
    return false;
}

bool CefJSBridge::RegisterJSFunc(const CefString& function_name, CefRefPtr<CefV8Value> function, bool replace/* = false*/)
{
    CefRefPtr<CefV8Context> context = CefV8Context::GetCurrentContext();
    ASSERT(context != nullptr);
    if (context == nullptr) {
        return false;
    }
    CefRefPtr<CefFrame> frame = context->GetFrame();
    ASSERT(frame != nullptr);
    if (frame == nullptr) {
        return false;
    }
#if CEF_VERSION_MAJOR <= 109
    //CEF 109 version
    CefString frameId = CefJSBridge::Int64ToCefString(frame->GetIdentifier());
#else
    //Newer CEF versions
    CefString frameId = frame->GetIdentifier();
#endif

    return m_renderRegisteredFunctions.AddJsFunction(function_name, frameId, function, replace);
}

void CefJSBridge::UnRegisterJSFunc(const CefString& function_name, CefRefPtr<CefFrame> frame)
{
    ASSERT(frame != nullptr);
    if (frame == nullptr) {
        return;
    }
#if CEF_VERSION_MAJOR <= 109
    //CEF 109 version
    CefString frameId = CefJSBridge::Int64ToCefString(frame->GetIdentifier());
#else
    //Newer CEF versions
    CefString frameId = frame->GetIdentifier();
#endif
    m_renderRegisteredFunctions.RemoveJsFunction(function_name, frameId);
}

void CefJSBridge::UnRegisterJSFuncWithFrame(CefRefPtr<CefFrame> frame)
{
    m_renderRegisteredFunctions.RemoveJsFunctionByFrame(frame);
}

bool CefJSBridge::ExecuteJSFunc(const CefString& function_name, const CefString& json_params, CefRefPtr<CefFrame> frame, int cpp_callback_id)
{
    ASSERT(frame != nullptr);
    if (frame == nullptr) {
        return false;
    }
#if CEF_VERSION_MAJOR <= 109
    //CEF 109 version
    CefString frameId = CefJSBridge::Int64ToCefString(frame->GetIdentifier());
#else
    //Newer CEF versions
    CefString frameId = frame->GetIdentifier();
#endif
    CefRefPtr<CefV8Value> function = m_renderRegisteredFunctions.FindJsFunction(function_name, frameId);
    if (function != nullptr) {
        auto context = frame->GetV8Context();
        if (context.get() != nullptr) {
            context->Enter();

            CefV8ValueList arguments;

            // Convert the JSON passed from C++ into an Object
            CefRefPtr<CefV8Value> json_parse;
            CefRefPtr<CefV8Value> json_stringify;
            CefRefPtr<CefV8Value> json_global = context->GetGlobal();
            if (json_global != nullptr) {
                CefRefPtr<CefV8Value> json = json_global->GetValue("JSON");
                if (json != nullptr) {
                    json_parse = json->GetValue("parse");
                    json_stringify = json->GetValue("stringify");
                }
            }
            CefRefPtr<CefV8Value> json_object_args;
            if (json_parse != nullptr) {
                CefV8ValueList json_parse_args;
                json_parse_args.push_back(CefV8Value::CreateString(json_params));
                json_object_args = json_parse->ExecuteFunction(nullptr, json_parse_args);
            }
            if (json_object_args == nullptr) {
                //If JSON parsing fails, pass null to avoid passing an empty object into V8 and causing an exception
                json_object_args = CefV8Value::CreateNull();
            }
            arguments.push_back(json_object_args);

            // Execute the callback function
            CefRefPtr<CefV8Value> retval = function->ExecuteFunction(nullptr, arguments);
            if ((retval.get() != nullptr) && retval->IsObject() && (json_stringify != nullptr)) {
                // Reply with the return value from the JS call
                CefV8ValueList json_stringify_args;
                json_stringify_args.push_back(retval);
                CefRefPtr<CefV8Value> json_string = json_stringify->ExecuteFunction(nullptr, json_stringify_args);
                if (json_string.get() != nullptr) {
                    //Note: GetStringValue() involves string conversion; call it only once
                    CefString str = json_string->GetStringValue();

                    CefRefPtr<CefProcessMessage> message = CefProcessMessage::Create(kExecuteCppCallbackMessage);
                    CefRefPtr<CefListValue> args = message->GetArgumentList();
                    args->SetString(0, str);
                    args->SetInt(1, cpp_callback_id);

                    CefRefPtr<CefFrame> curFrame = context->GetFrame();
                    if (curFrame != nullptr) {
                        curFrame->SendProcessMessage(PID_BROWSER, message);
                    }
                }
            }

            context->Exit();

            return true;
        }

        return false;
    }

    return false;
}

bool CefJSBridge::CallJSFunction(const CefString& js_function_name, const CefString& params, CefRefPtr<CefFrame> frame, CallJsFunctionCallback callback)
{
    if (!frame.get()) {
        return false;
    }

    auto it = m_browserCallbackMap.find(m_cppCallbackId);
    if (it == m_browserCallbackMap.cend()) {
        m_browserCallbackMap.emplace(m_cppCallbackId, callback);
        // Send a message to the renderer to execute a js function
        CefRefPtr<CefProcessMessage> message = CefProcessMessage::Create(kCallJsFunctionMessage);
        CefRefPtr<CefListValue> args = message->GetArgumentList();
        args->SetString(0, js_function_name);
        args->SetString(1, params);
        args->SetInt(2, m_cppCallbackId++);
#if CEF_VERSION_MAJOR <= 109
        //CEF 109 version
        CefString frameId = CefJSBridge::Int64ToCefString(frame->GetIdentifier());
#else
        //Newer CEF versions
        CefString frameId = frame->GetIdentifier();
#endif
        args->SetString(3, frameId);

        frame->SendProcessMessage(PID_RENDERER, message);

        return true;
    }

    return false;
}

bool CefJSBridge::ExecuteCppCallbackFunc(int cpp_callback_id, const CefString& json_string)
{
    auto it = m_browserCallbackMap.find(cpp_callback_id);
    if (it != m_browserCallbackMap.cend()) {
        auto callback = it->second;
        if (callback) {
            std::weak_ptr<WeakFlag> weakFlag = GetWeakFlag();
            ui::GlobalManager::Instance().Thread().PostTask(ui::kThreadUI, [callback, json_string, weakFlag]() {
                if (!weakFlag.expired()) {
                    callback(json_string);
                }
            });
        }
        
        // Remove from the cache after execution completes
        m_browserCallbackMap.erase(cpp_callback_id);
    }
    return false;
}

bool CefJSBridge::RegisterCppFunc(const CefString& function_name, CppFunction function, CefRefPtr<CefBrowser> browser, bool replace /*= false*/)
{
    int64_t browser_id = browser ? browser->GetIdentifier() : -1;
    return m_browserRegisteredFunctions.AddCppFunction(function_name, browser_id, function, replace);
}

void CefJSBridge::UnRegisterCppFunc(const CefString& function_name, CefRefPtr<CefBrowser> browser)
{
    int64_t browser_id = browser ? browser->GetIdentifier() : -1;
    m_browserRegisteredFunctions.RemoveCppFunction(function_name, browser_id);
}

bool CefJSBridge::ExecuteCppFunc(const CefString& function_name, const CefString& params, int js_callback_id, CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame)
{
    if ((frame == nullptr) && (browser != nullptr)) {
        frame = browser->GetMainFrame();
    }
    CefRefPtr<CefProcessMessage> message = CefProcessMessage::Create(kExecuteJsCallbackMessage);
    CefRefPtr<CefListValue> args = message->GetArgumentList();

    int64_t browser_id = browser ? browser->GetIdentifier() : -1;
    CppFunction function = m_browserRegisteredFunctions.FindCppFunction(function_name, browser_id);// Browser-specific function
    if ((function == nullptr) && (browser_id != -1)) {
        function = m_browserRegisteredFunctions.FindCppFunction(function_name, -1);// Global function
    }
    if (function != nullptr) {
        std::weak_ptr<WeakFlag> weakFlag = GetWeakFlag();
        ui::GlobalManager::Instance().Thread().PostTask(ui::kThreadUI, [function, params, weakFlag, args, frame, message, js_callback_id]() {
            if (weakFlag.expired()) {
                return;
            }
            function(params, [weakFlag, args, frame, message, js_callback_id](bool has_error, const std::string& json_result) {
                if (weakFlag.expired()) {
                    return;
                }
                args->SetInt(0, js_callback_id);
                args->SetBool(1, has_error);
                args->SetString(2, json_result);
                if (frame != nullptr) {
                    frame->SendProcessMessage(PID_RENDERER, message);
                }                
            });
        });
        return true;
    }
    else {
        args->SetInt(0, js_callback_id);
        args->SetBool(1, true);// true indicates an error
        args->SetString(2, R"({"message":"Function does not exist."})");
        if (frame != nullptr) {
            frame->SendProcessMessage(PID_RENDERER, message);
        }
        return false;
    }
}

CefString CefJSBridge::Int64ToCefString(int64_t nValue)
{
    std::string str = StringUtil::Int64ToString(nValue);
    return CefString(str);
}

} //namespace ui

#endif //DUI_BUILD_FOR_CEF
