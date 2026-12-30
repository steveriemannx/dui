#include "dui/RenderSkia/SkOffscreenGLContext.h"

#if defined(DUI_BUILD_FOR_WIN) && !defined(_M_ARM64)

#include "dui/dui_config_windows.h"
#include "dui/RenderSkia/SkGLWindowContext_Windows.h"

#include "dui/RenderSkia/SkiaHeaderBegin.h"

#include "include/gpu/ganesh/GrDirectContext.h"
#include "tools/window/WindowContext.h"

#include "dui/RenderSkia/SkiaHeaderEnd.h"

#include <algorithm>
#include <memory>
#include <vector>

namespace ui {

/** Creates the GL-based WindowContext (defined in Render_Skia_Windows.cpp)
*/
std::unique_ptr<skwindow::WindowContext> MakeGLForWin(HWND hWnd, std::unique_ptr<const skwindow::DisplayParams> params);

namespace {

/** List of window GL contexts for the current thread (multiple windows may draw with OpenGL; later-registered ones are reused first)
* Note: Deliberately uses heap objects that are not destroyed on thread exit, to avoid destruction-order conflicts with GL contexts and hidden windows on thread exit
*/
std::vector<skwindow::WindowContext*>& GetWindowContexts()
{
    static thread_local std::vector<skwindow::WindowContext*>* pWindowContexts =
        new std::vector<skwindow::WindowContext*>();
    return *pWindowContexts;
}

/** Background GL context (hidden window + GL context)
*/
struct BackgroundGLContext
{
    /** Hidden window handle
    */
    HWND m_hWnd = nullptr;

    /** GL context
    */
    std::unique_ptr<skwindow::WindowContext> m_pWindowContext;

    ~BackgroundGLContext()
    {
        //Release the GL context first, then destroy the hidden window that hosts it
        m_pWindowContext.reset();
        if (m_hWnd != nullptr) {
            ::DestroyWindow(m_hWnd);
            m_hWnd = nullptr;
        }
    }
};

/** Background GL context for the current thread
*/
thread_local std::unique_ptr<BackgroundGLContext> g_pBackgroundContext;

/** Whether creation of the background GL context has been attempted
*/
thread_local bool g_bBackgroundTried = false;

/** Creates the hidden window used to host the GL context
*/
HWND CreateHiddenWindow()
{
    const TCHAR* kClassName = TEXT("NimDuilibOffscreenGLWindow");
    HINSTANCE hInstance = ::GetModuleHandle(nullptr);
    if (hInstance == nullptr) {
        return nullptr;
    }
    WNDCLASSEX wc = { 0, };
    if (!::GetClassInfoEx(hInstance, kClassName, &wc)) {
        wc.cbSize = sizeof(WNDCLASSEX);
        wc.lpfnWndProc = ::DefWindowProc;
        wc.hInstance = hInstance;
        wc.lpszClassName = kClassName;
        if (!::RegisterClassEx(&wc)) {
            return nullptr;
        }
    }
    return ::CreateWindowEx(0, kClassName, TEXT(""), WS_POPUP,
                            0, 0, 1, 1, nullptr, nullptr, hInstance, nullptr);
}

/** Gets the background GL context for the current thread (lazily created)
*/
skwindow::WindowContext* GetBackgroundContext()
{
    if (g_pBackgroundContext != nullptr) {
        return g_pBackgroundContext->m_pWindowContext.get();
    }
    if (g_bBackgroundTried) {
        return nullptr;
    }
    g_bBackgroundTried = true;

    HWND hWnd = CreateHiddenWindow();
    if (hWnd == nullptr) {
        return nullptr;
    }
    std::unique_ptr<skwindow::WindowContext> pWindowContext =
        MakeGLForWin(hWnd, std::make_unique<skwindow::DisplayParams>());
    if (pWindowContext == nullptr) {
        ::DestroyWindow(hWnd);
        return nullptr;
    }
    auto pBackground = std::make_unique<BackgroundGLContext>();
    pBackground->m_hWnd = hWnd;
    pBackground->m_pWindowContext = std::move(pWindowContext);
    g_pBackgroundContext = std::move(pBackground);
    return g_pBackgroundContext->m_pWindowContext.get();
}

} // namespace

bool OffscreenGLContext::IsSupported()
{
    return GetDirectContext() != nullptr;
}

GrDirectContext* OffscreenGLContext::GetDirectContext()
{
    //Prefer reusing an existing window GL context on the current thread (later-registered windows first)
    std::vector<skwindow::WindowContext*>& windowContexts = GetWindowContexts();
    for (auto it = windowContexts.rbegin(); it != windowContexts.rend(); ++it) {
        skwindow::WindowContext* pContext = *it;
        if (pContext == nullptr) {
            continue;
        }
        //The window's GL context must be made current for off-screen rendering to truly reuse its GrDirectContext
        SkGLWindowContext_Windows* pGlContext = dynamic_cast<SkGLWindowContext_Windows*>(pContext);
        if ((pGlContext != nullptr) && !pGlContext->MakeCurrent()) {
            //This window's context is unavailable (window destroyed, etc.); try the next one
            continue;
        }
        GrDirectContext* pDirectContext = pContext->directContext();
        if (pDirectContext != nullptr) {
            return pDirectContext;
        }
    }
    skwindow::WindowContext* pBackgroundContext = GetBackgroundContext();
    return (pBackgroundContext != nullptr) ? pBackgroundContext->directContext() : nullptr;
}

void OffscreenGLContext::RegisterWindowContext(skwindow::WindowContext* pContext)
{
    if (pContext == nullptr) {
        return;
    }
    std::vector<skwindow::WindowContext*>& windowContexts = GetWindowContexts();
    auto it = std::find(windowContexts.begin(), windowContexts.end(), pContext);
    if (it == windowContexts.end()) {
        windowContexts.push_back(pContext);
    }
}

void OffscreenGLContext::UnregisterWindowContext(skwindow::WindowContext* pContext)
{
    if (pContext == nullptr) {
        return;
    }
    std::vector<skwindow::WindowContext*>& windowContexts = GetWindowContexts();
    windowContexts.erase(std::remove(windowContexts.begin(), windowContexts.end(), pContext),
                         windowContexts.end());
}

} // namespace ui

#else

namespace ui {

bool OffscreenGLContext::IsSupported()
{
    return false;
}

GrDirectContext* OffscreenGLContext::GetDirectContext()
{
    return nullptr;
}

void OffscreenGLContext::RegisterWindowContext(skwindow::WindowContext* /*pContext*/)
{
}

void OffscreenGLContext::UnregisterWindowContext(skwindow::WindowContext* /*pContext*/)
{
}

} // namespace ui

#endif
