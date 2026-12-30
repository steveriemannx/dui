#ifndef UI_CORE_GLOBALMANAGER_H_
#define UI_CORE_GLOBALMANAGER_H_

#include "dui/Core/WindowBuilder.h"
#include "dui/Core/ColorManager.h"
#include "dui/Core/FontManager.h"
#include "dui/Core/ImageManager.h"
#include "dui/Core/MemoryResourceManager.h"
#include "dui/Core/LangManager.h"
#include "dui/Core/DpiManager.h"
#include "dui/Core/TimerManager.h"
#include "dui/Core/ThreadManager.h"
#include "dui/Core/ResourceParam.h"
#include "dui/Core/CursorManager.h"
#include "dui/Core/IconManager.h"
#include "dui/Core/WindowManager.h"
#include "dui/Core/ThemeManager.h"
#include "dui/Render/IRender.h"
#include "dui/Image/ImageDecoderFactory.h"
#include "dui/Image/ImageLoadLimit.h"

#include <string>
#include <vector>
#include <map>
#include <thread>
#include <unordered_map>

#include "dui/Core/ThemeManager.h"
namespace ui 


{
/** Minimal no-zip compatibility shim for DUI (Zip subsystem was removed from this fork). */
class ZipManager
{
public:
    bool IsUseZip() const { return false; }
    bool GetZipData(const FilePath&, std::vector<unsigned char>&) const { return false; }
    bool IsZipResExist(const FilePath&) const { return false; }
    bool GetZipFileList(const FilePath&, std::vector<std::string>* fileList, std::vector<std::string>* dirList) const
    {
        if (fileList != nullptr) { fileList->clear(); }
        if (dirList != nullptr) { dirList->clear(); }
        return false;
    }
};


/** The render engine factory interface
*/
class IRenderFactory;

/** Minimum number of image decoding threads
*/
constexpr int32_t kMinImageDecodeThreadCount = 2;

/** Maximum number of image decoding threads
*/
constexpr int32_t kMaxImageDecodeThreadCount = 4;

/** Global property management utility class
*   Utility class for managing global properties, including global styles (global.xml), language settings, etc.
*/
class DUI_API GlobalManager
{
private:
    GlobalManager();
    ~GlobalManager();
    GlobalManager(const GlobalManager&) = delete;
    GlobalManager& operator = (const GlobalManager&) = delete;

public:
    /** Get the singleton object
    */
    static GlobalManager& Instance();

    /** Looks up a localized string by its ID. */
    static std::string GetTextById(const std::string& textId);
    ThemeManager& Theme() { return m_themeManager; }
    ZipManager& Zip() { return m_zipManager; }
    const ZipManager& Zip() const { return m_zipManager; }
    const ThemeManager& Theme() const { return m_themeManager; }

    /** Gets the root path of the resource directory (absolute path)
    * @param [in] bMacOsAppBundle For macOS, whether AppBundle is supported
    * @return Returns the following absolute path:
    *         macOS in AppBundle mode: <App>.app/Contents/Resources/dui/resources/
    *         Other environments: <absolute path of program directory>/resources/
    *         This function is only used to determine the resource directory before calling Startup; in other cases, use the parameterless GlobalManager::Instance().GetResourceRootPath() function
    */
    static FilePath GetResourceRootPath(bool bMacOsAppBundle = true);

    /** Gets the path of the resource archive (absolute path)
    * @param [in] bMacOsAppBundle For macOS, whether AppBundle is supported
    * @return Returns the following absolute path:
    *         macOS in AppBundle mode: <App>.app/Contents/Resources/dui/resources.zip
    *         Other environments: <absolute path of program directory>/resources.zip
    */
    static FilePath GetResourceZipPath(bool bMacOsAppBundle = true);

