#ifndef UI_UTILS_INLINE_HOOK_WINDOWS_H_
#define UI_UTILS_INLINE_HOOK_WINDOWS_H_

#include "dui/dui_defs.h"

// Feature switch (the feature is disabled if this macro is not defined)
// The current implementation is based on x86/x64 instruction encoding (E9 rel32 jump + libudis86 disassembly).
// ARM64 jump instructions and addressing modes are completely different; reusing it directly would truncate
// addresses to 32 bits and write invalid machine code, so the feature is automatically disabled on ARM64
// (the interface is retained, but calls return failure).
#if defined(_M_IX86) || defined(_M_X64)
    #define DUI_ENABLE_INLINE_HOOK 1
#endif

#ifdef DUI_BUILD_FOR_WIN
#include "dui/dui_config_windows.h"
#include <cstddef>
#include <vector>
#include <atomic>

namespace ui 
{
/** inline hook feature wrapper (supports only Windows x86/x64 platforms)
*  1. Install() writes a jump instruction at the entry of the target function to execute the hook function;
*  2. GetTrampoline() returns the trampoline function address, allowing the original function to be called from within the hook function;
*  3. Uninstall() restores the original instructions of the target function.
*  Note: ARM64 platforms do not support this feature (DUI_ENABLE_INLINE_HOOK is undefined); related interface calls return failure.
*/
class InlineHook
{
public:
    InlineHook();
    ~InlineHook();
    InlineHook(const InlineHook&) = delete;
    InlineHook& operator = (const InlineHook&) = delete;

public:
    /** Install the hook
    * @param [in] targetFunc Address of the target function to hook; must not be nullptr
    * @param [in] hookFunc Address of the hook function to execute instead; must not be nullptr
    * @return Returns true on success, otherwise false (null arguments, unsupported platform, or failed instruction write)
    * @note Repeated installation on the same target function only increments the reference count; Uninstall() must be called the same number of times to actually remove the hook
    */
    bool Install(void* targetFunc, void* hookFunc);

    /** Remove the hook and restore the original instructions of the target function
    * @return Returns true on success, otherwise false
    * @note Original instructions are actually restored only when the reference count reaches 0; calling this when not installed returns failure
    */
    bool Uninstall();

    /** Get the trampoline function address (used to call the original function)
    * @return Returns the trampoline function address cast to template type T
    */
    template<typename T>
    T GetTrampoline() const {
        return reinterpret_cast<T>(static_cast<char*>(m_trampoline.Get()));
    }

private:
    /** Install the hook (internal implementation)
    * @return Returns true on success, otherwise false
    */
    bool DoInstall(void);

    /** Remove the hook (internal implementation)
    * @return Returns true on success, otherwise false
    */
    bool DoUninstall();

private:
    /** Generate jump code
    */
    void GenerateJump();

    /** Generate the trampoline function
    * @return Returns true on success, otherwise false
    */
    bool CreateTrampoline();

    /** Clear internal state
    */
    void Clear();

private:
    /** Owns the executable trampoline allocated with VirtualAlloc and releases it with
    *  VirtualFree. Conversion to a raw pointer and legacy null assignment keep existing
    *  Clear() cleanup working; the destructor releases any allocation not cleared explicitly.
    */
    class TrampolineBuffer
    {
    public:
        TrampolineBuffer() noexcept = default;
        TrampolineBuffer(std::nullptr_t) noexcept {}
        TrampolineBuffer(const TrampolineBuffer&) = delete;
        TrampolineBuffer& operator=(const TrampolineBuffer&) = delete;

        ~TrampolineBuffer() { Release(); }

        // Adopt ownership of a newly allocated trampoline.
        TrampolineBuffer& operator=(void* pTrampoline) noexcept
        {
            if (m_ptr != pTrampoline) {
                Release();
                m_ptr = pTrampoline;
            }
            return *this;
        }

        // Disarm ownership after the caller has released the allocation (legacy Clear()).
        TrampolineBuffer& operator=(std::nullptr_t) noexcept
        {
            m_ptr = nullptr;
            return *this;
        }

        void Release() noexcept
        {
            if (m_ptr != nullptr) {
                ::VirtualFree(m_ptr, 0, MEM_RELEASE);
                m_ptr = nullptr;
            }
        }

        void* Get() const noexcept { return m_ptr; }
        explicit operator bool() const noexcept { return m_ptr != nullptr; }
        bool operator==(std::nullptr_t) const noexcept { return m_ptr == nullptr; }
        bool operator!=(std::nullptr_t) const noexcept { return m_ptr != nullptr; }
        operator void*() const noexcept { return m_ptr; }
        template<typename T>
        operator T*() const noexcept { return static_cast<T*>(m_ptr); }

    private:
        void* m_ptr = nullptr;
    };

    void* m_target;         // Non-owning target function address
    void* m_hook;           // Non-owning hook function address
    TrampolineBuffer m_trampoline;      // Owns the trampoline function address
    std::vector<uint8_t> m_original;    // Backup of original instructions
    std::vector<uint8_t> m_jumpCode;    // Jump instruction
    std::atomic<int32_t> m_installRef;  // Installation state
    size_t m_replaceLen;    // Length of instructions to replace
};
    
} //namespace ui 

#endif //DUI_BUILD_FOR_WIN

#endif //UI_UTILS_INLINE_HOOK_WINDOWS_H_

