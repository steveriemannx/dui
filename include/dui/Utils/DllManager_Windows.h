#ifndef UI_CORE_DLL_MANAGER_H_
#define UI_CORE_DLL_MANAGER_H_

#include "dui/dui_config.h"

#ifdef DUI_BUILD_FOR_WIN

#include <mutex>
#include <unordered_map>

namespace ui 
{
/** Singleton DLL load manager that globally caches DLL modules to avoid loading them repeatedly.
 *  It uniformly manages loading and unloading of all DLLs; the same DLL is loaded only once.
 */
class DUI_API DllManager
{
public:
    //! Disallow copy construction
    DllManager(const DllManager&) = delete;
    //! Disallow assignment operator
    DllManager& operator=(const DllManager&) = delete;
    //! Disallow move construction
    DllManager(DllManager&&) = delete;
    //! Disallow move assignment
    DllManager& operator=(DllManager&&) = delete;

public:
    /** Gets the singleton instance
     * @return Singleton reference
     */
    static DllManager& Instance();

    /** Loads a DLL (cached internally, not loaded repeatedly; thread-safe and callable from multiple threads)
     *  The DLL does not need to be unloaded immediately after loading; if not unloaded immediately, it is released uniformly when the process exits
     * @param [in] dllPath DLL path; returns nullptr directly if empty
     * @return Module handle, or nullptr on load failure
     */
    HMODULE LoadDll(const std::string& dllPath);

private:
    /** Unloads a DLL immediately and removes it from the cache (not exposed publicly to prevent accidental unloading)
     * @param [in] dllPath DLL path
     * @return Returns true on success, false if not found
     */
    bool FreeDll(const std::string& dllPath);

private:
    //! Private constructor (singleton)
    DllManager();
    //! Destructor that automatically releases all DLLs
    ~DllManager();

private:
    /** Thread-safe mutex
    */
    mutable std::mutex m_mutex;

    /** DLL cache: path → module handle
    */
    std::unordered_map<std::string, HMODULE> m_cache;
};

} //namespace ui

#endif //DUI_BUILD_FOR_WIN
#endif //UI_CORE_DLL_MANAGER_H_