    /** Get the default resource directory
    * @param [in] bMacOsAppBundle Whether the MacOS platform uses the App Bundle
    */
    static FilePath GetDefaultResourcePath(bool bMacOsAppBundle);

public:
    /** The global settings initialization function
     * @param [in] resParam The resource related parameter, with the following options depending on the resource type
     *                      1. In the form of local files, all resources exist as local files
     *                         Use the LocalFilesResParam type as the parameter
     *                      2. Embedded resources, accessed directly from memory
     *                         Use the MemoryResParam type as the parameter
     * @param [in] dpiInitParam The setting parameter of the DPI awareness mode and DPI value
     * @param [in] callback The global callback function when creating custom controls
     */
    bool Startup(const ResourceParam& resParam,
                 DpiInitParam dpiInitParam = DpiInitParam(),
                 const CreateControlCallback& callback = nullptr);

    /** Release the global resources
     */
    void Shutdown();

public:
    /** Set the path where the skin resources are located
     *   If resType == kLocalFiles, the local path (absolute path) where the resources are located needs to be set
     *   If resType == kMemoryRes, the resource path is the embedded theme path (e.g. "themes/macos26")
     */
    void SetResourcePath(const FilePath& strPath);

    /** Get the path where the current resources are located
     */
    const FilePath& GetResourcePath() const;

    /** Compatibility alias for GetResourcePath() (new upstream name). */
    FilePath GetCurrentResourceRootPath() const { return GetResourcePath(); }

    /** Get the default theme resource path, used as the fallback when an overlay
    *   theme is active (absolute path; empty when the active theme IS the default theme)
     */
    const FilePath& GetThemeDefaultPath() const;

    /** Reload the skin resources (dynamic skin changing can be implemented through this interface)
    * @param [in] resParam The resource related parameter, with the following options depending on the resource type
     *                      1. In the form of local files, all resources exist as local files
     *                         Use the LocalFilesResParam type as the parameter
     *                      2. Embedded resources, accessed directly from memory
     *                         Use the MemoryResParam type as the parameter
    * @param [in] bInvalidate Whether to refresh the UI display: true means refresh the UI display after updating the language file, false means do not refresh the UI display
    */
    bool ReloadResource(const ResourceParam& resParam, bool bInvalidate = false);

    /** Set the platform related data, used on the Windows platform; when using a dynamic link library, set it to the module handle of the DLL (HMODULE)
    */
    void SetPlatformData(void* pPlatformData);

    /** Get the platform related data, used on the Windows platform; when using a dynamic link library, return the module handle of the DLL (HMODULE); if it is a static link library, return nullptr
    */
    void* GetPlatformData() const;

    /** Gets the root path of the current resource directory; initialized during program startup
     *  If the local file system is used for resources, this is an absolute path, for example:
     *      macOS in AppBundle mode: <App>.app/Contents/Resources/dui/resources/
     *      Other environments: <absolute path of program directory>/resources/
     *  If a zip archive provides resources, this is a relative path, for example: "resources\\"
     */

    /** Sets the directory containing font files; may be a relative or absolute path
     *  If the local file system is used for resources, this is an absolute path
     *  If a zip archive provides resources, this is a relative path
     */
    void SetFontFilePath(const FilePath& strPath);

    /** Get the path where the font files are located
    */
    const FilePath& GetFontFilePath() const;

public:
    /** Set the path where the language files are located, which can be a relative or absolute path (in the multi-language version, all language files are placed in this directory)
    *   If it is an absolute path, the language files are searched in this absolute path
    *   If it is a relative path, the resource files are searched by the relative path under the resource path determined by resType and resourcePath
    */
    void SetLanguagePath(const FilePath& strPath);

    /** Get the path where the language files are located
    */
    const FilePath& GetLanguagePath() const;

    /** Get the language file name, without the path
    */
    const std::string& GetLanguageFileName() const;

    /** Reloads language resources (dynamic multi-language switching is implemented through this interface)
     * @param [in] languagePath Path where language files are located
                   If absolute, language files are searched in that absolute directory;
                   if empty, the language file path initialized during Startup is used;
                   if relative, it corresponds to a relative path inside the archive
     * @param [in] languageFileName File name of the current language file (without path)
     * @param [in] bInvalidate Whether to refresh the UI display: true means broadcast the language change and refresh all windows after updating the language file,
     *                          false means do not refresh the UI display (only update the string table; suitable for startup or after batch switching when you refresh manually)
     */
    bool ReloadLanguage(const FilePath& languagePath = FilePath(),
                        const std::string& languageFileName = "en_US.txt",
                        bool bInvalidate = true);

