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

/** 图片解码线程数量的最小值
*/
constexpr int32_t kMinImageDecodeThreadCount = 2;

/** 图片解码线程数量的最大值
*/
constexpr int32_t kMaxImageDecodeThreadCount = 4;

/** 全局属性管理工具类
*   用于管理一些全局属性的工具类，包含全局样式（global.xml）和语言设置等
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

    /** 获取资源目录的根路径（绝对路径）
    * @param [in] bMacOsAppBundle 对于macOS系统，是否支持AppBundle
    * @return 返回如下的绝对路径：
    *         macOS系统，AppBundle模式，返回绝对路径：<App>.app/Contents/Resources/dui/resources/
    *         其他环境，返回：<程序所在目录的绝对路径>/resources/
    *         该函数仅用于在调用Startup函数前确定资源目录，其他情况下，请使用无参数的GlobalManager::Instance().GetResourceRootPath()函数
    */
    static FilePath GetResourceRootPath(bool bMacOsAppBundle = true);

    /** 获取资源压缩包的路径（绝对路径）
    * @param [in] bMacOsAppBundle 对于macOS系统，是否支持AppBundle
    * @return 返回如下的绝对路径：
    *         macOS系统，AppBundle模式，返回绝对路径：<App>.app/Contents/Resources/dui/resources.zip
    *         其他环境，返回：<程序所在目录的绝对路径>/resources.zip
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

    /** 获取当前资源目录的根路径，其取值在程序启动时完成初始化
     *  如果是使用本地文件系统做资源目录，则为绝对路径，示例：
     *      macOS系统，AppBundle模式，返回绝对路径：<App>.app/Contents/Resources/dui/resources/
     *      其他环境，返回：<程序所在目录的绝对路径>/resources/
     *  如果是使用zip压缩包提供资源，则为相对路径，示例："resources\\"
     */

    /** 设置字体文件所在目录，可以是相对路径或者是绝对路径
     *  如果是使用本地文件系统做资源目录，则为绝对路径
     *  如果是使用zip压缩包提供资源，则为相对路径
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

    /** 重新加载语言资源（通过此接口实现多语言动态切换功能）
     * @param [in] languagePath 语言文件所在路径
                   如果是绝对路径，则在此绝对路径的目录中查找语言文件；
                   如果为空，表示使用Startup时初始化的语言文件路径；
                   如果为相对路径，则对应于压缩包中的相对路径
     * @param [in] languageFileName 当前使用语言文件的文件名（不含路径）
     * @param [in] bInvalidate 是否刷新界面显示：true表示更新完语言文件后自动广播语言变化并刷新所有窗口，
     *                          false表示不刷新界面显示（仅更新字符串表，适合启动阶段或批量切换后自行统一刷新）
     */
    bool ReloadLanguage(const FilePath& languagePath = FilePath(),
                        const std::string& languageFileName = "zh_CN.txt",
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

    /** 添加别名：<Alias name="bk_menuitem_hovered" value="bg_menu_item_hovered"/>
    *   为了兼容旧版本程序，避免改名后导致旧版本程序无法运行
    * @param [in] name 名字
    * @param [in] value 别名的实际取值
    */
    void AddAlias(const std::string& name, const std::string& value);

    /** 删除别名
    * @param [in] name 名字
    */
    void RemoveAlias(const std::string& name);

    /** 判断一个名字是否有别名
    * @param [in] name 名字
    */
    bool HasAliasValue(const std::string& name) const;

    /** 获取别名对应的值
    * @param [in] name 名字
    */
    std::string GetAliasValue(const std::string& name) const;

    /** 清除所有别名
    */
    void ClearAlias();

    /** 添加变量: <Var name="SIZE_SCROLLBAR_WIDTH" value="12"/>
    * @param [in] name 变量名称
    * @param [in] value 变量对应的取值
    */
    void AddVar(const std::string& name, const std::string& value);

    /** 删除变量
    * @param [in] name 变量名称
    */
    void RemoveVar(const std::string& name);

    /** 获取变量定义的值
    * @param [in] name 变量名称
    * @return 返回变量的取值，如果不包含变量则返回空
    */
    std::string GetVarValue(const std::string& name) const;

    /** 清除所有变量定义
    */
    void ClearVars();

    /** 函数功能：如果varValue中有Var定义的变量，替换为对应的值
     *   用法举例：假设在globle.xml中增加一行变量定义：<Var name="SIZE_ICON_SMALL" value="16"/>
     *   属性字符串中可以这样使用这个变量：width='${SIZE_ICON_SMALL}'
     *   使用该函数展开后，变量的取值变成了：width='16'
     * @param [in,out] varValue 需要展开变量的字符串
     * @return 返回varValue
     */
    std::string& ExpandVarStrings(std::string& varValue) const;

    /** 函数功能：如果varValue中有Var定义的变量，替换为对应的值（功能同上）
    */
    std::string GetExpandVarStrings(const std::string& varValue) const;

    /** Remove all class attributes from the global attributes
     * @return Returns the draw area object
     */
    void RemoveAllClasss();

public:
    /** 停止一个内部线程(内部默认启动kThreadWorker和若干个图片解码线程(数量可配置)，
    *   图片解码线程的标识号范围为kThreadImage1~kThreadImage4，如果不需要可停止掉)
    */

    bool StopInnerThread(int32_t nThreadIdentifier);

    /** 启动一个内部线程（kThreadWorker/kThreadNetwork/kThreadImage1/kThreadImage2/kThreadImage3/kThreadImage4）
    */
    bool StartInnerThread(int32_t nThreadIdentifier);

    /** 设置图片解码线程的数量（取值范围：2~4，超出范围时按边界值处理）
    *   说明：图片解码是CPU密集型任务，线程数超过CPU核数不会提升吞吐量，反而会增大内存峰值，
    *         因此默认按CPU核数自动计算（核数/2-1，限制在2~4之间）
    * @param [in] nThreadCount 图片解码线程的数量
    * @note 在Startup()之前调用时，启动阶段按该数量创建线程；
    *       在Startup()之后调用时，会立即启动/停止线程使数量与配置一致（需要在UI线程中调用）
    */
    void SetImageDecodeThreadCount(int32_t nThreadCount);

    /** 获取图片解码线程的数量
    */
    int32_t GetImageDecodeThreadCount() const;

    /** 获取下一个用于图片解码的线程标识号（轮询策略，用于均衡分配解码任务）
    * @return 返回线程标识号；如果当前没有可用的图片解码线程，则返回kThreadNone
    */
    int32_t GetNextImageDecodeThread();

    /** 设置图片加载限制（防止图片解压炸弹：压缩文件很小、解码后像素内存极大）
    *   各图片解码器在分配解码内存前，会按该限制检查图片尺寸、帧数和文件大小，超限则拒绝加载
    * @param [in] loadLimits 图片加载限制
    * @note 该配置在解码图片时读取，可在运行期随时修改；修改后仅对之后加载的图片生效
    */
    void SetImageLoadLimits(const ImageLoadLimits& loadLimits);

    /** 获取图片加载限制
    */
    const ImageLoadLimits& GetImageLoadLimits() const;

public:
    /** Get the draw interface class object
    */
    IRenderFactory* GetRenderFactory();

public:
    /** 设置全局的窗口渲染后端默认配置
    *   该配置仅作为窗口未显式设置对应属性时的默认值：
    *   窗口XML（包括Class继承）中显式配置的 render_backend_type/vsync/msaa 优先使用窗口自身的值，
    *   只有窗口未配置的字段才使用全局配置；三个字段分别独立判断。
    * @note 该配置只对之后创建的窗口生效，不会修改已存在窗口的渲染后端；
    *       如需切换已存在窗口的渲染后端，请调用 Window::SetRenderBackendType()。
    * @param [in] backendType 渲染后端类型
    *       （kNativeGL_BackendType仅在Windows平台且非SDL构建模式下支持，其他情况会回退为CPU绘制；
    *        Windows ARM64即使为Windows平台也不支持GL）
    * @param [in] nMsaaSampleCount MSAA的采样数（仅GPU/GL渲染有效；0表示使用默认值，非法值按0处理）
    * @param [in] bDisableVsync 是否禁用垂直同步（仅GPU/GL渲染有效）
    * @param [in] bEnable true表示启用全局默认配置，false表示关闭全局默认配置
    */
    void SetGlobalRenderBackendType(RenderBackendType backendType,
                                    int32_t nMsaaSampleCount = 0,
                                    bool bDisableVsync = kDefaultDisableVsync,
                                    bool bEnable = true);

    /** 关闭全局的窗口渲染后端默认配置
    * @note 关闭后，新建的窗口完全使用窗口自身的配置（未设置的字段使用内置默认值）；
    *       已经创建的窗口保持当前的渲染方式不变
    */
    void ClearGlobalRenderBackendType();

    /** 是否启用了全局的窗口渲染后端默认配置
    *   （启用后，该配置仅作为窗口未显式设置对应属性时的默认值）
    */
    bool IsGlobalRenderBackendTypeEnabled() const;

    /** 获取全局的渲染后端默认值
    */
    RenderBackendType GetGlobalRenderBackendType() const;

    /** 获取全局的MSAA采样数默认值
    */
    int32_t GetGlobalMsaaSampleCount() const;

    /** 获取全局的垂直同步设置默认值（true表示禁用垂直同步）
    */
    bool IsGlobalDisableVsync() const;

    /** 获取颜色管理器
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

    /** 添加一个加载资源失败的回调函数
    * @param [in] callback 回调函数
    * @param [in] callbackId 回调函数的ID，删除回调函数时使用，由调用方确保ID的唯一性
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

    /** The global callback function after a custom control is created
     * @param [in] strControlName The name of the custom control
     * @return Returns the object pointer of a custom control
     */
    Control* CreateControl(const std::string& strControlName);

    /** Add a control creation function for creating user custom controls
    */
    void AddCreateControlCallback(const CreateControlCallback& pfnCreateControlCallback);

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

    /** 获取最近一次调用 CreateBoxForXmlPreview 失败时的错误信息
     *  错误信息中包含XML文件路径、行号、列号和失败原因，解析成功时为空字符串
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

    /** 清除主题相关的缓存（切换主题后，立即生效）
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
    std::vector<CreateControlCallback> m_pfnCreateControlCallbackList;

    /** 最近一次XML预览解析失败的错误信息（为空字符串表示最近一次解析成功）
    */

    /** 每个Class的名称(KEY)和属性列表(VALUE)（比如global.xml中定义的Class）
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

    /** 图片解码线程的数量（取值范围：kMinImageDecodeThreadCount ~ kMaxImageDecodeThreadCount）
    */
    int32_t m_nImageDecodeThreadCount = kMinImageDecodeThreadCount;

    /** 图片解码线程的轮询索引（用于均衡分配解码任务）
    */
    uint32_t m_nImageDecodeThreadIndex = 0;

    /** 图片加载限制（防止图片解压炸弹）
    */
    ImageLoadLimits m_imageLoadLimits;

    /** 别名管理
    */
    std::unordered_map<std::string, std::string> m_aliasMap;

    /** 变量定义管理
    */
    std::unordered_map<std::string, std::string> m_defineMap;

    /** Last XML preview/create error */
    std::string m_lastXmlPreviewError;

    /** 是否启用全局的窗口渲染后端默认配置
    */
    bool m_bGlobalRenderBackendEnabled;

    /** 全局的渲染后端默认值（窗口未显式设置render_backend_type时生效）
    */
    RenderBackendType m_globalRenderBackendType;

    /** 全局的MSAA采样数默认值（仅GPU/GL渲染有效；窗口未设置msaa时生效）
    */
    int32_t m_globalMsaaSampleCount;

    /** 全局是否禁用垂直同步的默认值（仅GPU/GL渲染有效；窗口未设置vsync时生效）
    */
    bool m_bGlobalDisableVsync;

    /** 是否开启控件动画（比如淡入淡出等动画）
    */
    bool m_bAnimationEnabled;
    ZipManager m_zipManager;

    ThemeManager m_themeManager;

};

} // namespace ui

#endif // UI_CORE_GLOBALMANAGER_H_
