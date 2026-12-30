cmake_minimum_required(VERSION 4.0)

option(DUI_RUN_GUI_TESTS "Build tests that create native GUI windows" OFF)
option(DUI_BUILD_BENCHMARKS "Build the reproducible core benchmark executable" OFF)
option(DUI_BUILD_FUZZERS "Build the deterministic parser mutation fuzz driver" OFF)
option(DUI_RUN_GOLDEN_TESTS "Build offscreen golden-image regression tests" OFF)

# Catch2 is a test-only dependency (BSL-1.0). Pin the exact release archive and
# verify its SHA256 so tests do not depend on a system installation or a moving tag.
include(FetchContent)
set(CATCH_BUILD_TESTING OFF CACHE BOOL "" FORCE)
set(CATCH_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(CATCH_BUILD_EXTRA_TESTS OFF CACHE BOOL "" FORCE)
set(CATCH_INSTALL_DOCS OFF CACHE BOOL "" FORCE)
set(CATCH_INSTALL_EXTRAS OFF CACHE BOOL "" FORCE)
set(CATCH_DEVELOPMENT_BUILD OFF CACHE BOOL "" FORCE)
FetchContent_Declare(Catch2
    URL https://github.com/catchorg/Catch2/archive/refs/tags/v3.9.1.tar.gz
    URL_HASH SHA256=a215c2a723bd7483efd236dc86066842a389cb4e344c61119c978acdf24d39be
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(Catch2)

# Include this file after the repository's src/CMakeLists.txt so the core
# library target is available. This keeps test wiring independent from native backend.
if(NOT TARGET dui)
    message(FATAL_ERROR "tests requires the dui target; add_subdirectory(src) before add_subdirectory(tests)")
endif()

add_executable(dui_core_tests
    core_tests.cpp
)

target_compile_features(dui_core_tests PRIVATE cxx_std_20)
target_compile_definitions(dui_core_tests PRIVATE
    DUI_TEST_SOURCE_ROOT="${CMAKE_CURRENT_SOURCE_DIR}/.."
)
# The binding module is optional, so tests covering it must not reference symbols
# that were never compiled in.
if(DUI_MVVM_AVAILABLE)
    target_compile_definitions(dui_core_tests PRIVATE DUI_MVVM=1)
endif()
if(WIN32)
    target_compile_definitions(dui_core_tests PRIVATE UNICODE _UNICODE)
    if(MSVC)
        if(DUI_MD)
            set_property(TARGET dui_core_tests PROPERTY MSVC_RUNTIME_LIBRARY
                "MultiThreadedDLL$<$<CONFIG:Debug>:Debug>")
        else()
            set_property(TARGET dui_core_tests PROPERTY MSVC_RUNTIME_LIBRARY
                "MultiThreaded$<$<CONFIG:Debug>:Debug>")
        endif()
    endif()
endif()
target_include_directories(dui_core_tests PRIVATE
    "${CMAKE_CURRENT_LIST_DIR}/../include"
    "${CMAKE_CURRENT_LIST_DIR}/.."
)
# The text-encoding tests include dui/RenderSkia/SkUtils.h, and that public header
# pulls in Skia headers, so the test needs Skia's include root just as dui does.
target_include_directories(dui_core_tests PRIVATE "${DUI_SKIA_SRC_ROOT_DIR}")
target_link_libraries(dui_core_tests PRIVATE
    dui
    dui-cximage
    dui-webp
    png_static
    dui_skia_libs
    Catch2::Catch2WithMain
)

if(WIN32)
    target_link_libraries(dui_core_tests PRIVATE
        Comctl32 Imm32 Opengl32 User32 shlwapi dwmapi
    )
endif()

add_test(NAME dui_core_tests COMMAND dui_core_tests "[core]")
add_test(NAME dui_image_formats COMMAND dui_core_tests "[image-formats]")
add_test(NAME dui_gif_frame_sequence_ownership COMMAND dui_core_tests "[gif-ownership]")
add_test(NAME dui_image_cache COMMAND dui_core_tests "[image-cache]")
add_test(NAME dui_memory_resource_archive COMMAND dui_core_tests "[resource-archive]")
add_test(NAME dui_parser_robustness COMMAND dui_core_tests "[parser-robustness]")
add_test(NAME dui_embedded_resource_image COMMAND dui_core_tests "[embedded-resource-image]")
add_test(NAME dui_theme_switching COMMAND dui_core_tests "[theme-switching]")
add_test(NAME dui_repeated_teardown COMMAND dui_core_tests "[repeated-teardown]")
add_test(NAME dui_global_startup COMMAND dui_core_tests "[global-startup]")
add_test(NAME dui_global_failure_rollback COMMAND dui_core_tests "[global-failure]")
if(APPLE)
    add_test(NAME dui_timer_message_loop COMMAND dui_core_tests "[timer-loop]")
endif()

# Behaviour coverage for the framework paths the core suite never reached: event
# dispatch, the weak-reference machinery, the Box control tree, the layout engine
# and point hit-testing. One binary, one CTest entry per group, so that a failing
# test group cannot hide the results of the others.
add_executable(dui_behaviour_tests
    behaviour_tests.cpp
)

target_compile_features(dui_behaviour_tests PRIVATE cxx_std_20)
target_compile_definitions(dui_behaviour_tests PRIVATE
    DUI_TEST_SOURCE_ROOT="${CMAKE_CURRENT_SOURCE_DIR}/.."
)
if(WIN32)
    target_compile_definitions(dui_behaviour_tests PRIVATE UNICODE _UNICODE)
    if(MSVC)
        if(DUI_MD)
            set_property(TARGET dui_behaviour_tests PROPERTY MSVC_RUNTIME_LIBRARY
                "MultiThreadedDLL$<$<CONFIG:Debug>:Debug>")
        else()
            set_property(TARGET dui_behaviour_tests PROPERTY MSVC_RUNTIME_LIBRARY
                "MultiThreaded$<$<CONFIG:Debug>:Debug>")
        endif()
    endif()
endif()
target_include_directories(dui_behaviour_tests PRIVATE
    "${CMAKE_CURRENT_LIST_DIR}/../include"
)
target_link_libraries(dui_behaviour_tests PRIVATE
    dui
    dui-cximage
    dui-webp
    png_static
    dui_skia_libs
    Catch2::Catch2WithMain
)
if(WIN32)
    target_link_libraries(dui_behaviour_tests PRIVATE
        Comctl32 Imm32 Opengl32 User32 shlwapi dwmapi
    )
endif()

add_test(NAME dui_event_dispatch COMMAND dui_behaviour_tests "[event-dispatch]")
add_test(NAME dui_weak_references COMMAND dui_behaviour_tests "[weak-references]")
add_test(NAME dui_control_tree COMMAND dui_behaviour_tests "[control-tree]")
if(NOT WIN32)
    add_test(NAME dui_notifications COMMAND dui_behaviour_tests "[notifications]")
endif()
add_test(NAME dui_layout_engine COMMAND dui_behaviour_tests "[layout]")
add_test(NAME dui_hit_testing COMMAND dui_behaviour_tests "[hit-test]")
add_test(NAME dui_stress_robustness COMMAND dui_behaviour_tests "[stress]")
add_test(NAME dui_accessibility_model COMMAND dui_behaviour_tests "[accessibility-model]")
add_test(NAME dui_control_factory_ownership COMMAND dui_behaviour_tests "[control-factory-ownership]")
add_test(NAME dui_borrowed_children COMMAND dui_behaviour_tests "[borrowed-children]")
add_test(NAME dui_combo_button_ownership COMMAND dui_behaviour_tests "[combo-button-ownership]")
add_test(NAME dui_control_preinit_ownership COMMAND dui_behaviour_tests "[control-preinit-ownership]")
add_test(NAME dui_native_wrapper_ownership COMMAND dui_behaviour_tests "[native-wrapper-ownership]")
add_test(NAME dui_window_root_ownership COMMAND dui_behaviour_tests "[window-root-ownership]")
# Two contracts that were failing when these groups were written (a dispatch that
# removed a callback which had not run yet, and a detached child keeping its
# parent). They stay separate entries on purpose: each is a single, independently
# failable rule, so if one breaks again the other groups still report normally.
add_test(NAME dui_event_dispatch_removal COMMAND dui_behaviour_tests "[event-dispatch-removal]")
add_test(NAME dui_control_tree_detach COMMAND dui_behaviour_tests "[control-tree-detach]")

if(DUI_RUN_GUI_TESTS)
    add_executable(dui_gui_tests
        gui_tests.cpp
    )
    target_compile_features(dui_gui_tests PRIVATE cxx_std_20)
    target_compile_definitions(dui_gui_tests PRIVATE
        DUI_TEST_SOURCE_ROOT="${CMAKE_CURRENT_SOURCE_DIR}/.."
    )
    if(WIN32)
        target_compile_definitions(dui_gui_tests PRIVATE UNICODE _UNICODE)
        if(MSVC)
            if(DUI_MD)
                set_property(TARGET dui_gui_tests PROPERTY MSVC_RUNTIME_LIBRARY
                    "MultiThreadedDLL$<$<CONFIG:Debug>:Debug>")
            else()
                set_property(TARGET dui_gui_tests PROPERTY MSVC_RUNTIME_LIBRARY
                    "MultiThreaded$<$<CONFIG:Debug>:Debug>")
            endif()
        endif()
    endif()
    target_include_directories(dui_gui_tests PRIVATE
        "${CMAKE_CURRENT_LIST_DIR}/../include"
    )
    target_link_libraries(dui_gui_tests PRIVATE
        dui
        dui-cximage
        dui-webp
        png_static
        dui_skia_libs
        Catch2::Catch2WithMain
    )
    add_test(NAME dui_gui_tests COMMAND dui_gui_tests "[gui]")
    add_test(NAME dui_gui_lifecycle COMMAND dui_gui_tests "[gui-lifecycle]")
    add_test(NAME dui_gui_clipboard COMMAND dui_gui_tests "[gui-clipboard]")
    add_test(NAME dui_gui_focus_keyboard COMMAND dui_gui_tests "[gui-focus-keyboard]")
    set_tests_properties(dui_gui_tests dui_gui_lifecycle dui_gui_clipboard dui_gui_focus_keyboard PROPERTIES LABELS "gui")
endif()

if(DUI_BUILD_BENCHMARKS)
    add_executable(dui_benchmarks
        benchmarks.cpp
    )
    target_compile_features(dui_benchmarks PRIVATE cxx_std_20)
    target_compile_definitions(dui_benchmarks PRIVATE
        DUI_TEST_SOURCE_ROOT="${CMAKE_CURRENT_SOURCE_DIR}/.."
        DUI_BENCHMARK_ARCH="${CMAKE_SYSTEM_PROCESSOR}"
    )
    target_include_directories(dui_benchmarks PRIVATE
        "${CMAKE_CURRENT_LIST_DIR}/../include"
    )
    target_link_libraries(dui_benchmarks PRIVATE
        dui
        dui-cximage
        dui-webp
        png_static
        dui_skia_libs
    )
    if(WIN32)
        target_link_libraries(dui_benchmarks PRIVATE
            Comctl32 Imm32 Opengl32 Psapi User32 shlwapi
        )
    endif()
endif()

if(DUI_RUN_GOLDEN_TESTS)
    add_executable(dui_golden_tests
        golden_tests.cpp
    )
    if(APPLE)
        set(DUI_GOLDEN_PLATFORM "macos")
    elseif(WIN32)
        set(DUI_GOLDEN_PLATFORM "windows")
    elseif(CMAKE_SYSTEM_NAME STREQUAL "FreeBSD")
        set(DUI_GOLDEN_PLATFORM "freebsd")
    else()
        set(DUI_GOLDEN_PLATFORM "linux")
    endif()
    target_compile_features(dui_golden_tests PRIVATE cxx_std_20)
    target_compile_definitions(dui_golden_tests PRIVATE
        DUI_TEST_SOURCE_ROOT="${CMAKE_CURRENT_SOURCE_DIR}/.."
        DUI_GOLDEN_PLATFORM="${DUI_GOLDEN_PLATFORM}"
        DUI_GOLDEN_ARCH="${CMAKE_SYSTEM_PROCESSOR}"
    )
    target_include_directories(dui_golden_tests PRIVATE
        "${CMAKE_CURRENT_LIST_DIR}/../include"
    )
    target_link_libraries(dui_golden_tests PRIVATE
        dui
        dui-cximage
        dui-webp
        png_static
        dui_skia_libs
        Catch2::Catch2WithMain
    )
    if(WIN32)
        target_link_libraries(dui_golden_tests PRIVATE
            Comctl32 Imm32 Opengl32 User32 shlwapi
        )
    endif()
    add_test(NAME dui_golden_rendering COMMAND dui_golden_tests "[golden]")
    set_tests_properties(dui_golden_rendering PROPERTIES LABELS "golden")
endif()

if(DUI_BUILD_FUZZERS)
    add_executable(dui_fuzz_parsers
        fuzz_driver.cpp
        fuzz_parsers.cpp
    )
    target_compile_features(dui_fuzz_parsers PRIVATE cxx_std_20)
    target_include_directories(dui_fuzz_parsers PRIVATE
        "${CMAKE_CURRENT_LIST_DIR}/../include"
    )
    target_link_libraries(dui_fuzz_parsers PRIVATE
        dui
        dui-cximage
        dui-webp
        png_static
        dui_skia_libs
    )
    if(WIN32)
        target_link_libraries(dui_fuzz_parsers PRIVATE
            Comctl32 Imm32 Opengl32 User32 shlwapi
        )
    endif()
endif()