    /** Get the language file list and display names (to support multi-language switching)
    * @param [in] languageNameID The string ID used to read the display name; if empty, the display name is not read
    * @param [out] languageList Returns the list of language files and display names
    */
    bool GetLanguageList(std::vector<std::pair<std::string, std::string>>& languageList,
                         const std::string& languageNameID = "LANGUAGE_DISPLAY_NAME") const;

public:
    /** Add a global Class attribute
     * @param[in] strClassName The global Class name
     * @param[in] strControlAttrList The attribute list, XML escaping is required
     */
    void AddClass(const std::string& strClassName, const std::string& strControlAttrList);

    /** Get the value of a global class attribute
     * @param[in] strClassName The global class name
     * @return Returns the class attribute value as a string
    */
    std::string GetClassAttributes(const std::string& strClassName) const;

    /** Adds an alias: <Alias name="bk_menuitem_hovered" value="bg_menu_item_hovered"/>
    *   For compatibility with older programs, preventing them from breaking after a rename
    * @param [in] name Name
    * @param [in] value Actual value of the alias
    */
    void AddAlias(const std::string& name, const std::string& value);

    /** Removes an alias
    * @param [in] name Name
    */
    void RemoveAlias(const std::string& name);

    /** Determines whether a name has an alias
    * @param [in] name Name
    */
    bool HasAliasValue(const std::string& name) const;

    /** Gets the value corresponding to an alias
    * @param [in] name Name
    */
    std::string GetAliasValue(const std::string& name) const;

    /** Clears all aliases
    */
    void ClearAlias();

    /** Adds a variable: <Var name="SIZE_SCROLLBAR_WIDTH" value="12"/>
    * @param [in] name Variable name
    * @param [in] value Value corresponding to the variable
    */
    void AddVar(const std::string& name, const std::string& value);

    /** Removes a variable
    * @param [in] name Variable name
    */
    void RemoveVar(const std::string& name);

    /** Gets the value defined for a variable
    * @param [in] name Variable name
    * @return The variable value, or empty if the variable does not exist
    */
    std::string GetVarValue(const std::string& name) const;

    /** Clears all variable definitions
    */
    void ClearVars();

    /** Function: if varValue contains variables defined by Var, replaces them with their corresponding values
     *   Example: suppose a variable definition is added in globle.xml: <Var name="SIZE_ICON_SMALL" value="16"/>
     *   The variable can be used in attribute strings like this: width='${SIZE_ICON_SMALL}'
     *   After expansion with this function, the value becomes: width='16'
     * @param [in,out] varValue String in which variables should be expanded
     * @return Returns varValue
     */
    std::string& ExpandVarStrings(std::string& varValue) const;

    /** Function: if varValue contains variables defined by Var, replaces them with their corresponding values (same behavior as above)
    */
    std::string GetExpandVarStrings(const std::string& varValue) const;

    /** Remove all class attributes from the global attributes
     * @return Returns the draw area object
     */
    void RemoveAllClasss();

public:
    /** Stops an internal thread (by default kThreadWorker and a configurable number of image decoding threads are started internally,
    *   image decoding thread identifiers range from kThreadImage1 to kThreadImage4 and can be stopped if not needed)
    */

    bool StopInnerThread(int32_t nThreadIdentifier);

    /** Starts an internal thread (kThreadWorker/kThreadNetwork/kThreadImage1/kThreadImage2/kThreadImage3/kThreadImage4)
    */
    bool StartInnerThread(int32_t nThreadIdentifier);

    /** Sets the number of image decoding threads (range 2~4; out-of-range values are clamped to the bounds)
    *   Note: image decoding is CPU-intensive; more threads than CPU cores does not improve throughput and increases peak memory,
    *         so the default is computed from the CPU core count (cores/2-1, clamped to 2~4)
    * @param [in] nThreadCount Number of image decoding threads
    * @note When called before Startup(), threads are created with this count during startup;
    *       when called after Startup(), threads are started/stopped immediately to match the configuration (must be called on the UI thread)
    */
    void SetImageDecodeThreadCount(int32_t nThreadCount);

