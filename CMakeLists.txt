#[[*****************************************************************************
                        Codegen Annotated Source of Truth
————————————————————————————————————————————————————————————————————————————————

            ░░████████████░░████████████░░████████████░░████████████
            ░░████  ░░████░░████  ░░████░░████  ░░████    ░░████
            ░░████        ░░████  ░░████░░████            ░░████
            ░░████        ░░████████████░░████████████    ░░████
            ░░████        ░░████  ░░████        ░░████    ░░████
            ░░████  ░░████░░████  ░░████░░████  ░░████    ░░████
            ░░████████████░░████  ░░████░░████████████    ░░████

————————————————————————————————————————————————————————————————————————————————
                         FOR YOUR EYES ONLY, DO NOT EDIT
******************************************************************************]]

#[[
@file CMakeLists.txt
@brief END build manifest — a self-sufficient JAM GUI application.

Generated from project-info.md and cast/signing.md; every value traces to one table row.
Edit the table, run cast, then configure.
]]

# ==============================================================================
# TOOLCHAIN — language standard, platform targets, compile database
# ==============================================================================

cmake_minimum_required(VERSION 4.2.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON CACHE INTERNAL "")

cmake_host_system_information(RESULT CAST_TOTAL_MEMORY QUERY TOTAL_PHYSICAL_MEMORY)
cmake_host_system_information(RESULT CAST_LOGICAL_CORES QUERY NUMBER_OF_LOGICAL_CORES)
math(EXPR CAST_COMPILE_JOBS "${CAST_TOTAL_MEMORY} / 1280")

if(CAST_COMPILE_JOBS GREATER CAST_LOGICAL_CORES)
    set(CAST_COMPILE_JOBS ${CAST_LOGICAL_CORES})
endif()

set_property(GLOBAL PROPERTY JOB_POOLS compile=${CAST_COMPILE_JOBS})
set(CMAKE_JOB_POOL_COMPILE compile)
set(CMAKE_JOB_POOL_PRECOMPILE_HEADER compile)

option(CAST_SIGN "Run the codesign/notarize POST_BUILD chain on a Release build" ON)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "macOS deployment target")

if(APPLE)
    set(CMAKE_OSX_ARCHITECTURES "x86_64;arm64" CACHE STRING "macOS architectures")
    set(CAST_EXTRA_LANGUAGES OBJC OBJCXX)
elseif(WIN32)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<$<CONFIG:Debug,RelWithDebInfo>:Embedded>")
    set(CMAKE_RC_FLAGS "/C65001")
    set(CMAKE_NINJA_CMCLDEPS_RC OFF)
    set(CAST_EXTRA_LANGUAGES "")
endif()

# ==============================================================================
# PROJECT
# ==============================================================================

project(END
    VERSION "0.0.1"
    LANGUAGES C CXX ${CAST_EXTRA_LANGUAGES}
    DESCRIPTION "Ephemeral Nexus Display"
)

find_program(CAST_CCACHE ccache NO_CACHE REQUIRED)
get_property(CAST_LANGUAGES GLOBAL PROPERTY ENABLED_LANGUAGES)

foreach(CAST_LANGUAGE ${CAST_LANGUAGES})
    set(CMAKE_${CAST_LANGUAGE}_COMPILER_LAUNCHER "${CAST_CCACHE}")
endforeach()

message(STATUS "CAST: configuring ${PROJECT_NAME} ${PROJECT_VERSION}")

# ==============================================================================
# WARNINGS AND OPTIMIZATION — per-platform, per-configuration flag sets
# ==============================================================================

if(APPLE)
    set(CAST_RELEASE_COMPILE_FLAGS
-Wno-shadow;-Wno-unused-parameter;-Wno-float-equal;-Wno-sign-conversion;-Wno-switch-enum;-Wno-implicit-float-conversion;-O3;-flto=thin
    )
    set(CAST_RELEASE_LINK_FLAGS
-dead_strip;-Wl,-export_dynamic
    )
    set(CAST_DEBUG_COMPILE_FLAGS
-Wno-shadow;-Wno-unused-parameter;-Wno-float-equal;-Wno-sign-conversion;-Wno-switch-enum;-Wno-implicit-float-conversion;-O0;-g
    )
elseif(WIN32)
    set(CAST_RELEASE_COMPILE_FLAGS
/W4;/wd4456;/wd4459;/wd4100;/wd4189;/wd4505;/wd4267;/wd4065;/wd4244;/wd4996;/wd4611;/wd4324;/wd4200;/wd4702;/permissive-;/Zc:rvalueCast;/FC;/wd4661;/O2
    )
    set(CAST_RELEASE_LINK_FLAGS
/LTCG;/OPT:REF;/OPT:ICF
    )
    set(CAST_DEBUG_COMPILE_FLAGS
/W4;/wd4456;/wd4459;/wd4100;/wd4189;/wd4505;/wd4267;/wd4065;/wd4244;/wd4996;/wd4611;/wd4324;/wd4200;/wd4702;/permissive-;/Zc:rvalueCast;/FC;/wd4661;/Od
    )
endif()

# ==============================================================================
# PATHS — sibling frameworks and SDKs, resolved once
# ==============================================================================

