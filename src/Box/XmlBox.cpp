#include "dui/Box/XmlBox.h"
#include "dui/Core/GlobalManager.h"
#include "dui/Core/Window.h"
#include "dui/Core/Shadow.h"
#include "dui/Utils/FilePathUtil.h"
#include "dui/Utils/FileUtil.h"
#include "dui/Utils/StringUtil.h"
#include <set>

namespace ui
{
XmlBox::XmlBox(Window* pWindow):
    Box(pWindow),
    m_pSubBox(nullptr)
{
    m_pXmlPreviewAttributes = std::make_unique<XmlPreviewAttributes>();
}

XmlBox::~XmlBox()
{
    size_t callbackId = (size_t)this;
    GlobalManager::Instance().RemoveResNotFoundCallback(callbackId);
    // Destroy the owned preview subtree before the Shadow it borrows a
    // back-pointer to, so ShadowBox never outlives Shadow during teardown.
    if (m_pSubBox != nullptr) {
        RemoveItem(m_pSubBox);
        m_pSubBox = nullptr;
    }
    m_pShadow.reset();
}

std::string XmlBox::GetType() const { return DUI_CTR_XMLBOX; }

void XmlBox::SetAttribute(const std::string& strName, const std::string& strValue)
{
    if (strName == "xml_file_path") {
        SetXmlFilePath(FilePath(strValue));
    }
    else if (strName == "res_path") {
        SetResPath(FilePath(strValue));
    }
    else {
        BaseClass::SetAttribute(strName, strValue);
    }
}

bool XmlBox::SetXmlFilePath(const FilePath& xmlPath)
{
    if (IsInited()) {
        bool bRet = LoadXmlData(xmlPath);
        if (bRet) {
            m_xmlPath = xmlPath;
        }
        FilePath xmlFileFullPath = bRet ? m_xmlFileFullPath : xmlPath;
        OnXmlDataLoaded(xmlFileFullPath, bRet);
        return bRet;
    }
    else {
        m_xmlPath = xmlPath;
        return true;
    }
}

const FilePath& XmlBox::GetXmlFilePath() const
{
    return m_xmlPath;
}

void XmlBox::SetResPath(const FilePath& resPath)
{
    m_resPath = resPath;
}

const FilePath& XmlBox::GetResPath() const
{
    return m_resPath;
}

void XmlBox::ClearXmlBox()
{
    XmlPreviewAttributes xmlPreviewAttributes;
    ClearLoadedXmlData(xmlPreviewAttributes);
    m_xmlPath.Clear();
}

void XmlBox::AddLoadXmlCallback(LoadXmlCallback callback, size_t callbackId)
{
    if (callback != nullptr) {
        LoadXmlCallbackData data;
        data.m_callback = callback;
        data.m_callbackId = callbackId;
        m_loadXmlCallbacks.push_back(data);
    }
}

void XmlBox::RemoveLoadXmlCallback(size_t callbackId)
{
    auto iter = m_loadXmlCallbacks.begin();
    while (iter != m_loadXmlCallbacks.end()) {
        if (iter->m_callbackId == callbackId) {
            iter = m_loadXmlCallbacks.erase(iter);
        }
        else {
            ++iter;
        }
    }
}

void XmlBox::OnInit()
{
    if (IsInited()) {
        return;
    }
    BaseClass::OnInit();

    //Callback function for resource load failure
    size_t callbackId = (size_t)this;
    GlobalManager::Instance().AddResNotFoundCallback([this](const Control* pControl,
                                                            const FilePath& resPath,
                                                            FilePath& windowResPath,
                                                            FilePath& windowXmlPath) {
            if (!PlaceHolder::IsControlRelated(this, pControl)) {
                //The control is not a child control of this container, so it is not related
                return false;
            }
            (void)resPath;//You can inspect its value when debugging
            windowResPath = !m_resPath.IsEmpty() ? m_resPath : m_xmlResPath;
            FilePath xmlPath(m_xmlPath);
            windowXmlPath = xmlPath.GetParentPath();
            return true;
        }, callbackId);

    bool bRet = LoadXmlData(m_xmlPath);
    FilePath xmlFileFullPath = bRet ? m_xmlFileFullPath : m_xmlPath;
    OnXmlDataLoaded(xmlFileFullPath, bRet);
}

bool XmlBox::LoadXmlData(const FilePath& xmlPath)
{
    m_lastError.clear();
    if (xmlPath.IsEmpty()) {
        //Clear the data and return success
        XmlPreviewAttributes xmlPreviewAttributes;
        ClearLoadedXmlData(xmlPreviewAttributes);
        return true;
    }
    bool bRet = false;
    Window* pWindow = GetWindow();
    if (pWindow == nullptr) {
        m_lastError = StringUtil::Printf("XML preview failed: the window is null, file: %s", xmlPath.ToString().c_str());
        return bRet;
    }

    //Find the path where the XML file is located
    std::vector<unsigned char> xmlFileData;
    FilePath xmlOutputPath;
    FilePath xmlResPath;
    if (!ReadXmlFileData(xmlPath, pWindow->GetResourcePath(), xmlFileData, xmlOutputPath, xmlResPath)) {
        //Failed to read XML file data
        m_lastError = StringUtil::Printf("XML file not found or can't be read: %s", xmlPath.ToString().c_str());
        return bRet;
    }
    FilePath oldXmlResPath = m_xmlResPath;
    m_xmlResPath = xmlResPath;
    XmlPreviewAttributes xmlPreviewAttributes;
    Box* pSubBox = ui::GlobalManager::Instance().CreateBoxForXmlPreview(GetWindow(), xmlFileData, xmlPreviewAttributes, xmlOutputPath);
    if (pSubBox != nullptr) {
        std::unique_ptr<Box> pSubBoxOwned(pSubBox);
        ClearLoadedXmlData(xmlPreviewAttributes);

        //Check whether a shadow is present
        std::string shadowTypeString;
        const std::map<std::string, std::string>& windowAttributesMap = xmlPreviewAttributes.m_windowAttributes;
        auto iter = windowAttributesMap.find("shadow_type");
        if (iter != windowAttributesMap.end()) {
            shadowTypeString = iter->second;
        }
        bool bShadowAttached = true;
        iter = windowAttributesMap.find("shadow_attached");
        if (iter != windowAttributesMap.end()) {
            bShadowAttached = (iter->second == "true") ? true : false;
        }

        Shadow::ShadowType nShadowType = Shadow::ShadowType::kShadowDrawDefault;
        if (!shadowTypeString.empty() && !Shadow::GetShadowType(shadowTypeString, nShadowType)) {
            bShadowAttached = false;
        }
        else if (nShadowType == Shadow::ShadowType::kShadowDrawCustom) {
            bShadowAttached = false;
        }
        if (bShadowAttached) {
            m_pShadow = std::make_unique<Shadow>(GetWindow());
            m_pShadow->SetEnableShadowSnap(false);
            m_pShadow->SetEnableClickThroughWindow(false);
            // Normalize shadow type for this platform
            Shadow::ShadowType supportedType =
                Shadow::GetSupportedShadowType(GetWindow(), nShadowType);
            if (supportedType != nShadowType) {
                nShadowType = supportedType;
            }
            m_pShadow->SetShadowType(nShadowType);
            pSubBoxOwned = m_pShadow->AttachShadowOwned(std::move(pSubBoxOwned));
            if (!pSubBoxOwned) {
                m_pShadow.reset();
                m_lastError = StringUtil::Printf("Load XML failed: unable to attach shadow, file: %s", xmlPath.ToString().c_str());
                m_xmlResPath.Swap(oldXmlResPath);
                return false;
            }
            pSubBox = pSubBoxOwned.get();
            // System shadow types require a non-layered window (OS draws the shadow)
            if (Shadow::IsSystemShadowType(nShadowType)) {
                GetWindow()->SetLayeredWindow(false, false);
            }
        }

        Box* pAddedRoot = pSubBoxOwned.get();
        if (!AddOwnedItem(std::move(pSubBoxOwned))) {
            m_pShadow.reset();
            m_lastError = StringUtil::Printf("Load XML failed: unable to add preview root, file: %s", xmlPath.ToString().c_str());
            m_xmlResPath.Swap(oldXmlResPath);
            return false;
        }
        m_pSubBox = pAddedRoot;
        *m_pXmlPreviewAttributes = xmlPreviewAttributes;
        m_xmlFileFullPath = xmlOutputPath;
        bRet = true;
    }
    else {
        m_lastError = GlobalManager::Instance().GetLastXmlPreviewError();
        if (m_lastError.empty()) {
            m_lastError = StringUtil::Printf("Load XML failed: %s", xmlPath.ToString().c_str());
        }
        m_xmlResPath.Swap(oldXmlResPath);
    }
    return bRet;
}

bool XmlBox::ReadXmlFileData(const FilePath& xmlInputPath, const FilePath& windowResPath,
                             std::vector<unsigned char>& xmlFileData, FilePath& xmlOutputPath, FilePath& xmlResPath) const
{
    xmlFileData.clear();
    xmlOutputPath.Clear();
    xmlResPath.Clear();
    const FilePath xmlFilePath(xmlInputPath);
    if (xmlFilePath.IsRelativePath() && GlobalManager::Instance().MemoryResources().IsOpen()) {
        bool bFoundXmlFile = false;
        FilePath sFile;
        if (!windowResPath.IsEmpty()) {
            //Search in the window directory
            sFile = FilePathUtil::JoinFilePath(GlobalManager::Instance().GetResourcePath(), windowResPath);
            sFile = FilePathUtil::JoinFilePath(sFile, xmlFilePath);
            if (GlobalManager::Instance().MemoryResources().IsDataExist(sFile)) {
                //Successfully found in the window resource directory
                bFoundXmlFile = true;
                xmlResPath = windowResPath;
            }
        }
        if (!bFoundXmlFile && !m_resPath.IsEmpty()) {
            //Search in the configured resource path
            sFile = FilePathUtil::JoinFilePath(GlobalManager::Instance().GetResourcePath(), m_resPath);
            sFile = FilePathUtil::JoinFilePath(sFile, xmlFilePath);
            if (GlobalManager::Instance().MemoryResources().IsDataExist(sFile)) {
                //Successfully found in the window resource directory
                bFoundXmlFile = true;
                xmlResPath = m_resPath;
            }
        }
        if (!bFoundXmlFile) {
            sFile = FilePathUtil::JoinFilePath(GlobalManager::Instance().GetResourcePath(), xmlFilePath);
            if (GlobalManager::Instance().MemoryResources().IsDataExist(sFile)) {
                //Successfully found in the resource root directory
                bFoundXmlFile = true;
                xmlResPath = GetFirstDirectory(xmlFilePath);
            }
        }        
        if (bFoundXmlFile && GlobalManager::Instance().MemoryResources().GetData(sFile, xmlFileData) && !xmlFileData.empty()) {
            //Load it as XML data
            xmlOutputPath = sFile;
            return true;
        }
    }

    //Search from the local disk
    if (xmlFilePath.IsRelativePath()) {
        //Relative path
        bool bFoundXmlFile = false;
        FilePath xmlFileFullPath;
        if (!windowResPath.IsEmpty()) {
            //Search in the window directory
            xmlFileFullPath = FilePathUtil::JoinFilePath(GlobalManager::Instance().GetResourcePath(), windowResPath);
            xmlFileFullPath = FilePathUtil::JoinFilePath(xmlFileFullPath, xmlFilePath);
            if (xmlFileFullPath.IsExistsFile()) {
                //Successfully found in the window resource directory
                bFoundXmlFile = true;
                xmlResPath = windowResPath;
            }
        }        
        if (!bFoundXmlFile && !m_resPath.IsEmpty()) {
            //Search in the configured resource path
            xmlFileFullPath = FilePathUtil::JoinFilePath(GlobalManager::Instance().GetResourcePath(), m_resPath);
            xmlFileFullPath = FilePathUtil::JoinFilePath(xmlFileFullPath, xmlFilePath);
            if (xmlFileFullPath.IsExistsFile()) {
                //Successfully found in the window resource directory
                bFoundXmlFile = true;
                xmlResPath = m_resPath;
            }
        }
        if (!bFoundXmlFile) {
            xmlFileFullPath = FilePathUtil::JoinFilePath(GlobalManager::Instance().GetResourcePath(), xmlFilePath);
            if (xmlFileFullPath.IsExistsFile()) {
                //Successfully found in the resource root directory
                bFoundXmlFile = true;
                xmlResPath = GetFirstDirectory(xmlFilePath);
            }
        }
        if (bFoundXmlFile) {
            if (FileUtil::ReadFileData(xmlFileFullPath, xmlFileData) && !xmlFileData.empty()) {
                xmlOutputPath = xmlFileFullPath;
                return true;
            }
        }
    }
    else {
        //Absolute path
        if (FileUtil::ReadFileData(xmlFilePath, xmlFileData) && !xmlFileData.empty()) {
            xmlOutputPath = xmlFilePath;
            xmlResPath = GetResDirectory(xmlFilePath, windowResPath);
            return true;
        }
    }
    return false;
}

FilePath XmlBox::GetFirstDirectory(const FilePath& resPath) const
{
    FilePath firstDir;
    if (!resPath.IsEmpty() && resPath.IsRelativePath()) {
        std::wstring resPathW = resPath.ToStringW();
        std::wstring::size_type pos = resPathW.find_first_of(L"/\\");
        if (pos != std::wstring::npos) {
            firstDir = FilePath(resPathW.substr(0, pos));
        }
    }
    return firstDir;
}

FilePath XmlBox::GetResDirectory(FilePath xmlFilePath, const FilePath& windowResPath) const
{
    FilePath resPath;
    if (!xmlFilePath.IsEmpty() && xmlFilePath.IsAbsolutePath()) {
        xmlFilePath.NormalizeFilePath();
        const std::string xmlFilePathString = xmlFilePath.ToString();
        if (!windowResPath.IsEmpty()) {
            FilePath globalResPath = GlobalManager::Instance().GetResourcePath();
            globalResPath.NormalizeDirectoryPath();
            FilePath windowResPathFull = globalResPath;
            windowResPathFull.JoinFilePath(windowResPath);
            const  std::string windowResPathFullString = windowResPathFull.ToString();
            if (xmlFilePathString.find(windowResPathFullString) != std::string::npos) {
                //In the resource directory of the current window
                resPath = windowResPath;
            }
        }

        if (resPath.IsEmpty()) {
            FilePath globalResPath = GlobalManager::Instance().GetResourcePath();
            globalResPath.NormalizeDirectoryPath();
            const std::string globalResPathString = globalResPath.ToString();
            std::string::size_type pos = xmlFilePathString.find(globalResPathString);
            if (pos != std::string::npos) {
                //In the global resource directory
                std::string::size_type pos2 = pos + globalResPathString.size();
                if (pos2 < xmlFilePathString.size()) {
                    std::string resSubPath = xmlFilePathString.substr(pos2);
                    resPath = GetFirstDirectory(FilePath(resSubPath));
                }
            }
        }
    }
    return resPath;
}

void XmlBox::ClearLoadedXmlData(const XmlPreviewAttributes& xmlPreviewAttributesNew)
{
    //Remove the UI child controls corresponding to the loaded XML data
    if (m_pSubBox != nullptr) {
        RemoveItem(m_pSubBox);
        m_pSubBox = nullptr;
    }
    m_pShadow.reset();
    m_xmlFileFullPath.Clear();
    m_xmlResPath.Clear();
    
    //Remove the common attributes previously loaded on the window, to avoid mutual interference
    Window* pWindow = GetWindow();
    if (pWindow != nullptr) {
        std::vector<std::string> oldWindowClassList;
        oldWindowClassList.swap(m_pXmlPreviewAttributes->m_windowClassList);
        RemoveValuesInNewList(oldWindowClassList, xmlPreviewAttributesNew.m_windowClassList);
        for (const std::string& className : oldWindowClassList) {
            pWindow->RemoveClass(className);
        }

        std::vector<std::string> oldWindowTextColorList;
        oldWindowTextColorList.swap(m_pXmlPreviewAttributes->m_windowThemeColorList);
        RemoveValuesInNewList(oldWindowTextColorList, xmlPreviewAttributesNew.m_windowThemeColorList);
        for (const std::string& textColor : oldWindowTextColorList) {
            pWindow->RemoveTextColor(textColor);
        }
    }

    std::vector<std::string> oldGlobalFontIdList;
    oldGlobalFontIdList.swap(m_pXmlPreviewAttributes->m_globalFontIdList);
    RemoveValuesInNewList(oldGlobalFontIdList, xmlPreviewAttributesNew.m_globalFontIdList);
    for (const std::string& fontId : oldGlobalFontIdList) {
        GlobalManager::Instance().Font().RemoveFontId(fontId);
    }
}

void XmlBox::RemoveValuesInNewList(std::vector<std::string>& oldList, const std::vector<std::string>& newList) const
{
    if (oldList.empty() || newList.empty()) {
        return;
    }
    std::set<std::string> newValueSet;
    for (const std::string& name : newList) {
        newValueSet.insert(name);
    }
    auto iter = oldList.begin();
    while (iter != oldList.end()) {
        if (newValueSet.find(*iter) != newValueSet.end()) {
            iter = oldList.erase(iter);
        }
        else {
            ++iter;
        }
    }
}

void XmlBox::OnXmlDataLoaded(const FilePath& xmlPath, bool bSuccess)
{
    std::vector<LoadXmlCallbackData> loadXmlCallbacks = m_loadXmlCallbacks;
    for (const LoadXmlCallbackData& callbackData : loadXmlCallbacks) {
        callbackData.m_callback(xmlPath, bSuccess);
    }
}

const FilePath& XmlBox::GetXmlFileFullPath() const
{
    return m_xmlFileFullPath;
}

const std::string& XmlBox::GetLastError() const
{
    return m_lastError;
}

} //namespace ui