    /** Gets the number of image decoding threads
    */
    int32_t GetImageDecodeThreadCount() const;

    /** Gets the next thread identifier for image decoding (round-robin strategy to balance decoding tasks)
    * @return The thread identifier; returns kThreadNone if no image decoding thread is available
    */
    int32_t GetNextImageDecodeThread();

    /** Sets image loading limits (to prevent image decompression bombs: tiny compressed files that decode into huge pixel memory)
    *   Before allocating decoding memory, each image decoder checks image dimensions, frame count, and file size against these limits and refuses to load if exceeded
    * @param [in] loadLimits Image loading limits
    * @note This configuration is read when decoding images and can be changed at runtime; changes apply only to images loaded afterwards
    */
    void SetImageLoadLimits(const ImageLoadLimits& loadLimits);

    /** Gets the image loading limits
    */
    const ImageLoadLimits& GetImageLoadLimits() const;

public:
    /** Get the draw interface class object
    */
    IRenderFactory* GetRenderFactory();

public:
    /** Sets the global default window rendering backend configuration
    *   This configuration only serves as the default when a window does not explicitly set the corresponding property:
    *   render_backend_type/vsync/msaa explicitly configured in window XML (including Class inheritance) take precedence over the window's own values,
    *   and only fields not configured on the window use the global configuration; the three fields are evaluated independently.
    * @note This configuration applies only to windows created afterwards and does not change the rendering backend of existing windows;
    *       to switch the rendering backend of an existing window, call Window::SetRenderBackendType().
    * @param [in] backendType Rendering backend type
    *       (kNativeGL_BackendType is supported only on Windows with non-SDL builds; other cases fall back to CPU rendering;
    *        Windows ARM64 is not supported for GL even on Windows)
    * @param [in] nMsaaSampleCount MSAA sample count (effective only for GPU/GL rendering; 0 means use the default, invalid values are treated as 0)
    * @param [in] bDisableVsync Whether to disable vertical sync (effective only for GPU/GL rendering)
    * @param [in] bEnable true to enable the global default configuration, false to disable it
    */
    void SetGlobalRenderBackendType(RenderBackendType backendType,
                                    int32_t nMsaaSampleCount = 0,
                                    bool bDisableVsync = kDefaultDisableVsync,
                                    bool bEnable = true);

    /** Disables the global default window rendering backend configuration
    * @note Once disabled, newly created windows use only their own configuration (built-in defaults for unset fields);
    *       already created windows keep their current rendering mode
    */
    void ClearGlobalRenderBackendType();

    /** Whether the global default window rendering backend configuration is enabled
    *   (when enabled, this configuration is only the default for properties a window does not explicitly set)
    */
    bool IsGlobalRenderBackendTypeEnabled() const;

    /** Gets the global default rendering backend
    */
    RenderBackendType GetGlobalRenderBackendType() const;

    /** Gets the global default MSAA sample count
    */
    int32_t GetGlobalMsaaSampleCount() const;

    /** Gets the global default vertical sync setting (true means vertical sync is disabled)
    */
    bool IsGlobalDisableVsync() const;

    /** Gets the color manager
    */
    ColorManager& Color();

    /** Get the font manager
    */
    FontManager& Font();

    /** Get the image manager
    */
    ImageManager& Image();

    /** The image format decoders
    */
    ImageDecoderFactory& ImageDecoders();

    /** Get the ICON resource manager
    */
    IconManager& Icon();

    /** Get the custom memory resource manager
    */
    MemoryResourceManager& MemoryResources();

    /** Get the DPI manager
    */
    DpiManager& Dpi();

    /** Get the timer manager
    */
    TimerManager& Timer();

    /** Get the thread manager
    */
    ThreadManager& Thread();

    /** The multi-language support manager
    */
    LangManager& Lang();

