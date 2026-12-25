cmake_minimum_required(VERSION 3.16)

if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "Prevented in-tree build. Please create a build directory outside of the source code and run \"cmake -S ${CMAKE_SOURCE_DIR} -B .\" from there")
endif()

# dui
# MSVC runtime library flags are selected by an abstraction.
set(CMAKE_POLICY_DEFAULT_CMP0091 NEW)
if("${DUI_MD}" STREQUAL "ON")
    # MD/MDd
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreadedDLL$<$<CONFIG:Debug>:Debug>")
else()
    # MT/MTd
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()
# dui end

project(webp C)

if(MSVC)
    add_compile_options("/utf-8")
    add_definitions(-DUNICODE -D_UNICODE)
endif()

# dui
get_filename_component(DUI_SRC_ROOT_DIR "${CMAKE_CURRENT_LIST_DIR}/../../" ABSOLUTE)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${DUI_LIB_PATH}/")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${DUI_LIB_PATH}/")

include_directories(${CMAKE_CURRENT_LIST_DIR})

aux_source_directory(${CMAKE_CURRENT_LIST_DIR}/src/dec DEC_SRC)
aux_source_directory(${CMAKE_CURRENT_LIST_DIR}/src/demux DEMUX_SRC)
aux_source_directory(${CMAKE_CURRENT_LIST_DIR}/src/dsp DSP_SRC)
aux_source_directory(${CMAKE_CURRENT_LIST_DIR}/src/enc ENC_SRC)
aux_source_directory(${CMAKE_CURRENT_LIST_DIR}/src/utils WEBP_UTILS_SRC)
aux_source_directory(${CMAKE_CURRENT_LIST_DIR}/src/webp WEBP_SRC)

add_library(dui-webp STATIC ${DEC_SRC} ${DEMUX_SRC} ${DSP_SRC} ${ENC_SRC} ${WEBP_UTILS_SRC} ${WEBP_SRC})
set_target_properties(dui-webp PROPERTIES EXPORT_NAME DuiWebp)
target_include_directories(dui-webp PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}
    ${DUI_SRC_ROOT_DIR}
    ${DUI_SRC_ROOT_DIR}/include
)
