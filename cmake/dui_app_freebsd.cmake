# FreeBSD platform half of cmake/dui_app.cmake.
# Sets Dui::App's usage requirements, then defines dui_finalize_app_platform().
if(NOT DUI_OS_FREEBSD)
    message(FATAL_ERROR "NOT DUI_OS_FREEBSD!")
endif()

# The native backend is a single global choice (DUI_ENABLE_WAYLAND), so its usage
# requirements travel through the shared dui_app target. CEF is per-application (the
# cef/CefBrowser examples turn DUI_ENABLE_CEF on in their own scope), so its usage
# requirements are added in dui_finalize_app_platform() below, as on Linux. The
# finalize function is also where the target-only properties go, because it runs after
# the application has created its target.

# ---- Usage requirements: everything an application gets by linking Dui::App ----------

# Per-config Skia link directories (multi-config generators: VS, Xcode).
# This is the dui_target_skia_link_dirs() macro from cmake/dui_bin.cmake, which the app
# entry point does not include. The link line further down names the Skia archives by
# bare name (${DUI_SKIA_LIBS}), so this search path is what resolves them.
if(DUI_MULTI_CONFIG)
    target_link_directories(dui_app INTERFACE
        "$<$<CONFIG:Debug>:${DUI_SKIA_LIB_PATH_DEBUG}>"
        "$<$<NOT:$<CONFIG:Debug>>:${DUI_SKIA_LIB_PATH_RELEASE}>"
    )
else()
    target_link_directories(dui_app INTERFACE "${DUI_SKIA_LIB_PATH}")
endif()

# No /usr/local/lib link directory here. Everything this target links carries its own
# search path: the Wayland/GL stack as pkg-config imported targets (see
# cmake/dui_common.cmake), the Skia archives through DUI_SKIA_LIB_PATH above, and
# epoll-shim, freetype, fontconfig and X11 as absolute paths from find_*; pthread and dl
# come from the base system. The directory was needed only while the Wayland stack was
# linked by bare -l name -- and because it sat on Dui::App it never reached the targets
# that link dui directly, which is how the FreeBSD link came to fail for tests/ while
# every example built.
# /usr/local/include stays on a *target* rather than a directory: a directory-scoped
# include here also reaches dui_skia, where the system expat.h shadows Skia's bundled
# copy. INTERFACE on dui_app reaches exactly the applications that link it, which is the
# same set the old PRIVATE include on the example target reached.
if(EXISTS "/usr/local/include")
    target_include_directories(dui_app INTERFACE /usr/local/include)
endif()

# epoll-shim is discovered in cmake/dui_common.cmake, next to the rest of the Wayland
# stack: Core/MessageLoop_Wayland.cpp is compiled into libdui.a, so the shim is a link
# dependency of the library rather than of the application, and Dui::App is only one of
# the targets that link the library. EPOLL_SHIM_INCLUDE_DIR and EPOLL_SHIM_LIBRARY are
# already set here and are used below.

# Platform standard libraries
set(DUI_FREEBSD_LIBS pthread dl)

find_package(Freetype REQUIRED)
find_package(Fontconfig REQUIRED)

# Libraries required on FreeBSD
if(DUI_ENABLE_WAYLAND)
    target_compile_definitions(dui_app INTERFACE DUI_WAYLAND=1)
    target_include_directories(dui_app INTERFACE ${DUI_WAYLAND_INCLUDE_DIRS}
        ${EPOLL_SHIM_INCLUDE_DIR})
    # A standalone application build links dui by bare name, so the flag cannot come from
# the dui target's interface there; it is carried here as well. In-tree applications
# get it from both, which is harmless for a link option.
target_link_options(dui_app INTERFACE -Wl,--no-as-needed)

target_link_libraries(dui_app INTERFACE ${DUI_LIBS} ${DUI_SKIA_LIBS} ${DUI_WAYLAND_LIBS} ${EPOLL_SHIM_LIBRARY} ${DUI_FREEBSD_LIBS} Freetype::Freetype Fontconfig::Fontconfig)
else()
    find_package(X11 REQUIRED)
    target_link_libraries(dui_app INTERFACE ${DUI_LIBS} ${DUI_SKIA_LIBS} ${DUI_FREEBSD_LIBS} ${X11_LIBRARIES} Freetype::Freetype Fontconfig::Fontconfig)
