# Third-party libraries are built as part of the top-level build (following the develop2 branch approach, adapted for dui)
# Notes:
#   - Skia is not built here: it remains prebuilt externally in a sibling directory (built by gn/ninja)
#   - Library target names match DUI_LIBS in cmake/dui_common.cmake
#     （dui dui-cximage dui-webp dui-png dui-zlib）

add_subdirectory(zlib)      # target: dui-zlib

# libpng depends on zlib through find_package(ZLIB):
# The top-level build provides an imported ZLIB::ZLIB target (standalone libpng builds still use find_package; see libpng/CMakeLists.txt)
if(NOT TARGET ZLIB::ZLIB)
    add_library(ZLIB::ZLIB INTERFACE IMPORTED)
    set_target_properties(ZLIB::ZLIB PROPERTIES
        INTERFACE_LINK_LIBRARIES dui-zlib
        INTERFACE_INCLUDE_DIRECTORIES "${CMAKE_CURRENT_SOURCE_DIR}/zlib")
    set(ZLIB_INCLUDE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/zlib")
endif()

add_subdirectory(cximage)   # target: dui-cximage
add_subdirectory(libpng)    # target: png_static（OUTPUT_NAME dui-png）
add_library(dui-png ALIAS png_static)
# libpng keeps its own target name and only its output file is renamed, so without this
# the installed package would export it as Dui::DuiPng -- the one name in the Dui::
# namespace that does not look like the others, and a name that means nothing to a
# consumer. The target keeps libpng's name in-tree (tests and the install list refer to
# it), and the alias above is what dui's own code links.
set_target_properties(png_static PROPERTIES EXPORT_NAME DuiPng)
add_subdirectory(libwebp)   # target: dui-webp

# libcef is built in-tree: the wrapper is built consistently from the downloaded cef_binary distribution (Windows/macOS/Linux;
# MinGW does not support CEF; see the build scripts. The CEF 109 branch keeps libcef_win_109.)
# FreeBSD has no official distribution: CEF comes from the www/cef system package (see cmake/dui_common.cmake);
# the package already provides a prebuilt wrapper linked by path in DUI_CEF_LIBS, so no target is created here.
if((DUI_ENABLE_CEF OR DUI_BUILD_CEF_EXAMPLES) AND WIN32 AND DUI_CEF_109)
    add_subdirectory(libcef/libcef_win_109)
elseif((DUI_ENABLE_CEF OR DUI_BUILD_CEF_EXAMPLES) AND ((WIN32 AND NOT MINGW) OR APPLE OR DUI_OS_LINUX))
    # Automatically download the distribution when missing (idempotent, cached under third_party/downloads/); the bat/sh scripts also
    # fetch it into the same directory ahead of time.
    if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/libcef/cef_binary/CMakeLists.txt")
        dui_deps_download_cef()
    endif()
    set(CEF_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/libcef/cef_binary")
    set(CMAKE_MODULE_PATH ${CMAKE_MODULE_PATH} "${CEF_ROOT}/cmake")
    find_package(CEF REQUIRED)
    # Build only the libcef_dll_wrapper target from libcef_dll (the distribution's own CMakeLists also
    # builds tests/, which is not needed); the wrapper archive is output to lib/ so examples can link it by name.
    set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${DUI_LIB_PATH}/")
    add_subdirectory("${CEF_ROOT}/libcef_dll" libcef_dll_wrapper)
endif()
