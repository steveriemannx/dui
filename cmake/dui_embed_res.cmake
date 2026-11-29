# Embed resources into the executable. Generates "embedded_resources.inc" in the
# build directory; embedded resources are accessed directly from memory at runtime.
#
# Usage in example CMakeLists.txt:
#   set(EMBED_RES_DIR "${DUI_ROOT}/resources")
#   include(dui_embed_res.cmake)
#
# In your code (exactly one .cpp of the executable):
#   #include "embedded_resources.inc"
#   ui::GlobalManager::Instance().Startup(
#       ui::MemoryResParam(EmbeddedResources()));
#
# Note: the resource files are collected with file(GLOB_RECURSE) at configure
# time; after adding new files to the resources directory, re-run cmake.
#
# Tool:
#   - Windows : compiled at configure time into build/tools/embed_resources.exe when
#               missing or the sources changed (run inside the vcvarsall environment)
#   - Others  : compiled from tools/embed_resources.cpp at build time.

if(NOT DEFINED EMBED_RES_DIR)
    set(EMBED_RES_DIR "${DUI_ROOT}/resources")
endif()

# Optional subset of resources to embed. When EMBED_RES_PATHS is set (list of
# paths, absolute or relative to EMBED_RES_DIR), only those subpaths are
# embedded; otherwise the whole EMBED_RES_DIR tree is embedded (default).
# This lets an example package just the common (theme global.xml / public /
# fonts) resources plus its own project resources, instead of everything.
set(EMBED_RES_FILTERS)
if(DEFINED EMBED_RES_PATHS)
    foreach(_p ${EMBED_RES_PATHS})
        if(DUI_EXAMPLE_THEME AND "${_p}" MATCHES "^themes/default(/|$)")
            string(REPLACE "themes/default" "themes/${DUI_EXAMPLE_THEME}" _p "${_p}")
        endif()
        if(IS_ABSOLUTE "${_p}")
            file(RELATIVE_PATH _relp "${EMBED_RES_DIR}" "${_p}")
        else()
            set(_relp "${_p}")
        endif()
        list(APPEND EMBED_RES_FILTERS "${_relp}")
    endforeach()
endif()

set(TOOL_SRC "${DUI_SRC_ROOT_DIR}/tools/embed_resources.cpp")
set(GENERATED_INC "${CMAKE_CURRENT_BINARY_DIR}/embedded_resources.inc")

if(DUI_OS_WINDOWS)
    # Windows: compiled at configure time when missing or the sources changed
    set(TOOL_EXE "${CMAKE_BINARY_DIR}/tools/embed_resources.exe")
    set(EMBED_RES_TOOL_DEP "${TOOL_EXE}")
    file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/tools")

    if("${TOOL_SRC}" IS_NEWER_THAN "${TOOL_EXE}")
        message(STATUS "Rebuilding embed_resources.exe (source changed)")
        dui_build_msvc_tool(_tool_ok "${TOOL_SRC}" "${TOOL_EXE}" "")
        if(NOT _tool_ok)
            message(WARNING "Failed to rebuild embed_resources.exe automatically.\n"
                            "Compile it manually in a VS Developer Command Prompt:\n"
                            "  cl /nologo /std:c++17 /O2 /EHsc tools/embed_resources.cpp /Fe:build/tools/embed_resources.exe")
        endif()
    endif()

    if(NOT EXISTS "${TOOL_EXE}")
        message(FATAL_ERROR "embed_resources.exe not found at ${TOOL_EXE}.\n"
                "Compile it manually in a VS Developer Command Prompt:\n"
                "  cl /nologo /std:c++17 /O2 /EHsc tools/embed_resources.cpp /Fe:build/tools/embed_resources.exe")
    endif()
else()
    # macOS / Linux / FreeBSD: build the tool as a normal executable target.
    #
    # It used to be an add_custom_command() OUTPUT declared from this file, and
    # this file is included from every example directory: the output is one file
    # in the build tree, so each example added a rule for it. The Makefile
    # generators silently keep one of the duplicates, but Ninja rejects the whole
    # graph with "multiple rules generate <build>/tools/embed_resources". One
    # target is defined by the first directory that includes this file (targets
    # are global, so the others see it) and every embed command depends on it.
    if(NOT TARGET dui_embed_resources_tool)
        add_executable(dui_embed_resources_tool "${TOOL_SRC}")
        set_target_properties(dui_embed_resources_tool PROPERTIES
            CXX_STANDARD 17
            CXX_STANDARD_REQUIRED ON
            EXCLUDE_FROM_ALL TRUE)
    endif()
    set(TOOL_EXE "$<TARGET_FILE:dui_embed_resources_tool>")
    # A target name in DEPENDS adds the target-level dependency (the tool is
    # built first) plus the file-level one (the embed step re-runs when the tool
    # is rebuilt); the path may live in another directory's binary dir.
    set(EMBED_RES_TOOL_DEP dui_embed_resources_tool)
endif()

# Collect the resource files as dependencies.
# EMBED_RES_PATHS entries are either single files (e.g. themes/windows11/global.xml)
# or directories (e.g. themes/windows11/public); a plain GLOB_RECURSE over a
# directory path matches nothing, so resolve the directory contents recursively
# (otherwise editing a file inside such a folder never re-runs the embed step).
if(DEFINED EMBED_RES_PATHS)
    set(RES_FILES)
    foreach(_p ${EMBED_RES_PATHS})
        if(IS_ABSOLUTE "${_p}")
            set(_match "${_p}")
        else()
            set(_match "${EMBED_RES_DIR}/${_p}")
        endif()
        if(IS_DIRECTORY "${_match}")
            file(GLOB_RECURSE _sub "${_match}/*")
        else()
            set(_sub "${_match}")
        endif()
        list(APPEND RES_FILES ${_sub})
    endforeach()
else()
    file(GLOB_RECURSE RES_FILES "${EMBED_RES_DIR}/*")
endif()

# Generate the embedded resources .inc
add_custom_command(
    OUTPUT "${GENERATED_INC}"
    COMMAND "${TOOL_EXE}" "${EMBED_RES_DIR}" "${GENERATED_INC}" ${EMBED_RES_FILTERS}
    DEPENDS ${EMBED_RES_TOOL_DEP} ${RES_FILES}
    COMMENT "Embedding resources from ${EMBED_RES_DIR}"
)

add_custom_target("${PROJECT_NAME}_embed_res" DEPENDS "${GENERATED_INC}")
list(APPEND DUI_GENERATED_INCLUDE_DIRS "${CMAKE_CURRENT_BINARY_DIR}")

# Kept for callers that still read it; dui_finalize_app() wires the dependency onto the
# application target by name, so nothing has to consume this any more.
set(DUI_EMBED_RES_SRC "${GENERATED_INC}" CACHE INTERNAL "")