    /** The cursor manager
    */
    CursorManager& Cursor();

    /** The window manager
    */
    WindowManager& Windows();

public:
    /** Return the corresponding resource path according to the resource loading method
     * @param[in] path The resource path to get
     * @param [in] windowResPath The resource relative directory corresponding to the window, e.g. "controls\\"
     * @param [in] windowXmlPath The relative directory where the XML corresponding to the window is located, e.g. "controls\\menu\\"
     * @param [in] resPath The resource file path, e.g. "../public/button/btn_wnd_gray_min_hovered.png"
     * @param [in] pControl The Control interface associated with the resource
     * @param [out] bLocalPath Returns true if the file is a local path, returns false if the file is embedded
     * @param [out] bResPath Returns true if the file is within the program resource path, returns false if it is not
     * @return Returns the available complete resource path; returns empty if the resource path does not exist
               The valid path formats returned are as follows:
               (1) If embedded resources are used, returns: "resources\themes\default\public\button\btn_wnd_gray_min_hovered.png"
               (2) If local files are used, returns: "<program directory>\resources\themes\default\public\button\btn_wnd_gray_min_hovered.png"
     */
    FilePath GetExistsResFullPath(const FilePath& windowResPath, const FilePath& windowXmlPath, const FilePath& resPath);
    FilePath GetExistsResFullPath(const FilePath& windowResPath, const FilePath& windowXmlPath,
                                  const FilePath& resPath, const Control* pControl,
                                  bool& bLocalPath, bool& bResPath);

    /** The callback function for resource loading failure; a new resource search path can be provided in the callback function to retry finding the resource
     * @param [in] pControl The Control interface associated with the resource
     * @param [in] resPath The resource file path, e.g. "btn_wnd_gray_min_hovered.png"
     * @param [in,out] windowResPath The resource relative directory corresponding to the window, a new path can be returned
     * @param [in,out] windowXmlPath The relative directory where the XML corresponding to the window is located, a new path can be returned
     * @return true means a new resource search path has been provided and the resource search needs to be retried; false means no more search attempts will be made
     */
    using ResNotFoundCallback = std::function<bool(const Control* pControl,
                                                   const FilePath& resPath,
                                                   FilePath& windowResPath,
                                                   FilePath& windowXmlPath)>;

    /** Adds a callback function for resource loading failure
    * @param [in] callback Callback function
    * @param [in] callbackId Callback function ID used to remove the callback; the caller must ensure unique IDs
    */
    void AddResNotFoundCallback(ResNotFoundCallback callback, size_t callbackId);

    /** Remove a callback function for resource loading failure
    * @param [in] callbackId The ID of the callback function to remove
    */
    void RemoveResNotFoundCallback(size_t callbackId);

    /** Determine whether a path is in the public subdirectory
    */
    bool IsResInPublicPath(const FilePath& resPath) const;

public:
    /** Usage notes for the CreateBox/CreateBoxWithCache and FillBox/FillBoxWithCache functions
     *  Assume the basic structure of the input XML file is as follows:
     *  <Window>
     *      <VBox bkcolor="white">
     *          <HBox height="30" margin="0,10,0,0">
     *              <Label text="Test"/>
     *          </HBox>
     *      </VBox>
     *  </Window>
     *  1. The root node of the XML file can be Global, Window, or other names:
     *           If it is Global: it can contain public resource definitions similar to "global.xml" (such as Class, etc.), and these resources are globally valid
     *           If it is Window: it can contain in-window public resource definitions similar to Window (such as Class, etc.), and these resources are valid within the window; the attributes of the Window tag are not parsed
     *           If it is another name, there is no special logic
     *  2. CreateBoxWithCache and FillBoxWithCache: the parsed XML result is cached, suitable for scenarios where the XML file is called repeatedly, improving performance (saving XML parsing time)
     *  3. The second-level nodes of the XML file (the nodes under the Window node in the above XML file): need to be containers, not Controls
     *  3. CreateBox/CreateBoxWithCache: parse the XML, create and return the corresponding second-level container node (i.e. the VBox node under Window in the XML):
     *                                    in the above XML file, a VBox node is created, and the function returns the VBox pointer, including the attributes of the VBox in the XML
     *  4. FillBox/FillBoxWithCache: parse the XML file, parse and create the third-level nodes, fill the third-level nodes (HBox) and their child nodes into the pUserDefinedBox container passed in the function parameter,
     *                               and also parse the attributes of the second-level node (VBox) and set them into the pUserDefinedBox container
     *                               This function does not create the container of the second-level node (i.e. the VBox node in the above XML); the function considers the node passed as pUserDefinedBox to be the corresponding VBox node, created externally
     */