endif()

if(DUI_OS_POLLUXOS)
    # Applications include dui_config.h too, so they need the same platform macro the
    # library is built with or the two sides would disagree about the platform.
    target_compile_definitions(dui_app INTERFACE DUI_OS_POLLUXOS=1)
    if(DUI_POLLUXOS_SELF_DRAWN_CAPTION)
        target_compile_definitions(dui_app INTERFACE DUI_POLLUXOS_SELF_DRAWN_CAPTION=1)
    endif()
endif()

# ---- Per-target work --------------------------------------------------------------

function(dui_finalize_app_platform _target)
    if(NOT TARGET "${_target}")
        message(FATAL_ERROR
            "dui_finalize_app: '${_target}' is not a target. Create it with "
            "add_executable() before calling this.")
    endif()

    # Example-only headers stay private to the target, and generated includes are
    # target-local so one application's generated files cannot leak into another.
    target_include_directories("${_target}" PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}"
        ${DUI_GENERATED_INCLUDE_DIRS}
    )

    if(TARGET dui_skia)
        add_dependencies("${_target}" dui_skia)
    endif()
    if(TARGET "${_target}_gen_xml_code")
        add_dependencies("${_target}" "${_target}_gen_xml_code")
    endif()
    if(TARGET "${_target}_embed_res")
        add_dependencies("${_target}" "${_target}_embed_res")
    endif()

    # Set the executable output directory. CMAKE_RUNTIME_OUTPUT_DIRECTORY (the directory
    # variable the old layer used) does not reach a target that already exists, so it
    # becomes a target property here.
    set_target_properties("${_target}" PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${DUI_BIN_PATH}"
    )

    # ---- CEF ----------------------------------------------------------------------
    # Per application: the cef/CefBrowser examples set DUI_ENABLE_CEF in their own scope.
    # FreeBSD CEF comes from the system www/cef port (see cmake/dui_common.cmake), which
    # ships the prebuilt libcef_dll_wrapper archive. CEF renders through its own Ozone
    # platform (X11 or Wayland, matching the dui backend), so it works in both builds.
    if(DUI_ENABLE_CEF)
        # One per-application INTERFACE target carries the CEF usage requirements, for
        # the same link-order reason as in cmake/dui_app_linux.cmake: the wrapper is a
        # static archive that has to follow the dui archive that references it.
        add_library("${_target}_cef" INTERFACE)
        target_link_libraries("${_target}_cef" INTERFACE Dui::App ${DUI_CEF_LIBS})
        target_include_directories("${_target}_cef" INTERFACE ${DUI_CEF_SRC_ROOT_DIR})
        # "libcef.so" is in ${DUI_CEF_LIBS} as a bare name; the link directory resolves it.
        target_link_directories("${_target}_cef" INTERFACE "${DUI_CEF_LIB_PATH}")
        target_link_libraries("${_target}" PRIVATE "${_target}_cef")

        # Stage the CEF runtime (libcef.so, icudtl.dat, locales, ...) next to the
        # executable, mirroring the Windows/Linux layout: "<exe_dir>/cef_binary".
        # CefManager::GetCefSetting() looks there at runtime, so the examples work
        # regardless of the build directory name (no manual copy).
        set_target_properties("${_target}" PROPERTIES
                              BUILD_RPATH "\$ORIGIN/cef_binary")

        add_custom_command(TARGET "${_target}" POST_BUILD
                           COMMAND ${CMAKE_COMMAND} -E copy_directory
                                   "${DUI_CEF_SRC_ROOT_DIR}/Release"
                                   "$<TARGET_FILE_DIR:${_target}>/cef_binary"
                           COMMAND ${CMAKE_COMMAND} -E copy_directory
                                   "${DUI_CEF_SRC_ROOT_DIR}/Resources"
                                   "$<TARGET_FILE_DIR:${_target}>/cef_binary"
                           COMMENT "Copying CEF runtime to the executable directory")
    endif()
endfunction()
