#ifndef UI_CEF_CONTROL_CEF_JS_BRIDGE_H_
#define UI_CEF_CONTROL_CEF_JS_BRIDGE_H_

#include "dui/CEFControl/internal/CefRegisteredFunctions.h"
#include "dui/Core/Callback.h"

#ifdef DUI_BUILD_FOR_CEF

namespace ui
{

// JS-side callback table: key is the callback ID, value is the execution context and callback function
typedef std::map<int/* js_callback_id*/, std::pair<CefRefPtr<CefV8Context>/* context*/, CefRefPtr<CefV8Value>/* callback*/>> RenderCallbackMap;

// C++-side callback table: key is the callback ID, value is the callback function
typedef std::map<int/* cpp_callback_id*/, CallJsFunctionCallback/* callback*/> BrowserCallbackMap;

/** Bridge class for mutual calls between JS and C++
*   In the Render process it manages JS callback functions and registered C++ functions;
*   in the Browser process it manages C++ callback functions and registered JS functions.
*/
class CefJSBridge : public SupportWeakCallback
{
public:
    CefJSBridge();
    ~CefJSBridge();

// Used in the Render process
public:
    /** Executes a registered C++ method
     * @param [in] function_name Name of the function to call
     * @param [in] params JSON-formatted parameters passed to the function
     * @param [in] callback Result callback invoked after execution completes
     * @return true means the execution request was initiated successfully (not necessarily that execution succeeded; see the callback);
     *         false may mean the registered callback function ID already exists
     */
    bool CallCppFunction(const CefString& function_name, const CefString& params, CefRefPtr<CefV8Value> callback);

    /** Removes the specified callback function based on its context (triggered on page refresh)
     * @param [in] frame The current running frame
     */
    void RemoveCallbackFuncWithFrame(CefRefPtr<CefFrame> frame);

    /** Executes the specified callback function by ID
     * @param [in] js_callback_id The callback function ID
     * @param [in] has_error Whether an error occurred, corresponding to the first callback argument
     * @param [in] json_result If there is no error, returns JSON string data corresponding to the second callback argument
     * @return true if the callback function was executed successfully; false if the callback function does not exist
     *         or its required execution context no longer exists
     */
    bool ExecuteJSCallbackFunc(int js_callback_id, bool has_error, const CefString& json_result);

    /** Registers a persistent JS function for C++ to call
     * @param [in] function_name Function name, provided as a string for C++ to call directly; names must be unique
     * @param [in] function Function body
     * @param [in] replace Whether to replace an existing function with the same name; defaults to false
     * @return When replace is true, true means replacement succeeded and false is undefined behavior;
     *         when replace is false, true means registration succeeded and false means a function with the same name is already registered
     */
    bool RegisterJSFunc(const CefString& function_name, CefRefPtr<CefV8Value> function, bool replace = false);

    /** Unregisters a persistent JS function
     * @param [in] function_name Function name
     * @param [in] frame The frame whose related function should be unregistered
     */
    void UnRegisterJSFunc(const CefString& function_name, CefRefPtr<CefFrame> frame);

    /** Unregisters one or more persistent JS functions based on their execution context
     * @param [in] frame The frame currently running
     */
    void UnRegisterJSFuncWithFrame(CefRefPtr<CefFrame> frame);

    /** Executes a specific JS function by name
     * @param [in] function_name Function name
     * @param [in] json_params JSON-formatted parameters to pass
     * @param [in] frame The frame in which to execute the JS function
     * @param [in] cpp_callback_id The C++ callback function ID to invoke after execution
     * @return true if the JS function was executed successfully; false if the function does not exist
     *         or the function's runtime context is no longer valid
     */
    bool ExecuteJSFunc(const CefString& function_name, const CefString& json_params, CefRefPtr<CefFrame> frame, int cpp_callback_id);

// Used in the Browser process
public:
    /** Executes a registered JS method
     * @param [in] js_function_name Name of the JS function to call
     * @param [in] params JSON-formatted parameters passed to the JS method
     * @param [in] frame The frame in which to call the JS code
     * @param [in] callback Callback that receives data returned by the JS method
     * @return true if the command to execute the JS function was initiated successfully; false if the same callback id already exists
     */
    bool CallJSFunction(const CefString& js_function_name, const CefString& params, CefRefPtr<CefFrame> frame, CallJsFunctionCallback callback);

    /** Executes the specified callback function by ID
     * @param [in] cpp_callback_id The callback function id
     * @param [in] json_string Returned JSON-formatted data
     * @return true if execution succeeded, false if it failed; the callback may not exist
     */
    bool ExecuteCppCallbackFunc(int cpp_callback_id, const CefString& json_string);

    /** Registers a persistent C++ function for JS to call
     * @param [in] function_name Name of the function provided for JS to call
     * @param [in] function Function body
     * @param [in] browser The browser object
     * @param [in] replace Whether to replace a function body with the same name; defaults to false
     * @return When replace is true, true means registration or replacement succeeded and false is undefined behavior;
     *         when replace is false, true means registration succeeded and false means the function name is already registered
     */
    bool RegisterCppFunc(const CefString& function_name, CppFunction function, CefRefPtr<CefBrowser> browser, bool  replace = false);

    /** Unregisters a persistent C++ function
     * @param [in] function_name Name of the function to unregister
     * @param [in] browser The browser object
     */
    void UnRegisterCppFunc(const CefString& function_name, CefRefPtr<CefBrowser> browser);

    /** Executes a registered C++ method (called when a JS execution request is received)
     * @param [in] function_name Name of the function to execute
     * @param [in] params Parameters carried by the call
     * @param [in] js_callback_id Callback function ID needed to call back into JS
     * @param [in] browser The browser instance handle
     * @param [in] frame The JS frame that initiated the call
     * @return true if execution succeeded; false if it failed, for example the function name may not exist
     */
    bool ExecuteCppFunc(const CefString& function_name, const CefString& params, int js_callback_id, CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame);

public:
    /** Converts a 64-bit integer value to CefString
    * @param [in] nValue The integer to convert
    * @return The converted string
    */
    static CefString Int64ToCefString(int64_t nValue);

private:
    // Index counter for JS-side callback functions
    uint32_t m_jsCallbackId = 0;
     
    // Index counter for C++-side callback functions
    uint32_t m_cppCallbackId = 0;

    // Table of JS-side callback functions
    RenderCallbackMap m_renderCallbackMap;
    
    // Table of C++-side callback functions
    BrowserCallbackMap m_browserCallbackMap;

    // Stores persistent functions registered on the JS side
    RenderRegisteredFunctions m_renderRegisteredFunctions; 
    
    // Stores persistent functions registered on the C++ side
    BrowserRegisteredFunctions m_browserRegisteredFunctions;
};

}

#endif //DUI_BUILD_FOR_CEF

#endif //UI_CEF_CONTROL_CEF_JS_BRIDGE_H_