    /** Create a Box according to the XML (creates the container corresponding to the second-level node, and returns the container corresponding to the second-level node)
     * @param [in] pWindow The associated window, must not be nullptr, because DPI adaptation requires DPI scaling of the control sizes etc.
     * @param [in] strXmlPath The XML file path
     * @param [in] callback The callback handling function for custom controls
     * @return The object pointer of the specified layout module
     */
    Box* CreateBox(Window* pWindow, const FilePath& strXmlPath, CreateControlCallback callback = CreateControlCallback());

    /** Create a Box according to the XML (creates the container corresponding to the second-level node, and returns the container corresponding to the second-level node); the XML parsing result is kept in the cache and the XML is not re-parsed on the next call, to improve performance
     * @param [in] pWindow The associated window, must not be nullptr, because DPI adaptation requires DPI scaling of the control sizes etc.
     * @param [in] strXmlPath The XML file path
     * @param [in] callback The callback handling function for custom controls
     * @return The object pointer of the specified layout module
     */
    Box* CreateBoxWithCache(Window* pWindow, const FilePath& strXmlPath, CreateControlCallback callback = CreateControlCallback());

    /** According to the XML parsing result, append the content of the third-level nodes into pUserDefinedBox, but the container corresponding to the second-level node is not created; the function considers the container corresponding to the third-level nodes to be pUserDefinedBox, created externally
     *  (Note: this function skips the root node and the first-level child nodes of the XML file, and directly parses and appends the content of the third-level nodes into pUserDefinedBox as its child nodes)
     * @param [in] pUserDefinedBox The box pointer to be filled, must not be nullptr, and the control must be associated with a window
     * @param [in] strXmlPath The XML file path
     * @param [in] callback The callback handling function for custom controls
     */
    bool FillBox(Box* pUserDefinedBox, const FilePath& strXmlPath, CreateControlCallback callback = CreateControlCallback());

    /** According to the XML parsing result, append the content of the third-level nodes into pUserDefinedBox, but the container corresponding to the second-level node is not created; the function considers the container corresponding to the third-level nodes to be pUserDefinedBox, created externally
     *  (Note: this function skips the root node and the first-level child nodes of the XML file, and directly parses and appends the content of the third-level nodes into pUserDefinedBox as its child nodes)
     *  The XML parsing result is kept in the cache and the XML is not re-parsed on the next call, to improve performance
     * @param [in] pUserDefinedBox The box pointer to be filled, must not be nullptr, and the control must be associated with a window
     * @param [in] strXmlPath The XML file path
     * @param [in] callback The callback handling function for custom controls
     */
    bool FillBoxWithCache(Box* pUserDefinedBox, const FilePath& strXmlPath, CreateControlCallback callback = CreateControlCallback());

    /** Create the global callback function after a custom control is created
     * @param [in] strControlName The name of the custom control
     * @return Returns the object pointer of a custom control (legacy compatibility
     *         adapter: ownership is transferred to the caller; prefer
     *         CreateControlOwned for new code)
     */
    Control* CreateControl(const std::string& strControlName);

    /** Create a custom control and return exclusive ownership to the caller
     * @param [in] strControlName The name of the custom control
     */
    std::unique_ptr<Control> CreateControlOwned(const std::string& strControlName);

    /** Add a legacy control creation function for creating user custom controls;
     * the returned raw pointer is adopted by the framework.
    */
    void AddCreateControlCallback(const CreateControlCallback& pfnCreateControlCallback);