set(CAST_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/../jam")
set(CAST_VULKAN_PATH "${CMAKE_CURRENT_SOURCE_DIR}/../../Vulkan")

find_package(Threads REQUIRED)

# ==============================================================================
# MODULES — JAM framework modules
# ==============================================================================

add_library(jam_core INTERFACE)
file(GLOB _jam_mod_sources_jam_core CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_core/jam_core.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_core/jam_core_*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_core/jam_core.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_core/jam_core_*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_core/jam_core.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_core/jam_core_*.cpp")
foreach(_jam_mod_src IN LISTS _jam_mod_sources_jam_core)
    if(APPLE)
        string(REGEX REPLACE "\\.cpp$" ".mm" _jam_mod_mm "${_jam_mod_src}")
        if(NOT "${_jam_mod_mm}" STREQUAL "${_jam_mod_src}" AND EXISTS "${_jam_mod_mm}")
            set(_jam_mod_src "${_jam_mod_mm}")
        endif()
    endif()
    target_sources(jam_core INTERFACE "${_jam_mod_src}")
    set_source_files_properties("${_jam_mod_src}" PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
    if("${_jam_mod_src}" MATCHES "\\.c$")
        set_source_files_properties("${_jam_mod_src}" PROPERTIES LANGUAGE C C_STANDARD 11 C_STANDARD_REQUIRED ON)
        if(MSVC AND NOT CMAKE_C_COMPILER_ID MATCHES "Clang")
            set_source_files_properties("${_jam_mod_src}" PROPERTIES COMPILE_OPTIONS "/experimental:c11atomics")
        endif()
    endif()
endforeach()
target_include_directories(jam_core INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/../jam")
target_compile_definitions(jam_core INTERFACE
    JAM_MODULE_AVAILABLE_jam_core=1
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG=1>
)

add_library(jam_events INTERFACE)
file(GLOB _jam_mod_sources_jam_events CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_events/jam_events.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_events/jam_events_*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_events/jam_events.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_events/jam_events_*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_events/jam_events.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_events/jam_events_*.cpp")
foreach(_jam_mod_src IN LISTS _jam_mod_sources_jam_events)
    if(APPLE)
        string(REGEX REPLACE "\\.cpp$" ".mm" _jam_mod_mm "${_jam_mod_src}")
        if(NOT "${_jam_mod_mm}" STREQUAL "${_jam_mod_src}" AND EXISTS "${_jam_mod_mm}")
            set(_jam_mod_src "${_jam_mod_mm}")
        endif()
    endif()
    target_sources(jam_events INTERFACE "${_jam_mod_src}")
    set_source_files_properties("${_jam_mod_src}" PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
    if("${_jam_mod_src}" MATCHES "\\.c$")
        set_source_files_properties("${_jam_mod_src}" PROPERTIES LANGUAGE C C_STANDARD 11 C_STANDARD_REQUIRED ON)
        if(MSVC AND NOT CMAKE_C_COMPILER_ID MATCHES "Clang")
            set_source_files_properties("${_jam_mod_src}" PROPERTIES COMPILE_OPTIONS "/experimental:c11atomics")
        endif()
    endif()
endforeach()
target_include_directories(jam_events INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/../jam")
target_compile_definitions(jam_events INTERFACE
    JAM_MODULE_AVAILABLE_jam_events=1
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG=1>
)

add_library(jam_data_structures INTERFACE)
file(GLOB _jam_mod_sources_jam_data_structures CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_data_structures/jam_data_structures.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_data_structures/jam_data_structures_*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_data_structures/jam_data_structures.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_data_structures/jam_data_structures_*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_data_structures/jam_data_structures.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_data_structures/jam_data_structures_*.cpp")
foreach(_jam_mod_src IN LISTS _jam_mod_sources_jam_data_structures)
    if(APPLE)
        string(REGEX REPLACE "\\.cpp$" ".mm" _jam_mod_mm "${_jam_mod_src}")
        if(NOT "${_jam_mod_mm}" STREQUAL "${_jam_mod_src}" AND EXISTS "${_jam_mod_mm}")
            set(_jam_mod_src "${_jam_mod_mm}")
        endif()
    endif()
    target_sources(jam_data_structures INTERFACE "${_jam_mod_src}")
    set_source_files_properties("${_jam_mod_src}" PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
    if("${_jam_mod_src}" MATCHES "\\.c$")
        set_source_files_properties("${_jam_mod_src}" PROPERTIES LANGUAGE C C_STANDARD 11 C_STANDARD_REQUIRED ON)
        if(MSVC AND NOT CMAKE_C_COMPILER_ID MATCHES "Clang")
            set_source_files_properties("${_jam_mod_src}" PROPERTIES COMPILE_OPTIONS "/experimental:c11atomics")
        endif()
    endif()
endforeach()
target_include_directories(jam_data_structures INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/../jam")
target_compile_definitions(jam_data_structures INTERFACE
    JAM_MODULE_AVAILABLE_jam_data_structures=1
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG=1>
)

add_library(jam_document INTERFACE)
file(GLOB _jam_mod_sources_jam_document CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_document/jam_document.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_document/jam_document_*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_document/jam_document.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_document/jam_document_*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_document/jam_document.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_document/jam_document_*.cpp")
foreach(_jam_mod_src IN LISTS _jam_mod_sources_jam_document)
    if(APPLE)
        string(REGEX REPLACE "\\.cpp$" ".mm" _jam_mod_mm "${_jam_mod_src}")
        if(NOT "${_jam_mod_mm}" STREQUAL "${_jam_mod_src}" AND EXISTS "${_jam_mod_mm}")
            set(_jam_mod_src "${_jam_mod_mm}")
        endif()
    endif()
    target_sources(jam_document INTERFACE "${_jam_mod_src}")
    set_source_files_properties("${_jam_mod_src}" PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
    if("${_jam_mod_src}" MATCHES "\\.c$")
        set_source_files_properties("${_jam_mod_src}" PROPERTIES LANGUAGE C C_STANDARD 11 C_STANDARD_REQUIRED ON)
        if(MSVC AND NOT CMAKE_C_COMPILER_ID MATCHES "Clang")
            set_source_files_properties("${_jam_mod_src}" PROPERTIES COMPILE_OPTIONS "/experimental:c11atomics")
        endif()
    endif()
endforeach()
target_include_directories(jam_document INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/../jam")
target_compile_definitions(jam_document INTERFACE
    JAM_MODULE_AVAILABLE_jam_document=1
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG=1>
)

add_library(jam_web INTERFACE)
file(GLOB _jam_mod_sources_jam_web CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_web/jam_web.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_web/jam_web_*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_web/jam_web.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_web/jam_web_*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_web/jam_web.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_web/jam_web_*.cpp")
foreach(_jam_mod_src IN LISTS _jam_mod_sources_jam_web)
    if(APPLE)
        string(REGEX REPLACE "\\.cpp$" ".mm" _jam_mod_mm "${_jam_mod_src}")
        if(NOT "${_jam_mod_mm}" STREQUAL "${_jam_mod_src}" AND EXISTS "${_jam_mod_mm}")
            set(_jam_mod_src "${_jam_mod_mm}")
        endif()
    endif()
    target_sources(jam_web INTERFACE "${_jam_mod_src}")
    set_source_files_properties("${_jam_mod_src}" PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
    if("${_jam_mod_src}" MATCHES "\\.c$")
        set_source_files_properties("${_jam_mod_src}" PROPERTIES LANGUAGE C C_STANDARD 11 C_STANDARD_REQUIRED ON)
        if(MSVC AND NOT CMAKE_C_COMPILER_ID MATCHES "Clang")
            set_source_files_properties("${_jam_mod_src}" PROPERTIES COMPILE_OPTIONS "/experimental:c11atomics")
        endif()
    endif()
endforeach()
target_include_directories(jam_web INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/../jam")
target_compile_definitions(jam_web INTERFACE
    JAM_MODULE_AVAILABLE_jam_web=1
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG=1>
)

add_library(jam_style INTERFACE)
file(GLOB _jam_mod_sources_jam_style CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_style/jam_style.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_style/jam_style_*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_style/jam_style.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_style/jam_style_*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_style/jam_style.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_style/jam_style_*.cpp")
foreach(_jam_mod_src IN LISTS _jam_mod_sources_jam_style)
    if(APPLE)
        string(REGEX REPLACE "\\.cpp$" ".mm" _jam_mod_mm "${_jam_mod_src}")
        if(NOT "${_jam_mod_mm}" STREQUAL "${_jam_mod_src}" AND EXISTS "${_jam_mod_mm}")
            set(_jam_mod_src "${_jam_mod_mm}")
        endif()
    endif()
    target_sources(jam_style INTERFACE "${_jam_mod_src}")
    set_source_files_properties("${_jam_mod_src}" PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
    if("${_jam_mod_src}" MATCHES "\\.c$")
        set_source_files_properties("${_jam_mod_src}" PROPERTIES LANGUAGE C C_STANDARD 11 C_STANDARD_REQUIRED ON)
        if(MSVC AND NOT CMAKE_C_COMPILER_ID MATCHES "Clang")
            set_source_files_properties("${_jam_mod_src}" PROPERTIES COMPILE_OPTIONS "/experimental:c11atomics")
        endif()
    endif()
endforeach()
target_include_directories(jam_style INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/../jam")
target_compile_definitions(jam_style INTERFACE
    JAM_MODULE_AVAILABLE_jam_style=1
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG=1>
)

add_library(jam_markdown INTERFACE)
file(GLOB _jam_mod_sources_jam_markdown CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_markdown/jam_markdown.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_markdown/jam_markdown_*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_markdown/jam_markdown.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_markdown/jam_markdown_*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_markdown/jam_markdown.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_markdown/jam_markdown_*.cpp")
foreach(_jam_mod_src IN LISTS _jam_mod_sources_jam_markdown)
    if(APPLE)
        string(REGEX REPLACE "\\.cpp$" ".mm" _jam_mod_mm "${_jam_mod_src}")
        if(NOT "${_jam_mod_mm}" STREQUAL "${_jam_mod_src}" AND EXISTS "${_jam_mod_mm}")
            set(_jam_mod_src "${_jam_mod_mm}")
        endif()
    endif()
    target_sources(jam_markdown INTERFACE "${_jam_mod_src}")
    set_source_files_properties("${_jam_mod_src}" PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
    if("${_jam_mod_src}" MATCHES "\\.c$")
        set_source_files_properties("${_jam_mod_src}" PROPERTIES LANGUAGE C C_STANDARD 11 C_STANDARD_REQUIRED ON)
        if(MSVC AND NOT CMAKE_C_COMPILER_ID MATCHES "Clang")
            set_source_files_properties("${_jam_mod_src}" PROPERTIES COMPILE_OPTIONS "/experimental:c11atomics")
        endif()
    endif()
endforeach()
target_include_directories(jam_markdown INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/../jam")
target_compile_definitions(jam_markdown INTERFACE
    JAM_MODULE_AVAILABLE_jam_markdown=1
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG=1>
)

add_library(jam_graphics INTERFACE)
file(GLOB _jam_mod_sources_jam_graphics CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_graphics/jam_graphics.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_graphics/jam_graphics_*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_graphics/jam_graphics.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_graphics/jam_graphics_*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_graphics/jam_graphics.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_graphics/jam_graphics_*.cpp")
foreach(_jam_mod_src IN LISTS _jam_mod_sources_jam_graphics)
    if(APPLE)
        string(REGEX REPLACE "\\.cpp$" ".mm" _jam_mod_mm "${_jam_mod_src}")
        if(NOT "${_jam_mod_mm}" STREQUAL "${_jam_mod_src}" AND EXISTS "${_jam_mod_mm}")
            set(_jam_mod_src "${_jam_mod_mm}")
        endif()
    endif()
    target_sources(jam_graphics INTERFACE "${_jam_mod_src}")
    set_source_files_properties("${_jam_mod_src}" PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
    if("${_jam_mod_src}" MATCHES "\\.c$")
        set_source_files_properties("${_jam_mod_src}" PROPERTIES LANGUAGE C C_STANDARD 11 C_STANDARD_REQUIRED ON)
        if(MSVC AND NOT CMAKE_C_COMPILER_ID MATCHES "Clang")
            set_source_files_properties("${_jam_mod_src}" PROPERTIES COMPILE_OPTIONS "/experimental:c11atomics")
        endif()
    endif()
endforeach()
target_include_directories(jam_graphics INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/../jam")
target_compile_definitions(jam_graphics INTERFACE
    JAM_MODULE_AVAILABLE_jam_graphics=1
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG=1>
)

add_library(jam_vulkan INTERFACE)
file(GLOB _jam_mod_sources_jam_vulkan CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_vulkan/jam_vulkan.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_vulkan/jam_vulkan_*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_vulkan/jam_vulkan.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_vulkan/jam_vulkan_*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_vulkan/jam_vulkan.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_vulkan/jam_vulkan_*.cpp")
foreach(_jam_mod_src IN LISTS _jam_mod_sources_jam_vulkan)
    if(APPLE)
        string(REGEX REPLACE "\\.cpp$" ".mm" _jam_mod_mm "${_jam_mod_src}")
        if(NOT "${_jam_mod_mm}" STREQUAL "${_jam_mod_src}" AND EXISTS "${_jam_mod_mm}")
            set(_jam_mod_src "${_jam_mod_mm}")
        endif()
    endif()
    target_sources(jam_vulkan INTERFACE "${_jam_mod_src}")
    set_source_files_properties("${_jam_mod_src}" PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
    if("${_jam_mod_src}" MATCHES "\\.c$")
        set_source_files_properties("${_jam_mod_src}" PROPERTIES LANGUAGE C C_STANDARD 11 C_STANDARD_REQUIRED ON)
        if(MSVC AND NOT CMAKE_C_COMPILER_ID MATCHES "Clang")
            set_source_files_properties("${_jam_mod_src}" PROPERTIES COMPILE_OPTIONS "/experimental:c11atomics")
        endif()
    endif()
endforeach()
target_include_directories(jam_vulkan INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/../jam")
target_compile_definitions(jam_vulkan INTERFACE
    JAM_MODULE_AVAILABLE_jam_vulkan=1
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG=1>
)

add_library(jam_gui_basics INTERFACE)
file(GLOB _jam_mod_sources_jam_gui_basics CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_gui_basics/jam_gui_basics.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_gui_basics/jam_gui_basics_*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_gui_basics/jam_gui_basics.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_gui_basics/jam_gui_basics_*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_gui_basics/jam_gui_basics.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_gui_basics/jam_gui_basics_*.cpp")
foreach(_jam_mod_src IN LISTS _jam_mod_sources_jam_gui_basics)
    if(APPLE)
        string(REGEX REPLACE "\\.cpp$" ".mm" _jam_mod_mm "${_jam_mod_src}")
        if(NOT "${_jam_mod_mm}" STREQUAL "${_jam_mod_src}" AND EXISTS "${_jam_mod_mm}")
            set(_jam_mod_src "${_jam_mod_mm}")
        endif()
    endif()
    target_sources(jam_gui_basics INTERFACE "${_jam_mod_src}")
    set_source_files_properties("${_jam_mod_src}" PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
    if("${_jam_mod_src}" MATCHES "\\.c$")
        set_source_files_properties("${_jam_mod_src}" PROPERTIES LANGUAGE C C_STANDARD 11 C_STANDARD_REQUIRED ON)
        if(MSVC AND NOT CMAKE_C_COMPILER_ID MATCHES "Clang")
            set_source_files_properties("${_jam_mod_src}" PROPERTIES COMPILE_OPTIONS "/experimental:c11atomics")
        endif()
    endif()
endforeach()
target_include_directories(jam_gui_basics INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/../jam")
target_compile_definitions(jam_gui_basics INTERFACE
    JAM_MODULE_AVAILABLE_jam_gui_basics=1
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG=1>
)

add_library(jam_animation INTERFACE)
file(GLOB _jam_mod_sources_jam_animation CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_animation/jam_animation.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_animation/jam_animation_*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_animation/jam_animation.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_animation/jam_animation_*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_animation/jam_animation.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_animation/jam_animation_*.cpp")
foreach(_jam_mod_src IN LISTS _jam_mod_sources_jam_animation)
    if(APPLE)
        string(REGEX REPLACE "\\.cpp$" ".mm" _jam_mod_mm "${_jam_mod_src}")
        if(NOT "${_jam_mod_mm}" STREQUAL "${_jam_mod_src}" AND EXISTS "${_jam_mod_mm}")
            set(_jam_mod_src "${_jam_mod_mm}")
        endif()
    endif()
    target_sources(jam_animation INTERFACE "${_jam_mod_src}")
    set_source_files_properties("${_jam_mod_src}" PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
    if("${_jam_mod_src}" MATCHES "\\.c$")
        set_source_files_properties("${_jam_mod_src}" PROPERTIES LANGUAGE C C_STANDARD 11 C_STANDARD_REQUIRED ON)
        if(MSVC AND NOT CMAKE_C_COMPILER_ID MATCHES "Clang")
            set_source_files_properties("${_jam_mod_src}" PROPERTIES COMPILE_OPTIONS "/experimental:c11atomics")
        endif()
    endif()
endforeach()
target_include_directories(jam_animation INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/../jam")
target_compile_definitions(jam_animation INTERFACE
    JAM_MODULE_AVAILABLE_jam_animation=1
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG=1>
)

add_library(jam_debug INTERFACE)
file(GLOB _jam_mod_sources_jam_debug CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_debug/jam_debug.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_debug/jam_debug_*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_debug/jam_debug.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_debug/jam_debug_*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_debug/jam_debug.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_debug/jam_debug_*.cpp")
foreach(_jam_mod_src IN LISTS _jam_mod_sources_jam_debug)
    if(APPLE)
        string(REGEX REPLACE "\\.cpp$" ".mm" _jam_mod_mm "${_jam_mod_src}")
        if(NOT "${_jam_mod_mm}" STREQUAL "${_jam_mod_src}" AND EXISTS "${_jam_mod_mm}")
            set(_jam_mod_src "${_jam_mod_mm}")
        endif()
    endif()
    target_sources(jam_debug INTERFACE "${_jam_mod_src}")
    set_source_files_properties("${_jam_mod_src}" PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
    if("${_jam_mod_src}" MATCHES "\\.c$")
        set_source_files_properties("${_jam_mod_src}" PROPERTIES LANGUAGE C C_STANDARD 11 C_STANDARD_REQUIRED ON)
        if(MSVC AND NOT CMAKE_C_COMPILER_ID MATCHES "Clang")
            set_source_files_properties("${_jam_mod_src}" PROPERTIES COMPILE_OPTIONS "/experimental:c11atomics")
        endif()
    endif()
endforeach()
target_include_directories(jam_debug INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/../jam")
target_compile_definitions(jam_debug INTERFACE
    JAM_MODULE_AVAILABLE_jam_debug=1
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG=1>
)

add_library(jam_audio_basics INTERFACE)
file(GLOB _jam_mod_sources_jam_audio_basics CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_audio_basics/jam_audio_basics.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_audio_basics/jam_audio_basics_*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_audio_basics/jam_audio_basics.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_audio_basics/jam_audio_basics_*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_audio_basics/jam_audio_basics.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_audio_basics/jam_audio_basics_*.cpp")
foreach(_jam_mod_src IN LISTS _jam_mod_sources_jam_audio_basics)
    if(APPLE)
        string(REGEX REPLACE "\\.cpp$" ".mm" _jam_mod_mm "${_jam_mod_src}")
        if(NOT "${_jam_mod_mm}" STREQUAL "${_jam_mod_src}" AND EXISTS "${_jam_mod_mm}")
            set(_jam_mod_src "${_jam_mod_mm}")
        endif()
    endif()
    target_sources(jam_audio_basics INTERFACE "${_jam_mod_src}")
    set_source_files_properties("${_jam_mod_src}" PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
    if("${_jam_mod_src}" MATCHES "\\.c$")
        set_source_files_properties("${_jam_mod_src}" PROPERTIES LANGUAGE C C_STANDARD 11 C_STANDARD_REQUIRED ON)
        if(MSVC AND NOT CMAKE_C_COMPILER_ID MATCHES "Clang")
            set_source_files_properties("${_jam_mod_src}" PROPERTIES COMPILE_OPTIONS "/experimental:c11atomics")
        endif()
    endif()
endforeach()
target_include_directories(jam_audio_basics INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/../jam")
target_compile_definitions(jam_audio_basics INTERFACE
    JAM_MODULE_AVAILABLE_jam_audio_basics=1
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG=1>
)

add_library(jam_audio_devices INTERFACE)
file(GLOB _jam_mod_sources_jam_audio_devices CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_audio_devices/jam_audio_devices.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_audio_devices/jam_audio_devices_*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_audio_devices/jam_audio_devices.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_audio_devices/jam_audio_devices_*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_audio_devices/jam_audio_devices.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_audio_devices/jam_audio_devices_*.cpp")
foreach(_jam_mod_src IN LISTS _jam_mod_sources_jam_audio_devices)
    if(APPLE)
        string(REGEX REPLACE "\\.cpp$" ".mm" _jam_mod_mm "${_jam_mod_src}")
        if(NOT "${_jam_mod_mm}" STREQUAL "${_jam_mod_src}" AND EXISTS "${_jam_mod_mm}")
            set(_jam_mod_src "${_jam_mod_mm}")
        endif()
    endif()
    target_sources(jam_audio_devices INTERFACE "${_jam_mod_src}")
    set_source_files_properties("${_jam_mod_src}" PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
    if("${_jam_mod_src}" MATCHES "\\.c$")
        set_source_files_properties("${_jam_mod_src}" PROPERTIES LANGUAGE C C_STANDARD 11 C_STANDARD_REQUIRED ON)
        if(MSVC AND NOT CMAKE_C_COMPILER_ID MATCHES "Clang")
            set_source_files_properties("${_jam_mod_src}" PROPERTIES COMPILE_OPTIONS "/experimental:c11atomics")
        endif()
    endif()
endforeach()
target_include_directories(jam_audio_devices INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/../jam")
target_compile_definitions(jam_audio_devices INTERFACE
    JAM_MODULE_AVAILABLE_jam_audio_devices=1
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG=1>
)

add_library(jam_audio_formats INTERFACE)
file(GLOB _jam_mod_sources_jam_audio_formats CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_audio_formats/jam_audio_formats.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_audio_formats/jam_audio_formats_*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_audio_formats/jam_audio_formats.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_audio_formats/jam_audio_formats_*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_audio_formats/jam_audio_formats.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_audio_formats/jam_audio_formats_*.cpp")
foreach(_jam_mod_src IN LISTS _jam_mod_sources_jam_audio_formats)
    if(APPLE)
        string(REGEX REPLACE "\\.cpp$" ".mm" _jam_mod_mm "${_jam_mod_src}")
        if(NOT "${_jam_mod_mm}" STREQUAL "${_jam_mod_src}" AND EXISTS "${_jam_mod_mm}")
            set(_jam_mod_src "${_jam_mod_mm}")
        endif()
    endif()
    target_sources(jam_audio_formats INTERFACE "${_jam_mod_src}")
    set_source_files_properties("${_jam_mod_src}" PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
    if("${_jam_mod_src}" MATCHES "\\.c$")
        set_source_files_properties("${_jam_mod_src}" PROPERTIES LANGUAGE C C_STANDARD 11 C_STANDARD_REQUIRED ON)
        if(MSVC AND NOT CMAKE_C_COMPILER_ID MATCHES "Clang")
            set_source_files_properties("${_jam_mod_src}" PROPERTIES COMPILE_OPTIONS "/experimental:c11atomics")
        endif()
    endif()
endforeach()
target_include_directories(jam_audio_formats INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/../jam")
target_compile_definitions(jam_audio_formats INTERFACE
    JAM_MODULE_AVAILABLE_jam_audio_formats=1
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG=1>
)

add_library(jam_audio_processors INTERFACE)
file(GLOB _jam_mod_sources_jam_audio_processors CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_audio_processors/jam_audio_processors.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_audio_processors/jam_audio_processors_*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_audio_processors/jam_audio_processors.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_audio_processors/jam_audio_processors_*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_audio_processors/jam_audio_processors.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_audio_processors/jam_audio_processors_*.cpp")
foreach(_jam_mod_src IN LISTS _jam_mod_sources_jam_audio_processors)
    if(APPLE)
        string(REGEX REPLACE "\\.cpp$" ".mm" _jam_mod_mm "${_jam_mod_src}")
        if(NOT "${_jam_mod_mm}" STREQUAL "${_jam_mod_src}" AND EXISTS "${_jam_mod_mm}")
            set(_jam_mod_src "${_jam_mod_mm}")
        endif()
    endif()
    target_sources(jam_audio_processors INTERFACE "${_jam_mod_src}")
    set_source_files_properties("${_jam_mod_src}" PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
    if("${_jam_mod_src}" MATCHES "\\.c$")
        set_source_files_properties("${_jam_mod_src}" PROPERTIES LANGUAGE C C_STANDARD 11 C_STANDARD_REQUIRED ON)
        if(MSVC AND NOT CMAKE_C_COMPILER_ID MATCHES "Clang")
            set_source_files_properties("${_jam_mod_src}" PROPERTIES COMPILE_OPTIONS "/experimental:c11atomics")
        endif()
    endif()
endforeach()
target_include_directories(jam_audio_processors INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/../jam")
target_compile_definitions(jam_audio_processors INTERFACE
    JAM_MODULE_AVAILABLE_jam_audio_processors=1
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG=1>
)

add_library(jam_audio_utils INTERFACE)
file(GLOB _jam_mod_sources_jam_audio_utils CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_audio_utils/jam_audio_utils.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_audio_utils/jam_audio_utils_*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_audio_utils/jam_audio_utils.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_audio_utils/jam_audio_utils_*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_audio_utils/jam_audio_utils.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_audio_utils/jam_audio_utils_*.cpp")
foreach(_jam_mod_src IN LISTS _jam_mod_sources_jam_audio_utils)
    if(APPLE)
        string(REGEX REPLACE "\\.cpp$" ".mm" _jam_mod_mm "${_jam_mod_src}")
        if(NOT "${_jam_mod_mm}" STREQUAL "${_jam_mod_src}" AND EXISTS "${_jam_mod_mm}")
            set(_jam_mod_src "${_jam_mod_mm}")
        endif()
    endif()
    target_sources(jam_audio_utils INTERFACE "${_jam_mod_src}")
    set_source_files_properties("${_jam_mod_src}" PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
    if("${_jam_mod_src}" MATCHES "\\.c$")
        set_source_files_properties("${_jam_mod_src}" PROPERTIES LANGUAGE C C_STANDARD 11 C_STANDARD_REQUIRED ON)
        if(MSVC AND NOT CMAKE_C_COMPILER_ID MATCHES "Clang")
            set_source_files_properties("${_jam_mod_src}" PROPERTIES COMPILE_OPTIONS "/experimental:c11atomics")
        endif()
    endif()
endforeach()
target_include_directories(jam_audio_utils INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/../jam")
target_compile_definitions(jam_audio_utils INTERFACE
    JAM_MODULE_AVAILABLE_jam_audio_utils=1
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG=1>
)

add_library(jam_terminal INTERFACE)
file(GLOB _jam_mod_sources_jam_terminal CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_terminal/jam_terminal.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_terminal/jam_terminal_*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_terminal/jam_terminal.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_terminal/jam_terminal_*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_terminal/jam_terminal.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_terminal/jam_terminal_*.cpp")
foreach(_jam_mod_src IN LISTS _jam_mod_sources_jam_terminal)
    if(APPLE)
        string(REGEX REPLACE "\\.cpp$" ".mm" _jam_mod_mm "${_jam_mod_src}")
        if(NOT "${_jam_mod_mm}" STREQUAL "${_jam_mod_src}" AND EXISTS "${_jam_mod_mm}")
            set(_jam_mod_src "${_jam_mod_mm}")
        endif()
    endif()
    target_sources(jam_terminal INTERFACE "${_jam_mod_src}")
    set_source_files_properties("${_jam_mod_src}" PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
    if("${_jam_mod_src}" MATCHES "\\.c$")
        set_source_files_properties("${_jam_mod_src}" PROPERTIES LANGUAGE C C_STANDARD 11 C_STANDARD_REQUIRED ON)
        if(MSVC AND NOT CMAKE_C_COMPILER_ID MATCHES "Clang")
            set_source_files_properties("${_jam_mod_src}" PROPERTIES COMPILE_OPTIONS "/experimental:c11atomics")
        endif()
    endif()
endforeach()
target_include_directories(jam_terminal INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/../jam")
target_compile_definitions(jam_terminal INTERFACE
    JAM_MODULE_AVAILABLE_jam_terminal=1
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG=1>
)

add_library(jam_profiler INTERFACE)
file(GLOB _jam_mod_sources_jam_profiler CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_profiler/jam_profiler.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_profiler/jam_profiler_*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_profiler/jam_profiler.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_profiler/jam_profiler_*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_profiler/jam_profiler.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_profiler/jam_profiler_*.cpp")
foreach(_jam_mod_src IN LISTS _jam_mod_sources_jam_profiler)
    if(APPLE)
        string(REGEX REPLACE "\\.cpp$" ".mm" _jam_mod_mm "${_jam_mod_src}")
        if(NOT "${_jam_mod_mm}" STREQUAL "${_jam_mod_src}" AND EXISTS "${_jam_mod_mm}")
            set(_jam_mod_src "${_jam_mod_mm}")
        endif()
    endif()
    target_sources(jam_profiler INTERFACE "${_jam_mod_src}")
    set_source_files_properties("${_jam_mod_src}" PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
    if("${_jam_mod_src}" MATCHES "\\.c$")
        set_source_files_properties("${_jam_mod_src}" PROPERTIES LANGUAGE C C_STANDARD 11 C_STANDARD_REQUIRED ON)
        if(MSVC AND NOT CMAKE_C_COMPILER_ID MATCHES "Clang")
            set_source_files_properties("${_jam_mod_src}" PROPERTIES COMPILE_OPTIONS "/experimental:c11atomics")
        endif()
    endif()
endforeach()
target_include_directories(jam_profiler INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/../jam")
target_compile_definitions(jam_profiler INTERFACE
    JAM_MODULE_AVAILABLE_jam_profiler=1
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG=1>
)


target_link_libraries(jam_core             INTERFACE Threads::Threads)
target_link_libraries(jam_events           INTERFACE jam_core)
target_link_libraries(jam_data_structures  INTERFACE jam_core jam_events)
target_link_libraries(jam_document         INTERFACE jam_core)
target_link_libraries(jam_web              INTERFACE jam_core)
target_link_libraries(jam_style            INTERFACE jam_core)
target_link_libraries(jam_markdown         INTERFACE jam_core jam_document jam_web)
target_link_libraries(jam_graphics         INTERFACE jam_core jam_data_structures jam_events jam_style)
target_link_libraries(jam_vulkan           INTERFACE jam_core jam_events jam_graphics jam_data_structures)
target_link_libraries(jam_gui_basics       INTERFACE jam_core jam_events jam_graphics jam_data_structures jam_style jam_document)
target_link_libraries(jam_animation        INTERFACE jam_core jam_events jam_graphics jam_gui_basics)
target_link_libraries(jam_debug            INTERFACE jam_core jam_events jam_data_structures jam_graphics jam_gui_basics jam_style)
target_link_libraries(jam_audio_basics     INTERFACE jam_core)
target_link_libraries(jam_audio_devices    INTERFACE jam_core jam_events jam_data_structures jam_audio_basics)
target_link_libraries(jam_audio_formats    INTERFACE jam_core jam_events jam_audio_basics)
target_link_libraries(jam_audio_processors INTERFACE jam_core jam_audio_basics jam_data_structures jam_gui_basics jam_markdown jam_style jam_web)
target_link_libraries(jam_audio_utils      INTERFACE jam_core jam_events jam_graphics jam_gui_basics jam_audio_basics jam_audio_devices jam_audio_formats jam_audio_processors)
target_link_libraries(jam_terminal         INTERFACE jam_core jam_events jam_data_structures)
target_link_libraries(jam_profiler         INTERFACE jam_core jam_markdown)

include("${CAST_MODULE_PATH}/generated/jam_Banner.cmake")

function(jam_link_module_libraries CAST_MODULE CAST_MODULE_FRAMEWORKS CAST_MODULE_WINDOWS_LIBS CAST_MODULE_LINUX_LIBS CAST_MODULE_SEARCH_PATHS)
    if(TARGET ${CAST_MODULE})
        string(REGEX MATCHALL "[^, \n]+" CAST_SEARCH_PATHS "${CAST_MODULE_SEARCH_PATHS}")
        list(TRANSFORM CAST_SEARCH_PATHS PREPEND "${CAST_MODULE_PATH}/${CAST_MODULE}/")
        target_include_directories(${CAST_MODULE} INTERFACE ${CAST_SEARCH_PATHS})

        if(APPLE)
            string(REGEX MATCHALL "[^, \n]+" CAST_LIBRARIES "${CAST_MODULE_FRAMEWORKS}")
            list(TRANSFORM CAST_LIBRARIES PREPEND "-framework ")
        elseif(WIN32)
            string(REGEX MATCHALL "[^, \n]+" CAST_LIBRARIES "${CAST_MODULE_WINDOWS_LIBS}")
        else()
            string(REGEX MATCHALL "[^, \n]+" CAST_LIBRARIES "${CAST_MODULE_LINUX_LIBS}")
        endif()

        target_link_libraries(${CAST_MODULE} INTERFACE ${CAST_LIBRARIES})
    endif()
endfunction()

jam_link_module_libraries(jam_animation              ""                                                              ""                                                                                         ""       "")
jam_link_module_libraries(jam_audio_basics           "Accelerate"                                                    ""                                                                                         ""       "")
jam_link_module_libraries(jam_audio_devices          "CoreAudio, CoreMIDI, AudioToolbox, CoreFoundation, Foundation" "ole32 winmm avrt ksuser dxguid"                                                           ""       "../sdk/ASIO")
jam_link_module_libraries(jam_audio_processors       "AudioToolbox, CoreFoundation, Cocoa"                           "user32"                                                                                   "dl"     "../sdk/CLAP ../sdk/VST2 ../sdk/VST3")
jam_link_module_libraries(jam_audio_utils            "CoreAudioKit, DiscRecording"                                   "ole32 oleaut32"                                                                           ""       "")
jam_link_module_libraries(jam_core                   "CoreFoundation, CoreServices, IOKit, Security"                 "advapi32 shell32 ole32 version ws2_32 iphlpapi user32 dbghelp"                            ""       "")
jam_link_module_libraries(jam_cryptography           "Security"                                                      "bcrypt"                                                                                   ""       "")
jam_link_module_libraries(jam_data_structures        ""                                                              ""                                                                                         ""       "")
jam_link_module_libraries(jam_debug                  ""                                                              ""                                                                                         ""       "")
jam_link_module_libraries(jam_document               ""                                                              ""                                                                                         ""       "")
jam_link_module_libraries(jam_js                     ""                                                              ""                                                                                         ""       "")
jam_link_module_libraries(jam_dsp                    "Accelerate"                                                    ""                                                                                         ""       "")
jam_link_module_libraries(jam_events                 "CoreFoundation, CoreServices"                                  "user32 ws2_32 shell32 ole32"                                                              ""       "")
jam_link_module_libraries(jam_finder                 ""                                                              ""                                                                                         ""       "")
jam_link_module_libraries(jam_fuzzy                  ""                                                              ""                                                                                         ""       "")
jam_link_module_libraries(jam_git                    ""                                                              ""                                                                                         ""       "")
jam_link_module_libraries(jam_graphics               "CoreText, CoreFoundation, CoreGraphics, CoreVideo, ImageIO"    "d2d1 dwmapi dwrite windowscodecs shlwapi ole32 user32"                                    ""       "fonts/freetype/include fonts/harfbuzz unicode/sheenbidi/Headers image_formats/zlib")
jam_link_module_libraries(jam_gui_basics             "Cocoa, CoreGraphics, QuartzCore"                               "dwmapi user32 imm32 gdi32 shell32 comctl32 ole32 oleaut32 runtimeobject uiautomationcore" ""       "")
jam_link_module_libraries(jam_markdown               ""                                                              ""                                                                                         ""       "")
jam_link_module_libraries(jam_markdown_graphics      ""                                                              ""                                                                                         ""       "")
jam_link_module_libraries(jam_mermaid_diagram        ""                                                              ""                                                                                         ""       "")
jam_link_module_libraries(jam_model_context_protocol ""                                                              ""                                                                                         ""       "")
jam_link_module_libraries(jam_opentype               ""                                                              ""                                                                                         ""       "")
jam_link_module_libraries(jam_pdf                    ""                                                              ""                                                                                         ""       "")
jam_link_module_libraries(jam_plugin_client          "AudioToolbox, CoreAudio, CoreFoundation, Cocoa"                ""                                                                                         ""       "../sdk/CLAP ../sdk/VST2 ../sdk/VST3 ../sdk/AAX/Interfaces ../sdk/AAX/Interfaces/ACF")
jam_link_module_libraries(jam_profiler               ""                                                              ""                                                                                         ""       "")
jam_link_module_libraries(jam_style                  ""                                                              ""                                                                                         ""       ".")
jam_link_module_libraries(jam_syntax_tree            ""                                                              ""                                                                                         ""       "")
jam_link_module_libraries(jam_terminal               ""                                                              ""                                                                                         ""       "")
jam_link_module_libraries(jam_tui                    ""                                                              ""                                                                                         ""       "")
jam_link_module_libraries(jam_vulkan                 "Cocoa QuartzCore Metal IOSurface"                              "d3d11 dxgi dcomp"                                                                         "vulkan" "")
jam_link_module_libraries(jam_web                    ""                                                              ""                                                                                         ""       ".")
jam_link_module_libraries(jam_analytics              ""                                                              ""                                                                                         ""       "")
jam_link_module_libraries(jam_audio_formats          "AudioToolbox, CoreFoundation"                                  "mfplat mfreadwrite mfuuid ole32"                                                          ""       "")
jam_link_module_libraries(jam_box2d                  ""                                                              ""                                                                                         ""       "")
jam_link_module_libraries(jam_gui_extra              "Cocoa, UserNotifications"                                      "shell32 ole32"                                                                            ""       "")
jam_link_module_libraries(jam_http                   "Foundation"                                                    "winhttp"                                                                                  ""       "")
jam_link_module_libraries(jam_json_filter            ""                                                              ""                                                                                         ""       "")
jam_link_module_libraries(jam_midi_ci                ""                                                              ""                                                                                         ""       "")
jam_link_module_libraries(jam_osc                    ""                                                              ""                                                                                         ""       "")
jam_link_module_libraries(jam_oversampling           ""                                                              ""                                                                                         ""       "")
jam_link_module_libraries(jam_video                  "AVFoundation, AVKit, CoreMedia, CoreVideo, QuartzCore"         "mf mfplat mfreadwrite mfuuid ole32 oleaut32"                                              ""       "")

message(STATUS "CAST: modules added from ${CAST_MODULE_PATH}")

# ==============================================================================
# TARGET — the application declaration
# ==============================================================================

set(CAST_BUNDLE_ID "com.JRENG.END")

if(CAST_PROFILE)
    string(APPEND CAST_BUNDLE_ID ".scout")
endif()

add_executable(${PROJECT_NAME} MACOSX_BUNDLE WIN32)
set_target_properties(${PROJECT_NAME} PROPERTIES
    OUTPUT_NAME "END"
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)

if(NOT CAST_EXECUTABLE)
    find_program(CAST_EXECUTABLE cast REQUIRED)
endif()
set(CAST_BUNDLE_TARGET "${PROJECT_NAME}")
set(CAST_BUNDLE_DIR_${PROJECT_NAME} "${CMAKE_CURRENT_BINARY_DIR}/jam_bundle_${PROJECT_NAME}")
file(MAKE_DIRECTORY "${CAST_BUNDLE_DIR_${PROJECT_NAME}}")
set(CAST_BUNDLE_ICONS_${PROJECT_NAME}
${CMAKE_CURRENT_SOURCE_DIR}/Source/icons/end-icon.png
)

if(APPLE)
    set_target_properties(${PROJECT_NAME} PROPERTIES
        BUNDLE TRUE
        MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/Info.plist"
    )

    if(CAST_BUNDLE_ICONS_${PROJECT_NAME})
        set(CAST_BUNDLE_ICON_${PROJECT_NAME} "${CAST_BUNDLE_DIR_${PROJECT_NAME}}/AppIcon.icns")
        add_custom_command(
            OUTPUT "${CAST_BUNDLE_ICON_${PROJECT_NAME}}"
            COMMAND "${CAST_EXECUTABLE}" --icon "${CAST_BUNDLE_ICON_${PROJECT_NAME}}" ${CAST_BUNDLE_ICONS_${PROJECT_NAME}}
            DEPENDS ${CAST_BUNDLE_ICONS_${PROJECT_NAME}}
            COMMENT "CAST: icon (${PROJECT_NAME})"
            VERBATIM
        )
        set_source_files_properties("${CAST_BUNDLE_ICON_${PROJECT_NAME}}" PROPERTIES
            MACOSX_PACKAGE_LOCATION Resources
            GENERATED TRUE
        )
        target_sources(${PROJECT_NAME} PRIVATE "${CAST_BUNDLE_ICON_${PROJECT_NAME}}")
    endif()

    set(CAST_BUNDLE_PKGINFO_${PROJECT_NAME} "${CAST_BUNDLE_DIR_${PROJECT_NAME}}/PkgInfo")
    file(CONFIGURE
        OUTPUT "${CAST_BUNDLE_PKGINFO_${PROJECT_NAME}}"
        CONTENT "APPL????"
        @ONLY
    )
    target_sources(${PROJECT_NAME} PRIVATE "${CAST_BUNDLE_PKGINFO_${PROJECT_NAME}}")
    set_source_files_properties("${CAST_BUNDLE_PKGINFO_${PROJECT_NAME}}" PROPERTIES HEADER_FILE_ONLY TRUE)
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E copy "${CAST_BUNDLE_PKGINFO_${PROJECT_NAME}}" "$<TARGET_BUNDLE_CONTENT_DIR:${CAST_BUNDLE_TARGET}>/PkgInfo"
        VERBATIM
    )
elseif(WIN32)
    if(CAST_BUNDLE_ICONS_${PROJECT_NAME})
        set(CAST_BUNDLE_ICON_${PROJECT_NAME} "${CAST_BUNDLE_DIR_${PROJECT_NAME}}/icon.ico")
        add_custom_command(
            OUTPUT "${CAST_BUNDLE_ICON_${PROJECT_NAME}}"
            COMMAND "${CAST_EXECUTABLE}" --icon "${CAST_BUNDLE_ICON_${PROJECT_NAME}}" ${CAST_BUNDLE_ICONS_${PROJECT_NAME}}
            DEPENDS ${CAST_BUNDLE_ICONS_${PROJECT_NAME}}
            COMMENT "CAST: icon (${PROJECT_NAME})"
            VERBATIM
        )
        set_source_files_properties("${CAST_BUNDLE_ICON_${PROJECT_NAME}}" PROPERTIES
            HEADER_FILE_ONLY TRUE
            GENERATED TRUE
        )
        target_sources(${PROJECT_NAME} PRIVATE "${CAST_BUNDLE_ICON_${PROJECT_NAME}}")
    endif()

    if(NOT "${CMAKE_CURRENT_SOURCE_DIR}/resources.rc" STREQUAL "")
        target_sources(${PROJECT_NAME} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/resources.rc")
        target_include_directories(${PROJECT_NAME} PRIVATE "${CAST_BUNDLE_DIR_${PROJECT_NAME}}")
        if(CAST_BUNDLE_ICONS_${PROJECT_NAME})
            set_source_files_properties("${CMAKE_CURRENT_SOURCE_DIR}/resources.rc" PROPERTIES OBJECT_DEPENDS "${CAST_BUNDLE_ICON_${PROJECT_NAME}}")
        endif()
    endif()
endif()

file(GLOB_RECURSE CAST_SOURCE_FILES CONFIGURE_DEPENDS
${CMAKE_CURRENT_SOURCE_DIR}/Source/*.cpp
${CMAKE_CURRENT_SOURCE_DIR}/Source/*.h
)

target_sources(${PROJECT_NAME} PRIVATE ${CAST_SOURCE_FILES})

set(CAST_HEADER_MODULES_${PROJECT_NAME}
jam_core
jam_events
jam_data_structures
jam_document
jam_web
jam_style
jam_markdown
jam_graphics
jam_vulkan
jam_gui_basics
jam_animation
jam_debug
jam_audio_basics
jam_audio_devices
jam_audio_formats
jam_audio_processors
jam_audio_utils
jam_terminal
jam_profiler
)
set(CAST_HEADER_DIRECTORY_${PROJECT_NAME} "${CMAKE_CURRENT_BINARY_DIR}/jam_header_${PROJECT_NAME}")
set(CAST_HEADER_INCLUDES_${PROJECT_NAME} "")
foreach(CAST_HEADER_MODULE IN LISTS CAST_HEADER_MODULES_${PROJECT_NAME})
    string(APPEND CAST_HEADER_INCLUDES_${PROJECT_NAME} "#include <${CAST_HEADER_MODULE}/${CAST_HEADER_MODULE}.h>\n")
endforeach()
file(CONFIGURE
    OUTPUT "${CAST_HEADER_DIRECTORY_${PROJECT_NAME}}/jam.h"
    CONTENT "#pragma once\n\n${CAST_HEADER_INCLUDES_${PROJECT_NAME}}\n#if __has_include (<BinaryData.h>)\n#include <BinaryData.h>\n#endif\n"
    @ONLY
)
target_include_directories(${PROJECT_NAME} PRIVATE "${CAST_HEADER_DIRECTORY_${PROJECT_NAME}}")
target_precompile_headers(${PROJECT_NAME} PRIVATE "$<$<COMPILE_LANGUAGE:CXX>:<jam.h$<ANGLE-R>>")
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    target_compile_options(${PROJECT_NAME} PRIVATE "SHELL:-Xclang -fno-pch-timestamp")
endif()

# ==============================================================================
# DEFINES — one call, platform and configuration routed by generator expression
# ==============================================================================

target_compile_definitions(${PROJECT_NAME} PUBLIC
    VMA_VULKAN_VERSION=1002000                                    # Vulkan version for Vulkan Memory Allocator
    "$<$<CONFIG:Debug>:DEBUG=1>"                                  # Debug configuration
    "CAST_CONFIG_DIRECTORY=.config/$<IF:$<CONFIG:Debug>,dev,end>" # Config root relative to home, by build type
    "$<$<PLATFORM_ID:Windows>:WIN32_LEAN_AND_MEAN=1>"             # Exclude rarely used Windows headers
    "$<$<PLATFORM_ID:Windows>:NOMINMAX=1>"                        # No Windows min/max macros
    "$<$<PLATFORM_ID:Windows>:_WIN32_IE=0x0A00>"                  # Windows IE platform version
    JAM_VULKAN_RUNTIME_SHADER_COMPILER=1                          # Runtime GLSL/slang to SPIR-V compiler in jam_vulkan
    HAVE_FREETYPE                                                 # FreeType font backend, consumed by jam_graphics
    "$<$<NOT:$<PLATFORM_ID:Windows>>:HAVE_UNISTD_H>"              # POSIX unistd.h present, non-Windows
    "$<$<NOT:$<PLATFORM_ID:Windows>>:HAVE_FCNTL_H>"               # POSIX fcntl.h present, non-Windows
    "JAM_LEAK_DETECTOR=$<IF:$<CONFIG:Debug>,1,0>"                 # Deterministic heap leak detector in Debug builds
    "$<$<BOOL:${CAST_PROFILE}>:JAM_USING_PROFILER=1>"             # Profiler zones, profile builds only
)

# ==============================================================================
# INCLUDES — project, generated, and vendored header roots
# ==============================================================================

target_include_directories(${PROJECT_NAME} PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/Source"
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/generated"
)

# ==============================================================================
# LINK — modules, then platform frameworks and loaders
# ==============================================================================

target_link_libraries(${PROJECT_NAME}
    PRIVATE
jam_core
jam_events
jam_data_structures
jam_document
jam_web
jam_style
jam_markdown
jam_graphics
jam_vulkan
jam_gui_basics
jam_animation
jam_debug
jam_audio_basics
jam_audio_devices
jam_audio_formats
jam_audio_processors
jam_audio_utils
jam_terminal
jam_profiler
)

if(APPLE)
    target_include_directories(${PROJECT_NAME} BEFORE PRIVATE "${CAST_VULKAN_PATH}/macOS/include")
    if(NOT TARGET moltenVK)
        add_library(moltenVK STATIC IMPORTED GLOBAL)
        set_target_properties(moltenVK PROPERTIES
            IMPORTED_LOCATION "${CAST_VULKAN_PATH}/macOS/lib/MoltenVK.xcframework/macos-arm64_x86_64/libMoltenVK.a"
            INTERFACE_INCLUDE_DIRECTORIES "${CAST_VULKAN_PATH}/macOS/include"
        )
    endif()
    target_link_libraries(${PROJECT_NAME} PRIVATE moltenVK)
elseif(WIN32)
    target_include_directories(${PROJECT_NAME} BEFORE PRIVATE "${CAST_VULKAN_PATH}/Include")
    find_library(CAST_VULKAN_LOADER_LIB vulkan-1
        PATHS "${CAST_VULKAN_PATH}/Lib"
        NO_DEFAULT_PATH
        REQUIRED)
    target_link_libraries(${PROJECT_NAME} PRIVATE "${CAST_VULKAN_LOADER_LIB}")
endif()

if(APPLE)
    if(NOT TARGET spirvCrossCore)
        add_library(spirvCrossCore STATIC IMPORTED GLOBAL)
        set_target_properties(spirvCrossCore PROPERTIES
            IMPORTED_LOCATION "${CAST_VULKAN_PATH}/macOS/lib/libspirv-cross-core.a"
            INTERFACE_INCLUDE_DIRECTORIES "${CAST_VULKAN_PATH}/macOS/include"
        )
    endif()
    target_link_options(${PROJECT_NAME} PRIVATE "-Wl,-load_hidden,${CAST_VULKAN_PATH}/macOS/lib/libshaderc_combined.a")
    target_link_libraries(${PROJECT_NAME} PRIVATE spirvCrossCore)
elseif(WIN32)
    if(NOT TARGET shadercCombined)
        add_library(shadercCombined STATIC IMPORTED GLOBAL)
        set_target_properties(shadercCombined PROPERTIES
            IMPORTED_LOCATION "${CAST_MODULE_PATH}/jam_vulkan/lib/shaderc_combined.lib"
            IMPORTED_LOCATION_DEBUG "${CAST_MODULE_PATH}/jam_vulkan/lib/shaderc_combinedd.lib"
        )
    endif()
    if(NOT TARGET spirvCrossCore)
        add_library(spirvCrossCore STATIC IMPORTED GLOBAL)
        set_target_properties(spirvCrossCore PROPERTIES
            IMPORTED_LOCATION "${CAST_MODULE_PATH}/jam_vulkan/lib/spirv-cross-core.lib"
            IMPORTED_LOCATION_DEBUG "${CAST_MODULE_PATH}/jam_vulkan/lib/spirv-cross-cored.lib"
            INTERFACE_INCLUDE_DIRECTORIES "${CAST_VULKAN_PATH}/Include"
        )
    endif()
    target_link_libraries(${PROJECT_NAME} PRIVATE shadercCombined spirvCrossCore)
    target_link_options(${PROJECT_NAME} PRIVATE "$<$<CONFIG:Debug>:/PDBPAGESIZE:16384>")
endif()

# ==============================================================================
# SOURCE FLAGS — per-file suppressions for vendored third-party sources
# ==============================================================================

if(MSVC)
    set_source_files_properties("${CAST_MODULE_PATH}/jam_graphics/jam_graphics_FreeType.cpp" PROPERTIES COMPILE_FLAGS "/wd4005 /wd4804")
else()
    set_source_files_properties("${CAST_MODULE_PATH}/jam_graphics/jam_graphics_FreeType.cpp" PROPERTIES COMPILE_FLAGS "-Wno-macro-redefined")
endif()
if(MSVC)
    set_source_files_properties("${CAST_MODULE_PATH}/jam_graphics/jam_graphics_FreeType.mm" PROPERTIES COMPILE_FLAGS "")
else()
    set_source_files_properties("${CAST_MODULE_PATH}/jam_graphics/jam_graphics_FreeType.mm" PROPERTIES COMPILE_FLAGS "-Wno-macro-redefined")
endif()
if(MSVC)
    set_source_files_properties("${CAST_MODULE_PATH}/jam_graphics/jam_graphics_HarfBuzz.cpp" PROPERTIES COMPILE_FLAGS "")
else()
    set_source_files_properties("${CAST_MODULE_PATH}/jam_graphics/jam_graphics_HarfBuzz.cpp" PROPERTIES COMPILE_FLAGS "-Wno-nontrivial-memcall")
endif()
if(MSVC)
    set_source_files_properties("${CAST_MODULE_PATH}/jam_vulkan/jam_vulkan.cpp" PROPERTIES COMPILE_FLAGS "")
else()
    set_source_files_properties("${CAST_MODULE_PATH}/jam_vulkan/jam_vulkan.cpp" PROPERTIES COMPILE_FLAGS "-Wno-nullability-completeness -Wno-nullability-extension -fno-strict-aliasing")
endif()
if(MSVC)
    set_source_files_properties("${CAST_MODULE_PATH}/jam_vulkan/jam_vulkan.mm" PROPERTIES COMPILE_FLAGS "")
else()
    set_source_files_properties("${CAST_MODULE_PATH}/jam_vulkan/jam_vulkan.mm" PROPERTIES COMPILE_FLAGS "-Wno-nullability-completeness -Wno-nullability-extension -fno-strict-aliasing")
endif()

target_compile_options(${PROJECT_NAME} PRIVATE
    $<$<CONFIG:Release>:${CAST_RELEASE_COMPILE_FLAGS}>
    $<$<CONFIG:Debug>:${CAST_DEBUG_COMPILE_FLAGS}>
)

if(MSVC AND CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    target_compile_options(${PROJECT_NAME} PRIVATE
        -Wno-missing-field-initializers
        -Wno-overloaded-virtual
        -Wno-ignored-qualifiers
        -Wno-unused-lambda-capture
        -Wno-unused-private-field
        -Wno-unused-but-set-variable
        -Wno-unused-variable
        -Wno-unused-function
    )
endif()

target_link_options(${PROJECT_NAME} PRIVATE
    $<$<CONFIG:Release>:${CAST_RELEASE_LINK_FLAGS}>
)

# ==============================================================================
# SHADERS — glslc compiles every Vulkan shader to spv, dependency-tracked
# ==============================================================================

if(APPLE)
    set(CAST_VULKAN_GLSLC "${CAST_VULKAN_PATH}/macOS/bin/glslc")
elseif(WIN32)
    set(CAST_VULKAN_GLSLC "${CAST_VULKAN_PATH}/Bin/glslc.exe")
endif()

if(NOT EXISTS "${CAST_VULKAN_GLSLC}")
    message(FATAL_ERROR "CAST: glslc not found at ${CAST_VULKAN_GLSLC}")
endif()

set(CAST_SHADER_INCLUDE_DIR "${CAST_MODULE_PATH}/resources/shaders")

file(GLOB_RECURSE CAST_SHADER_SOURCES CONFIGURE_DEPENDS
    "${CAST_MODULE_PATH}/resources/shaders/*.vert"
    "${CAST_MODULE_PATH}/resources/shaders/*.frag"
    "${CAST_MODULE_PATH}/resources/shaders/*.comp"
)

set(CAST_SHADER_SPV_DIR "${CMAKE_CURRENT_BINARY_DIR}/spv")
file(MAKE_DIRECTORY "${CAST_SHADER_SPV_DIR}")

set(CAST_SHADER_SPV_OUTPUTS "")
foreach(CAST_SHADER_SOURCE ${CAST_SHADER_SOURCES})
    get_filename_component(CAST_SHADER_NAME "${CAST_SHADER_SOURCE}" NAME)
    set(CAST_SHADER_SPV "${CAST_SHADER_SPV_DIR}/${CAST_SHADER_NAME}.spv")
    set(CAST_SHADER_DEPFILE "${CAST_SHADER_SPV}.d")
    list(APPEND CAST_SHADER_SPV_OUTPUTS "${CAST_SHADER_SPV}")
    add_custom_command(
        OUTPUT "${CAST_SHADER_SPV}"
        COMMAND "${CAST_VULKAN_GLSLC}"
                -I "${CAST_SHADER_INCLUDE_DIR}"
                -MD -MF "${CAST_SHADER_DEPFILE}"
                "${CAST_SHADER_SOURCE}" -o "${CAST_SHADER_SPV}"
        DEPENDS "${CAST_SHADER_SOURCE}"
        DEPFILE "${CAST_SHADER_DEPFILE}"
        COMMENT "glslc: ${CAST_SHADER_NAME} -> spv"
        VERBATIM
    )
endforeach()

set(CAST_SHADER_SPV_FILES ${CAST_SHADER_SPV_OUTPUTS})

# ==============================================================================
# RESOURCES — embedded binary data: shaders, fonts, layout
# ==============================================================================

file(GLOB CAST_LAYOUT_FILES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/config/*.md"              # Default configuration and help markdown
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/config/theme/gfx/*.md"    # Default graphics theme definitions
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/config/theme/gfx/*.css"   # Default graphics theme CSS stylesheets
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/fonts/*.ttf"              # Bundled Display, DisplayMono, DisplaySerif, and DisplaySerifMono TrueType fonts
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/config/svg/*.svg"         # Application UI SVG icons
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/resources/svg/*.svg"      # Shared JAM module SVG icons
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_vulkan/shader/*.frag" # Vulkan fragment shader templates
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_vulkan/shader/*.vert" # Vulkan vertex shader templates
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/plugins/*.zip"            # Bundled default plugin archives
)

if(APPLE)
    set(CAST_PACK_folder "../Release")
elseif(WIN32)
    set(CAST_PACK_folder "../Release")
endif()
if(APPLE)
    set(CAST_PACK_format "pkg")
elseif(WIN32)
    set(CAST_PACK_format "exe")
endif()
if(APPLE)
    set(CAST_PACK_platform "macOS")
elseif(WIN32)
    set(CAST_PACK_platform "Windows")
endif()

set(CAST_PLUGIN_FILES ${CAST_LAYOUT_FILES})
list(FILTER CAST_PLUGIN_FILES INCLUDE REGEX "[.]zip$")
list(FILTER CAST_LAYOUT_FILES EXCLUDE REGEX "[.]zip$")

if(CAST_PROFILE)
    list(FILTER CAST_PLUGIN_FILES INCLUDE REGEX " scout[.]zip$")
else()
    list(FILTER CAST_PLUGIN_FILES EXCLUDE REGEX " scout[.]zip$")
endif()

list(FILTER CAST_PLUGIN_FILES INCLUDE REGEX " ${CAST_PACK_platform}( scout)?[.]zip$")
list(LENGTH CAST_PLUGIN_FILES CAST_PLUGIN_COUNT)

if(NOT CAST_PLUGIN_COUNT EQUAL 1)
    message(FATAL_ERROR "CAST: one plugin archive for ${CAST_PACK_platform} expected in Source/plugins, found: ${CAST_PLUGIN_FILES}")
endif()

list(APPEND CAST_LAYOUT_FILES ${CAST_PLUGIN_FILES})
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${CAST_PLUGIN_FILES})

set(CAST_PLUGINS_HASH_CONCAT "")
foreach(CAST_PLUGIN_FILE ${CAST_PLUGIN_FILES})
    file(SHA256 "${CAST_PLUGIN_FILE}" CAST_PLUGIN_FILE_HASH)
    string(APPEND CAST_PLUGINS_HASH_CONCAT "${CAST_PLUGIN_FILE_HASH}")
endforeach()
string(SHA256 CAST_PLUGINS_HASH "${CAST_PLUGINS_HASH_CONCAT}")

set_source_files_properties("${CMAKE_CURRENT_SOURCE_DIR}/Source/plugins/Nexus.cpp" PROPERTIES COMPILE_DEFINITIONS "CAST_PLUGINS_HASH=\"${CAST_PLUGINS_HASH}\"" SKIP_PRECOMPILE_HEADERS ON)

if(NOT CAST_EXECUTABLE)
    find_program(CAST_EXECUTABLE cast REQUIRED)
endif()
set(CAST_BINARY_DATA_DIR_${PROJECT_NAME}_BinaryData "${CMAKE_CURRENT_BINARY_DIR}/jam_binarydata_${PROJECT_NAME}_BinaryData")
add_custom_command(
    OUTPUT "${CAST_BINARY_DATA_DIR_${PROJECT_NAME}_BinaryData}/BinaryData.h" "${CAST_BINARY_DATA_DIR_${PROJECT_NAME}_BinaryData}/BinaryData.cpp"
    COMMAND "${CAST_EXECUTABLE}" --binary "${CAST_BINARY_DATA_DIR_${PROJECT_NAME}_BinaryData}" --namespace=BinaryData --header=BinaryData.h ${CAST_LAYOUT_FILES}
${CAST_SHADER_SPV_FILES}
    DEPENDS ${CAST_LAYOUT_FILES}
${CAST_SHADER_SPV_FILES}
    COMMENT "CAST: binary data (${PROJECT_NAME}_BinaryData)"
    VERBATIM
)
add_library(${PROJECT_NAME}_BinaryData STATIC "${CAST_BINARY_DATA_DIR_${PROJECT_NAME}_BinaryData}/BinaryData.cpp" "${CAST_BINARY_DATA_DIR_${PROJECT_NAME}_BinaryData}/BinaryData.h")
target_include_directories(${PROJECT_NAME}_BinaryData PUBLIC "${CAST_BINARY_DATA_DIR_${PROJECT_NAME}_BinaryData}")
target_link_libraries(${PROJECT_NAME} PRIVATE ${PROJECT_NAME}_BinaryData)

include(CheckIPOSupported)

if(CMAKE_BUILD_TYPE STREQUAL "Release")
    check_ipo_supported(RESULT CAST_IPO_SUPPORTED OUTPUT CAST_IPO_ERROR)

    if(CAST_IPO_SUPPORTED)
        set_target_properties(${PROJECT_NAME} PROPERTIES INTERPROCEDURAL_OPTIMIZATION ON)
        message(STATUS "CAST: LTO enabled")
    else()
        message(WARNING "CAST: LTO not supported — ${CAST_IPO_ERROR}")
    endif()
endif()

# ==============================================================================
# POST BUILD — sign, install, pack, all data-driven
# ==============================================================================

if(APPLE)
    if(CMAKE_BUILD_TYPE STREQUAL "Release" AND CAST_SIGN AND NOT CAST_PROFILE)
        add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
COMMAND xattr -cr "$<TARGET_BUNDLE_DIR:${PROJECT_NAME}>"
COMMAND codesign --force --options runtime --entitlements "${CMAKE_SOURCE_DIR}/entitlements.plist" --sign "Developer ID Application: Bayu Ardianto \\(9BDSN9TDX3\\)" "$<TARGET_BUNDLE_DIR:${PROJECT_NAME}>"
COMMAND codesign --verify --verbose "$<TARGET_BUNDLE_DIR:${PROJECT_NAME}>"
            COMMENT "CAST: sign ${PROJECT_NAME}"
        )

        add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
COMMAND ${CMAKE_COMMAND} -E make_directory "/Applications"
COMMAND ${CMAKE_COMMAND} -E rm -rf "/Applications/$<TARGET_BUNDLE_DIR_NAME:${PROJECT_NAME}>.tmp"
COMMAND ditto "$<TARGET_BUNDLE_DIR:${PROJECT_NAME}>" "/Applications/$<TARGET_BUNDLE_DIR_NAME:${PROJECT_NAME}>.tmp"
COMMAND sh -c "test ! -e \"$1\" -o -w \"$1\" || mv \"$1\" \"$1.`uuidgen`.old\"" sh "/Applications/$<TARGET_BUNDLE_DIR_NAME:${PROJECT_NAME}>"
COMMAND ${CMAKE_COMMAND} -E rm -rf "/Applications/$<TARGET_BUNDLE_DIR_NAME:${PROJECT_NAME}>"
COMMAND ${CMAKE_COMMAND} -E rename "/Applications/$<TARGET_BUNDLE_DIR_NAME:${PROJECT_NAME}>.tmp" "/Applications/$<TARGET_BUNDLE_DIR_NAME:${PROJECT_NAME}>"
            COMMENT "CAST: install ${PROJECT_NAME}"
            VERBATIM
        )
    endif()
endif()

if(WIN32)
    string(TOLOWER "${CMAKE_CXX_COMPILER_ARCHITECTURE_ID}" CAST_PACK_architecture)
    set(CAST_PACK_platform "${CAST_PACK_platform} ${CAST_PACK_architecture}")
endif()

if(CMAKE_BUILD_TYPE STREQUAL "Release")
    add_custom_target(post-build ALL)
    add_dependencies(post-build ${PROJECT_NAME})

    set(CAST_PACK_ARCHIVE "${CMAKE_SOURCE_DIR}/${CAST_PACK_folder}/END v${PROJECT_VERSION} ${CAST_PACK_platform}.${CAST_PACK_format}")

    if(APPLE AND CAST_SIGN AND NOT CAST_PROFILE)
        string(REPLACE ";" "," CAST_HOST_ARCHITECTURES "${CMAKE_OSX_ARCHITECTURES}")
        configure_file("${CMAKE_SOURCE_DIR}/cast/installer/mac/distribution.xml" "${CMAKE_BINARY_DIR}/distribution.xml" @ONLY)
        add_custom_command(TARGET post-build POST_BUILD
COMMAND ${CMAKE_COMMAND} -E rm -rf "${CMAKE_BINARY_DIR}/installer"
COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_BINARY_DIR}/installer/root"
COMMAND ditto "$<TARGET_BUNDLE_DIR:${PROJECT_NAME}>" "${CMAKE_BINARY_DIR}/installer/root/$<TARGET_BUNDLE_DIR_NAME:${PROJECT_NAME}>"
COMMAND pkgbuild --analyze --root "${CMAKE_BINARY_DIR}/installer/root" "${CMAKE_BINARY_DIR}/installer/component.plist"
COMMAND plutil -replace 0.BundleIsRelocatable -bool NO "${CMAKE_BINARY_DIR}/installer/component.plist"
COMMAND pkgbuild --root "${CMAKE_BINARY_DIR}/installer/root" --install-location "/Applications" --component-plist "${CMAKE_BINARY_DIR}/installer/component.plist" --identifier "com.JRENG.END" --version "${PROJECT_VERSION}" "${CMAKE_BINARY_DIR}/${PROJECT_NAME}.pkg"
COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_BINARY_DIR}/installer/resources" "${CMAKE_SOURCE_DIR}/${CAST_PACK_folder}"
COMMAND ${CMAKE_COMMAND} -E copy "${CMAKE_SOURCE_DIR}/cast/installer/resources/background.png" "${CMAKE_SOURCE_DIR}/cast/installer/resources/background-dark.png" "${CMAKE_SOURCE_DIR}/LICENSE" "${CMAKE_BINARY_DIR}/installer/resources/"
COMMAND productbuild --distribution "${CMAKE_BINARY_DIR}/distribution.xml" --package-path "${CMAKE_BINARY_DIR}" --resources "${CMAKE_BINARY_DIR}/installer/resources" "${CMAKE_BINARY_DIR}/unsigned.pkg"
COMMAND productsign --sign "Developer ID Installer: Bayu Ardianto \\(9BDSN9TDX3\\)" "${CMAKE_BINARY_DIR}/unsigned.pkg" "${CAST_PACK_ARCHIVE}"
COMMAND xcrun notarytool submit "${CAST_PACK_ARCHIVE}" --keychain-profile "notary" --wait
COMMAND xcrun stapler staple "${CAST_PACK_ARCHIVE}"
            COMMENT "CAST: installer ${CAST_PACK_ARCHIVE}"
            USES_TERMINAL
        )
    elseif(WIN32 AND CAST_SIGN AND NOT CAST_PROFILE)
        cmake_host_system_information(RESULT CAST_INSTALLER_KITS_ROOT QUERY WINDOWS_REGISTRY "HKLM/SOFTWARE/Microsoft/Windows Kits/Installed Roots" VALUE KitsRoot10 VIEW 64_32)
        file(GLOB CAST_INSTALLER_KITS_VERSIONS LIST_DIRECTORIES true "${CAST_INSTALLER_KITS_ROOT}bin/10.*")
        list(SORT CAST_INSTALLER_KITS_VERSIONS COMPARE NATURAL ORDER DESCENDING)
        find_program(CAST_INSTALLER_SIGNTOOL signtool PATHS ${CAST_INSTALLER_KITS_VERSIONS} PATH_SUFFIXES x64 NO_DEFAULT_PATH NO_CACHE REQUIRED)
        file(TO_NATIVE_PATH "${CMAKE_SOURCE_DIR}/cast/installer/resources" CAST_INSTALLER_RESOURCES)
        add_custom_command(TARGET post-build POST_BUILD
COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_SOURCE_DIR}/${CAST_PACK_folder}"
COMMAND makensis "/DARTEFACT=$<SHELL_PATH:$<TARGET_FILE:${PROJECT_NAME}>>" "/DOUTFILE=$<SHELL_PATH:${CAST_PACK_ARCHIVE}>" "/DRESOURCES=${CAST_INSTALLER_RESOURCES}" "/DLICENSE=$<SHELL_PATH:${CMAKE_SOURCE_DIR}/LICENSE>" "/DICON=$<SHELL_PATH:${CAST_BUNDLE_ICON_${PROJECT_NAME}}>" "/DSIGNTOOL=$<SHELL_PATH:${CAST_INSTALLER_SIGNTOOL}>" "$<SHELL_PATH:${CMAKE_SOURCE_DIR}/cast/installer/win/installer.nsi>"
            COMMENT "CAST: installer ${CAST_PACK_ARCHIVE}"
            VERBATIM
            USES_TERMINAL
        )
    endif()
endif()

# ==============================================================================
# DOCUMENTATION — doxygen XML of the project and of the module root
# ==============================================================================

find_package(Doxygen REQUIRED)

block()
    set(DOXYGEN_EXTRACT_ALL YES)
    set(DOXYGEN_EXTRACT_PRIVATE YES)
    set(DOXYGEN_EXTRACT_STATIC YES)
    set(DOXYGEN_JAVADOC_AUTOBRIEF YES)
    set(DOXYGEN_BUILTIN_STL_SUPPORT YES)
    set(DOXYGEN_GROUP_NESTED_COMPOUNDS YES)
    set(DOXYGEN_REFERENCED_BY_RELATION YES)
    set(DOXYGEN_REFERENCES_RELATION YES)
    set(DOXYGEN_EXCLUDE_SYMLINKS YES)
    set(DOXYGEN_GENERATE_HTML NO)
    set(DOXYGEN_GENERATE_XML YES)
    set(DOXYGEN_MACRO_EXPANSION YES)
    set(DOXYGEN_HAVE_DOT NO)
    set(DOXYGEN_QUIET YES)
    set(DOXYGEN_PREDEFINED
        DOXYGEN=1
        JAM_MAC=1
        JAM_WINDOWS=1
        JAM_LINUX=1
        JAM_CALLTYPE=
        JAM_NO_INLINE=
        JAM_ANALYZER_NORETURN=
        "JAM_DECLARE_NON_COPYABLE(className)="
        "JAM_DECLARE_NON_MOVABLE(className)="
        JAM_VULKAN_RUNTIME_SHADER_COMPILER=1
    )

    block()
        set(DOXYGEN_PROJECT_NAME "JAM")
        set(DOXYGEN_PROJECT_BRIEF "JRENG Architectural Modules")
        set(DOXYGEN_OUTPUT_DIRECTORY "${CAST_MODULE_PATH}/docs")
        set(DOXYGEN_STRIP_FROM_PATH "${CAST_MODULE_PATH}")
        set(DOXYGEN_FILE_PATTERNS *.h *.mm)
        set(DOXYGEN_EXCLUDE_PATTERNS
            */Builds/*
            */.git/*
            */docs/*
            */.DS_Store
            */generated/*
            */sdk/*
            */freetype/*
            */harfbuzz/*
            */sheenbidi/*
            */zlib/*
            */pnglib/*
            */spv/*
            */flac/*
            */oggvorbis/*
            */box2d/*
            */quickjs/*
        )
        set(DOXYGEN_EXCLUDE_SYMBOLS detail)
        set(DOXYGEN_EXTRACT_LOCAL_CLASSES NO)
        set(DOXYGEN_HIDE_FRIEND_COMPOUNDS YES)
        set(DOXYGEN_HIDE_IN_BODY_DOCS YES)
        set(DOXYGEN_CASE_SENSE_NAMES YES)
        set(DOXYGEN_SHOW_HEADERFILE NO)
        set(DOXYGEN_SHOW_INCLUDE_FILES NO)
        set(DOXYGEN_SORT_MEMBER_DOCS NO)
        set(DOXYGEN_SORT_GROUP_NAMES YES)
        set(DOXYGEN_GENERATE_TODOLIST NO)
        set(DOXYGEN_GENERATE_TESTLIST NO)
        set(DOXYGEN_GENERATE_BUGLIST NO)
        set(DOXYGEN_MAX_INITIALIZER_LINES 32)
        set(DOXYGEN_SHOW_NAMESPACES NO)
        set(DOXYGEN_IMPLICIT_DIR_DOCS NO)
        set(DOXYGEN_VERBATIM_HEADERS NO)
        set(DOXYGEN_XML_PROGRAMLISTING NO)
        set(DOXYGEN_GENERATE_TAGFILE "${CAST_MODULE_PATH}/docs/tagfile.xml")
        doxygen_add_docs(jam-doxygen "${CAST_MODULE_PATH}" COMMENT "CAST: jam doxygen")
    endblock()

    block()
        set(DOXYGEN_OUTPUT_DIRECTORY "${PROJECT_SOURCE_DIR}/docs")
        set(DOXYGEN_STRIP_FROM_PATH "${PROJECT_SOURCE_DIR}/Source")
        set(DOXYGEN_FILE_PATTERNS *.h *.cpp *.mm)
        set(DOXYGEN_EXCLUDE_PATTERNS
            */Builds/*
            */.git/*
            */docs/*
            */.DS_Store
        )
        set(DOXYGEN_GENERATE_TAGFILE "${PROJECT_SOURCE_DIR}/docs/tagfile.xml")
        set(DOXYGEN_TAGFILES "${CAST_MODULE_PATH}/docs/tagfile.xml")
        doxygen_add_docs(doxygen "${PROJECT_SOURCE_DIR}/Source" COMMENT "CAST: doxygen")
    endblock()
endblock()

add_dependencies(doxygen jam-doxygen)

# ==============================================================================
# REPORT
# ==============================================================================

message(STATUS "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━")
message(STATUS "CAST: configuration complete")
message(STATUS "CAST: generator ${CMAKE_GENERATOR}")
message(STATUS "CAST: build directory ${CMAKE_BINARY_DIR}")
message(STATUS "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━")
