#include "dui/Utils/DllManager_Windows.h"
#include "dui/Utils/StringConvert.h"

#ifdef DUI_BUILD_FOR_WIN

namespace ui
{
DllManager::DllManager()
{
}

DllManager& DllManager::Instance()
{
    static DllManager s_instance;
    return s_instance;
}

DllManager::~DllManager()
{
    std::lock_guard<std::mutex> lock(m_mutex);
    // Automatically release all loaded DLLs when the program exits
    for (auto& pair : m_cache) {
        ::FreeLibrary(pair.second);
    }
    m_cache.clear();
}

HMODULE DllManager::LoadDll(const std::string& dllPath)
{
    if (dllPath.empty()) {
        return nullptr;
    }
    std::lock_guard<std::mutex> lock(m_mutex);
    // Cached, return directly
    auto it = m_cache.find(dllPath);
    if (it != m_cache.end()) {
        return it->second;
    }

    // Not cached, perform loading
    // Note: dllPath is std::string; in non-Unicode builds it is UTF-8 encoded, and passing it directly to LoadLibrary (Ansi version) causes paths with non-ASCII characters to fail to load,
    // so it is uniformly converted to UTF16 and loaded via the wide-character interface
    HMODULE hMod = ::LoadLibraryW(StringConvert::TToWString(dllPath).c_str());
    if (hMod != nullptr) {
        m_cache[dllPath] = hMod;
    }
    return hMod;
}

bool DllManager::FreeDll(const std::string& dllPath)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    auto it = m_cache.find(dllPath);
    if (it == m_cache.end()) {
        return false;
    }

    // Release and remove from the cache
    ::FreeLibrary(it->second);
    m_cache.erase(it);
    return true;
}

};

#endif //DUI_BUILD_FOR_WIN