    /** Add an owning control creation function for creating user custom controls.
     */
    void AddOwnedCreateControlCallback(const OwnedCreateControlCallback& pfnCreateControlCallback);

    /** Create a Box according to the XML path (creates the container corresponding to the second-level node, and returns the container corresponding to the second-level node), used to generate a preview of the XML effect
     * @param [in] pWindow The associated window, must not be nullptr, because DPI adaptation requires DPI scaling of the control sizes etc.
     * @param [in] xmlFilePath The XML file path
     * @param [in] xmlPreviewAttributes The newly added window shared attributes and global attributes when parsing the XML file
     * @return The object pointer of the specified layout module
     */
    Box* CreateBoxForXmlPreview(Window* pWindow, const FilePath& xmlFilePath, XmlPreviewAttributes& xmlPreviewAttributes);

    /** Create a Box according to the XML data (creates the container corresponding to the second-level node, and returns the container corresponding to the second-level node), used to generate a preview of the XML effect
     * @param [in] pWindow The associated window, must not be nullptr, because DPI adaptation requires DPI scaling of the control sizes etc.
     * @param [in] xmlFileData The XML file data; if empty, xmlFilePath is used
     * @param [in] xmlPreviewAttributes The newly added window shared attributes and global attributes when parsing the XML file
     * @param [in] xmlFilePath An optional parameter when xmlFileData is not empty, providing the XML file path; when the XML data contains an Include tag, the included XML file is searched by the XML path
     * @return The object pointer of the specified layout module
     */
    Box* CreateBoxForXmlPreview(Window* pWindow,
                                const std::vector<unsigned char>& xmlFileData,
                                XmlPreviewAttributes& xmlPreviewAttributes,
                                const FilePath& xmlFilePath = FilePath());

    /** Gets the error message from the most recent failed CreateBoxForXmlPreview call
     *  The error contains the XML file path, line number, column number, and failure reason; empty string if parsing succeeded
     */
    const std::string& GetLastXmlPreviewError() const;

public:
    /** Determine whether the current thread is the UI thread
    */
    bool IsInUIThread() const;

    /** Trigger an assertion error if this function is not called in the UI thread
    */
    void AssertUIThread() const;

    /** Add a function to be executed on exit
    */
    void AddAtExitFunction(std::function<void()> atExitFunction);

public:
    /** Set whether control animations are enabled (e.g. fade in/out animations)
    * @param [in] bEnable true means control animations are enabled, false means control animations are not enabled
    */
    void SetAnimationEnabled(bool bEnable);

    /** Get whether control animations are enabled (e.g. fade in/out animations)
    */
    bool IsAnimationEnabled() const;

    /** Clears theme-related caches (takes effect immediately after switching themes)
    */
    void ClearThemeCache();

private:
    /** Remove all images from the cache
     */
    void RemoveAllImages();

    /** Check whether the image file path exists
    * @param [in,out] imageFullPath Cleared if it does not exist, kept if it exists
     * @param [out] bLocalPath Returns true if the file is a local path, returns false if the file is embedded
    */
    void CheckImagePath(FilePath& imageFullPath, bool& bLocalPath);

    /** Return the corresponding resource path according to the resource loading method
    */
    FilePath FindExistsResFullPath(const FilePath& windowResPath, const FilePath& windowXmlPath,
                                   const FilePath& resPath, bool& bLocalPath, bool& bResPath);

private:
    /** Data related to the resource loading failure callback function
    */
    struct ResNotFoundCallbackData
    {
        ResNotFoundCallback m_callback;
        size_t m_callbackId;
    };
    std::vector<ResNotFoundCallbackData> m_resNotFoundCallbacks;

    /** The render engine management interface
    */
    std::unique_ptr<IRenderFactory> m_renderFactory;

    /** The global resource path, modified when changing the skin (absolute path)
    */
    FilePath m_resourcePath;

    /** The default theme resource path; used as a fallback when an overlay theme
    *   is active (e.g. "themes\macos26") and a resource is not present in it
    *   (absolute path; empty when the active theme IS the default theme)
    */
    FilePath m_themeDefaultPath;

