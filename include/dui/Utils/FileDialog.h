#ifndef UI_UTILS_FILE_DIALOG_H_
#define UI_UTILS_FILE_DIALOG_H_

#include "dui/Utils/FilePath.h"
#include <string>
#include <vector>

namespace ui
{

/** File or directory selection dialog (wraps native file dialogs on each platform), supporting single and multiple selection
*   The interface runs modally internally and blocks the call until the user confirms or cancels.
*/
class Window;
class DUI_API FileDialog
{
public:
    /** Select a folder (single selection)
    * @param [in] pWindow Parent window, may be nullptr
    * @param [out] folderPath Returns the selected folder path; cleared at function start
    * @param [in] defaultLocation Initial folder path to select (optional); uses the system default location when empty
    * @return Returns true if the user selected a folder; false on cancel or failure
    */
    bool BrowseForFolder(Window* pWindow, FilePath& folderPath,
                         const FilePath& defaultLocation = FilePath());

    /** Select folders (multiple selection)
    * @param [in] pWindow Parent window, may be nullptr
    * @param [out] folderPaths Returns the list of selected folder paths; cleared at function start
    * @param [in] defaultLocation Initial folder path to select (optional); uses the system default location when empty
    * @return Returns true if the user selected at least one folder; false on cancel or failure
    */
    bool BrowseForFolders(Window* pWindow, std::vector<FilePath>& folderPaths,
                          const FilePath& defaultLocation = FilePath());

public:
    /** File type filter
    */
    struct FileType
    {
        /** Display name of the file type filter, e.g. "Text files"
        *   Encoding rule: UTF16 for Unicode builds, UTF8 for non-Unicode builds
        */
        std::string szName;

        /** File type filter, e.g. "*.txt"
        *   Encoding rule: UTF16 for Unicode builds, UTF8 for non-Unicode builds
        */
        std::string szExt;

        /** Multilingual resource ID for the display name of the file type filter (used to support localized versions)
        */
        std::string szNameId;
    };

    /** Select a file (single selection)
    * @param [in] pWindow Parent window, may be nullptr
    * @param [out] filePath Returns the selected file path; cleared at function start
    * @param [in] bOpenFileDialog true means open file, false means save file
    * @param [in] fileTypes File types that the dialog can open or save; no filter is set when empty
    * @param [in] nFileTypeIndex Default selected file type, valid range: [0, fileTypes.size()); -1 uses the system default
    * @param [in] defaultExt Default file extension type, e.g. "doc;docx"; encoding rule: UTF16 for Unicode builds, UTF8 for non-Unicode builds
    * @param [in] fileName Current file name (used as the default file name in the dialog), may be empty
    * @param [in] defaultFilePath Initial folder path (optional); uses the system default location when empty
    * @return Returns true if the user selected a file; false on cancel or failure
    */
    bool BrowseForFile(Window* pWindow, 
                       FilePath& filePath,
                       bool bOpenFileDialog, 
                       const std::vector<FileType>& fileTypes = std::vector<FileType>(),
                       int32_t nFileTypeIndex = -1,
                       const std::string& defaultExt = "",
                       const std::string& fileName = "",
                       const FilePath& defaultFilePath = FilePath());

    /** Select files (multiple selection)
    * @param [in] pWindow Parent window, may be nullptr
    * @param [out] filePaths Returns the list of selected file paths; cleared at function start
    * @param [in] fileTypes File types that the dialog can open; no filter is set when empty
    * @param [in] nFileTypeIndex Default selected file type, valid range: [0, fileTypes.size()); -1 uses the system default
    * @param [in] defaultExt Default file extension type, e.g. "doc;docx"; encoding rule: UTF16 for Unicode builds, UTF8 for non-Unicode builds
    * @param [in] defaultLocation Initial folder path (optional); uses the system default location when empty
    * @return Returns true if the user selected at least one file; false on cancel or failure
    */
    bool BrowseForFiles(Window* pWindow, 
                        std::vector<FilePath>& filePaths,
                        const std::vector<FileType>& fileTypes = std::vector<FileType>(),
                        int32_t nFileTypeIndex = -1,
                        const std::string& defaultExt = "",
                        const FilePath& defaultLocation = FilePath());

};

}

#endif // UI_UTILS_FILE_DIALOG_H_