    /** Platform related data (an optional parameter; if not filled in, the default value nullptr is used)
    *   Windows platform: the module handle (HMODULE) where the resources are located; if nullptr, the handle of the current exe is used (optional parameter)
    */
    void* m_platformData;

    /** The global font file path (absolute path)
    */
    FilePath m_fontFilePath;

    /** The global language file path (absolute path)
    */
    FilePath m_languagePath;

    /** The global language file name (without the path)
    */
    std::string m_languageFileName;

    /** The window building management interface, KEY is the XML file path, VALUE is the window building management interface (the already parsed XML, avoiding repeated parsing)
    */
    std::map<FilePath, std::unique_ptr<WindowBuilder>> m_builderMap;

    /** The control creation functions, used for creating user custom controls
    */
    /** Factory callbacks for custom controls; legacy callbacks are wrapped at registration. */
    std::vector<OwnedCreateControlCallback> m_pfnCreateControlCallbackList;

    /** Error message from the most recent XML preview parse failure (empty string means the last parse succeeded)
    */

    /** Name (KEY) and attribute list (VALUE) of each Class (such as Classes defined in global.xml)
    */
    std::map<std::string, std::string> m_globalClass;

    /** The main thread ID
    */
    std::thread::id m_dwUiThreadId;

    /** The color manager
    */
    ColorManager m_colorManager;

    /** The font manager
    */
    FontManager m_fontManager;

    /** The image manager
    */
    ImageManager m_imageManager;

    /** The image format decoders
    */
    ImageDecoderFactory m_imageDecoderFactory;

    /** The memory resource manager
    */
    MemoryResourceManager m_memoryResourceManager;

    /** The DPI manager
    */
    DpiManager m_dpiManager;

    /** The timer manager
    */
    TimerManager m_timerManager;

    /** The thread manager
    */
    ThreadManager m_threadManager;

    /** The multi-language manager
    */
    LangManager m_langManager;

    /** The ICON resource manager
    */
    IconManager m_iconManager;

    /** The cursor manager
    */
    CursorManager m_cursorManager;

    /** The window manager
    */
    WindowManager m_windowManager;

    /** The functions to be executed on exit
    */
    std::vector<std::function<void()>> m_atExitFunctions;

    /** The thread pool used inside the library
    */
    std::vector <std::shared_ptr<FrameworkThread>> m_threadList;

    /** Number of image decoding threads (range: kMinImageDecodeThreadCount ~ kMaxImageDecodeThreadCount)
    */
    int32_t m_nImageDecodeThreadCount = kMinImageDecodeThreadCount;

    /** Round-robin index of image decoding threads (for balancing decoding tasks)
    */
    uint32_t m_nImageDecodeThreadIndex = 0;

    /** Image loading limits (to prevent image decompression bombs)
    */
    ImageLoadLimits m_imageLoadLimits;

    /** Alias management
    */
    std::unordered_map<std::string, std::string> m_aliasMap;

    /** Variable definition management
    */
    std::unordered_map<std::string, std::string> m_defineMap;

    /** Last XML preview/create error */
    std::string m_lastXmlPreviewError;

    /** Whether the global default window rendering backend configuration is enabled
    */
    bool m_bGlobalRenderBackendEnabled;

    /** Global default rendering backend (used when a window does not explicitly set render_backend_type)
    */
    RenderBackendType m_globalRenderBackendType;

    /** Global default MSAA sample count (effective only for GPU/GL rendering; used when a window does not set msaa)
    */
    int32_t m_globalMsaaSampleCount;

    /** Global default for whether vertical sync is disabled (effective only for GPU/GL rendering; used when a window does not set vsync)
    */
    bool m_bGlobalDisableVsync;

    /** Whether control animations are enabled (such as fade in/out animations)
    */
    bool m_bAnimationEnabled;
    ZipManager m_zipManager;

    ThemeManager m_themeManager;

};

} // namespace ui

#endif // UI_CORE_GLOBALMANAGER_H_
