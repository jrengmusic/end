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
@brief END build manifest — a self-sufficient JUCE GUI application.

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

set(CAST_JUCE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/../../JUCE")
set(CAST_USER_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/../jam")
set(CAST_VULKAN_PATH "${CMAKE_CURRENT_SOURCE_DIR}/../../Vulkan")

# ==============================================================================
# JUCE — patched working copy, exact version gate
# ==============================================================================

set(CAST_JUCE_VERSION 8.0.17)

find_package(Git REQUIRED)

set(CAST_JUCE_PATCHES
"${CAST_USER_MODULE_PATH}/patch/juce-cached-image-factory-hook.patch"       # Modifies `modules/juce_gui_basics/components/juce_Component.h` and  `modules/juce_gui_basics/components/juce_Component.cpp` to add the static  `Component::externalCachedImageFactory` function pointer and use it inside  `Component::setBufferedToImage` when non-null instead of  StandardCachedComponentImage.
"${CAST_USER_MODULE_PATH}/patch/juce-direct2d-helpers-visibility-hook.patch"# Modifies `modules/juce_graphics/juce_graphics.h` and `modules/ juce_gui_basics/juce_gui_basics.h` to expose Windows Direct2D native  headers (`d2d1_3.h`, `juce_Direct2DMetrics_windows.h`,  `juce_Direct2DGraphicsContext_windows.h`,  `juce_Direct2DImageContext_windows.h`, and  `juce_Direct2DHwndContext_windows.h`) when  `JUCE_GRAPHICS_INCLUDE_DIRECT2D_HELPERS` and `JUCE_WINDOWS` are enabled  and `JUCE_GRAPHICS_INCLUDE_COREGRAPHICS_HELPERS` is not set.
"${CAST_USER_MODULE_PATH}/patch/juce-image-subsection-hook.patch"           # Modifies `modules/juce_graphics/images/juce_Image.h` and `modules/ juce_graphics/images/juce_Image.cpp` to add virtual  `getSourcePixelData()`, `getSubsection()`, `addListener()`, and  `removeListener()` methods on ImagePixelData and override  `getSubsection()` and `getSourcePixelData()` on the subsection pixel-data  subclass.
"${CAST_USER_MODULE_PATH}/patch/juce-vulkan-engine-hook.patch"              # Modifies `modules/juce_gui_basics/native/juce_NSViewComponentPeer_mac.mm`,  `modules/juce_gui_basics/native/juce_Windowing_linux.cpp`, `modules/ juce_gui_basics/native/juce_Windowing_windows.cpp`, `modules/ juce_gui_basics/native/juce_Direct2DHwndContext_windows.h`, `modules/ juce_graphics/native/juce_Direct2DImageContext_windows.h`, `modules/ juce_graphics/native/juce_Direct2DGraphicsContext_windows.h`, `modules/ juce_gui_basics/windows/juce_ComponentPeer.h`, `modules/juce_graphics/ contexts/juce_LowLevelGraphicsContext.h`, `modules/juce_graphics/native/ juce_CoreGraphicsContext_mac.h`, `modules/juce_graphics/native/ juce_CoreGraphicsContext_mac.mm`, `modules/juce_gui_basics/components/ juce_Component.cpp`, and `modules/juce_graphics/native/ juce_DirectX_windows.cpp` to add `ComponentPeer::externalContextFactory`  and externalPeerDeletedCallback, an ExternalRenderContext backend on  Windows with default-engine fallback, custom factory hooks on  Direct2DHwndContext, Direct2DImageContext, and CoreGraphicsContext,  extended virtual draw/link/frame hooks on LowLevelGraphicsContext, and  RedrawWindow validation with `RDW_NOCHILDREN`.
"${CAST_USER_MODULE_PATH}/patch/juce-paint-update-rect-hook.patch"          # Modifies `modules/juce_gui_basics/windows/juce_ComponentPeer.h` and  `modules/juce_gui_basics/native/juce_Windowing_windows.cpp` to add  `ComponentPeer::lastPaintUpdateRect` with `getLastPaintUpdateRect()` and  capture the OS-reported updateRect at the start of  `HWNDComponentPeer::handleExternalPaint`.
"${CAST_USER_MODULE_PATH}/patch/juce-attributed-text-hook.patch"            # Modifies `modules/juce_graphics/contexts/juce_LowLevelGraphicsContext.h`,  `modules/juce_graphics/contexts/juce_GraphicsContext.cpp`, and `modules/ juce_graphics/fonts/juce_AttributedString.cpp` to add virtual  `LowLevelGraphicsContext::drawAttributedText` overloads (returning false  by default) and invoke them before glyph shaping in Graphics text drawing  methods and `AttributedString::draw`.
"${CAST_USER_MODULE_PATH}/patch/juce-adhoc-sign-hook.patch"                 # Modifies `extras/Build/CMake/JUCEUtils.cmake` to remove the  `_juce_adhoc_sign(${target_name`}) call after setting VST3 copy  properties.
"${CAST_USER_MODULE_PATH}/patch/juce-display-changed-hook.patch"            # Modifies `modules/juce_gui_basics/desktop/juce_Displays.h` and `modules/ juce_gui_basics/desktop/juce_Displays.cpp` to add the static  `Displays::externalDisplayChangedCallback` function pointer and invoke it  via `NullCheckedInvocation::invoke` after `Displays::refresh()` notifies  peers of display changes.
"${CAST_USER_MODULE_PATH}/patch/juce-plugin-transparency-hook.patch"        # Modifies `modules/juce_audio_plugin_client/ juce_audio_plugin_client_VST3.cpp`, `modules/juce_audio_plugin_client/ juce_audio_plugin_client_VST2.cpp`, `modules/juce_audio_processors/ format_types/juce_VSTPluginFormat.cpp`, `modules/juce_audio_processors/ format_types/juce_VST3PluginFormat.cpp`, `modules/juce_audio_processors/ format_types/juce_AudioUnitPluginFormat.mm`, `modules/ juce_audio_processors/utilities/juce_NSViewComponentWithParent.h`, and  `modules/juce_gui_basics/native/juce_Windowing_windows.cpp` to disable  forced opacity and solid background fills in plugin wrappers and hosted  plugin views (including conditional non-opacity when `isEND()` is true),  return NO from NSViewComponentWithParent isOpaque, and restrict Windows  per-pixel transparency parent-bounds adjustment to top-level windows with  parentToAddTo == nullptr.
"${CAST_USER_MODULE_PATH}/patch/juce-key-pressed-hook.patch"                # Modifies `modules/juce_gui_basics/windows/juce_ComponentPeer.h` and  `modules/juce_gui_basics/windows/juce_ComponentPeer.cpp` to add the static  `ComponentPeer::externalKeyPressedCallback` function pointer and invoke it  at the start of `ComponentPeer::handleKeyPress`, consuming the key event  when it returns true.
"${CAST_USER_MODULE_PATH}/patch/juce-plugin-host-type-hook.patch"           # Modifies `modules/juce_audio_processors/utilities/juce_PluginHostType.h`  and `modules/juce_audio_processors/utilities/juce_PluginHostType.cpp` to  add the END host enum value, `isEND()` predicate, END description string,  and hostFilename.startsWith ("END") detection on macOS, Windows, Linux,  and BSD.
"${CAST_USER_MODULE_PATH}/patch/juce-plugin-window-focus-hook.patch"        # Modifies `modules/juce_audio_processors/format_types/ juce_VSTPluginFormat.cpp`, `modules/juce_audio_processors/format_types/ juce_AudioUnitPluginFormat.mm`, `modules/juce_gui_basics/native/ juce_Windowing_windows.cpp`, `modules/juce_gui_basics/windows/ juce_ComponentPeer.h`, `modules/juce_gui_basics/windows/ juce_ComponentPeer.cpp`, and `modules/juce_gui_basics/components/ juce_Component.cpp` to enable keyboard focus and forward focusGained to  hosted VST and AU native views on macOS, Windows, and Linux/BSD, treat  Windows child HWNDs as focused in `HWNDComponentPeer::isFocused` and  suppress `handleFocusLoss()` when focus moves to a child HWND, and add  `ComponentPeer::setLastFocusedSubcomponent` called before  `peer->grabFocus()`.
"${CAST_USER_MODULE_PATH}/patch/juce-mouse-event-hook.patch"                # Modifies `modules/juce_gui_basics/windows/juce_ComponentPeer.h`, `modules/ juce_gui_basics/windows/juce_ComponentPeer.cpp`, and `modules/ juce_gui_basics/components/juce_Component.cpp` to add the static  `ComponentPeer::externalMouseEventCallback` function pointer, invoke it  with global screen coordinates at the start of  `ComponentPeer::handleMouseEvent`, and prevent unfocused peers from  stealing keyboard focus on mouse click while the hook is active.
"${CAST_USER_MODULE_PATH}/patch/juce-plugin-editor-once-hook.patch"         # Modifies `modules/juce_audio_plugin_client/ juce_audio_plugin_client_VST2.cpp` to remove the deleteEditor (true) call  immediately before `createEditorComp()`.
"${CAST_USER_MODULE_PATH}/patch/juce-plugin-window-size-hook.patch"         # Modifies `modules/juce_audio_processors/format_types/ juce_VSTPluginFormat.cpp` on Windows to query `Vst2::effEditGetRect` and  resize the embedded plugin HWND with SetWindowPos under  ScopedThreadDPIAwarenessSetter.
"${CAST_USER_MODULE_PATH}/patch/juce-value-tree-synchroniser-hook.patch"    # Modifies `modules/juce_data_structures/values/juce_ValueTree.h`, `modules/ juce_data_structures/values/juce_ValueTree.cpp`, `modules/ juce_data_structures/values/juce_ValueTreeSynchroniser.h`, and `modules/ juce_data_structures/values/juce_ValueTreeSynchroniser.cpp` to add  removePropertyExcludingListener, addChildExcludingListener,  removeChildExcludingListener, and moveChildExcludingListener on ValueTree,  plus a member `ValueTreeSynchroniser::applyChange` overload that excludes  this from listener notifications while applying encoded changes.
"${CAST_USER_MODULE_PATH}/patch/juce-posix-file-hook.patch"                 # Modifies `modules/juce_core/juce_core.h`, `modules/juce_core/native/ juce_Files_mac.mm`, `modules/juce_core/native/juce_Network_mac.mm`,  `modules/juce_core/native/juce_SharedCode_posix.h`, `modules/juce_core/ native/juce_Strings_mac.mm`, `modules/juce_core/native/ juce_SystemStats_mac.mm`, and `modules/juce_core/native/ juce_Threads_mac.mm` to add `JUCE_USE_FOUNDATION` (providing POSIX and BSD  fallbacks using copyfile, `HOME/getpwuid_r`, lstat/readlink, opendir/ readdir/fnmatch, sysctlbyname, sysconf, and no-op stubs when 0) and  `JUCE_USE_RESILIENT_MAPPING` (mapping read-only MemoryMappedFile on macOS  with `MAP_PRIVATE` and `MAP_RESILIENT_MEDIA`).
"${CAST_USER_MODULE_PATH}/patch/juce-sha256-hook.patch"                     # Modifies `modules/juce_cryptography/hashing/juce_SHA256.cpp` to add an ARM  NEON SHA-2 hardware-accelerated processFullBlock path guarded by  `__ARM_FEATURE_SHA2`, move the round constants to a static constexpr  member, and process raw memory buffers directly in 64-byte blocks inside  `SHA256::process` instead of using MemoryInputStream.
"${CAST_USER_MODULE_PATH}/patch/juce-posix-event-hook.patch"                # Modifies `modules/juce_core/memory/juce_Memory.h`, `modules/juce_core/ native/juce_SharedCode_posix.h`, `modules/juce_events/juce_events.h`,  `modules/juce_events/juce_events.cpp`, `modules/juce_events/messages/ juce_ApplicationBase.cpp`, `modules/juce_events/messages/ juce_MessageManager.cpp`, and `modules/juce_events/native/ juce_ScopedLowPowerModeDisabler.cpp` to add the `JUCE_USE_APPKIT` config  macro so macOS programs built with `JUCE_USE_FOUNDATION=0` and without  `juce_gui_basics` run the Linux/POSIX event loop, use  `pthread_setname_np`, disable `JUCE_AUTORELEASEPOOL` and  `JUCE_HANDLE_MULTIPLE_INSTANCES`, and omit AppKit and IOKit imports.
"${CAST_USER_MODULE_PATH}/patch/juce-child-process-hook.patch"              # Modifies `modules/juce_events/interprocess/juce_ChildProcessManager.h` and  `modules/juce_events/interprocess/juce_ChildProcessManager.cpp` to replace  `JUCE_DECLARE_SINGLETON_SINGLETHREADED_MINIMAL_INLINE` with  `JUCE_DECLARE_SINGLETON_SINGLETHREADED_MINIMAL` and add  `JUCE_IMPLEMENT_SINGLETON` (ChildProcessManager) in the source file.
)

if(WIN32)
    set(CAST_JUCE_CACHE_DIR "$ENV{LOCALAPPDATA}/cast/juce")
else()
    set(CAST_JUCE_CACHE_DIR "$ENV{HOME}/.cache/cast/juce")
endif()

set(CAST_JUCE_PATCH_SET_CONCAT "${CAST_JUCE_VERSION}")
foreach(CAST_JUCE_PATCH ${CAST_JUCE_PATCHES})
    file(READ "${CAST_JUCE_PATCH}" CAST_JUCE_PATCH_CONTENT)
    string(APPEND CAST_JUCE_PATCH_SET_CONCAT "${CAST_JUCE_PATCH_CONTENT}")
endforeach()

set(CAST_JUCE_PATCH_SET_CONCAT_FILE "${CMAKE_BINARY_DIR}/cast_juce_patch_set_concat.tmp")
file(WRITE "${CAST_JUCE_PATCH_SET_CONCAT_FILE}" "${CAST_JUCE_PATCH_SET_CONCAT}")
file(SHA256 "${CAST_JUCE_PATCH_SET_CONCAT_FILE}" CAST_JUCE_PATCH_SET_HASH)
file(REMOVE "${CAST_JUCE_PATCH_SET_CONCAT_FILE}")

set(CAST_PATCHED_JUCE_PATH "${CAST_JUCE_CACHE_DIR}/${CAST_JUCE_PATCH_SET_HASH}")
set(CAST_JUCE_PATCH_STAMP_FILE "${CAST_PATCHED_JUCE_PATH}/.patch-stamp")

if(NOT EXISTS "${CAST_JUCE_PATCH_STAMP_FILE}")
    message(STATUS "CAST: patching JUCE into ${CAST_PATCHED_JUCE_PATH}")

    if(EXISTS "${CAST_PATCHED_JUCE_PATH}")
        file(REMOVE_RECURSE "${CAST_PATCHED_JUCE_PATH}")
    endif()

    file(REAL_PATH "${CAST_JUCE_PATH}" CAST_JUCE_PATH)

    file(COPY "${CAST_JUCE_PATH}/"
        DESTINATION "${CAST_PATCHED_JUCE_PATH}"
        PATTERN ".git" EXCLUDE
        PATTERN "docs" EXCLUDE
        PATTERN "DOCS.html" EXCLUDE
    )

    foreach(CAST_JUCE_PATCH ${CAST_JUCE_PATCHES})
        get_filename_component(CAST_JUCE_PATCH_NAME "${CAST_JUCE_PATCH}" NAME)

        execute_process(
            COMMAND "${GIT_EXECUTABLE}" apply --check --ignore-whitespace "${CAST_JUCE_PATCH}"
            WORKING_DIRECTORY "${CAST_PATCHED_JUCE_PATH}"
            RESULT_VARIABLE CAST_JUCE_PATCH_CHECK_RESULT
            ERROR_VARIABLE CAST_JUCE_PATCH_CHECK_ERROR
        )
        if(NOT CAST_JUCE_PATCH_CHECK_RESULT EQUAL 0)
            message(FATAL_ERROR "CAST: JUCE patch failed --check: ${CAST_JUCE_PATCH_NAME}\n${CAST_JUCE_PATCH_CHECK_ERROR}")
        endif()

        execute_process(
            COMMAND "${GIT_EXECUTABLE}" apply --ignore-whitespace "${CAST_JUCE_PATCH}"
            WORKING_DIRECTORY "${CAST_PATCHED_JUCE_PATH}"
            RESULT_VARIABLE CAST_JUCE_PATCH_RESULT
            ERROR_VARIABLE CAST_JUCE_PATCH_ERROR
        )
        if(NOT CAST_JUCE_PATCH_RESULT EQUAL 0)
            message(FATAL_ERROR "CAST: JUCE patch failed to apply: ${CAST_JUCE_PATCH_NAME}\n${CAST_JUCE_PATCH_ERROR}")
        endif()
    endforeach()

    file(WRITE "${CAST_JUCE_PATCH_STAMP_FILE}" "${CAST_JUCE_PATCH_SET_HASH}")
endif()

set(CAST_JUCE_PATH "${CAST_PATCHED_JUCE_PATH}")

set(CAST_JUCE_PATCH_SET_STAMP_FILE "${CMAKE_BINARY_DIR}/cast_juce_patch_set")

if(EXISTS "${CAST_JUCE_PATCH_SET_STAMP_FILE}")
    file(READ "${CAST_JUCE_PATCH_SET_STAMP_FILE}" CAST_BUILT_JUCE_PATCH_SET_HASH)
endif()

if(NOT "${CAST_BUILT_JUCE_PATCH_SET_HASH}" STREQUAL "${CAST_JUCE_PATCH_SET_HASH}")
    file(REMOVE_RECURSE "${CMAKE_BINARY_DIR}/JUCE" "${CMAKE_BINARY_DIR}/vst3_helpers")
    file(WRITE "${CAST_JUCE_PATCH_SET_STAMP_FILE}" "${CAST_JUCE_PATCH_SET_HASH}")
endif()

add_subdirectory("${CAST_JUCE_PATH}" "${CMAKE_BINARY_DIR}/JUCE")

get_directory_property(CAST_FOUND_JUCE_VERSION DIRECTORY "${CAST_JUCE_PATH}" DEFINITION JUCE_VERSION)

if(NOT CAST_FOUND_JUCE_VERSION VERSION_EQUAL CAST_JUCE_VERSION)
    message(FATAL_ERROR "CAST: JUCE ${CAST_FOUND_JUCE_VERSION} found, ${CAST_JUCE_VERSION} required — exact match")
endif()

message(STATUS "CAST: JUCE ${CAST_FOUND_JUCE_VERSION} patched at ${CAST_JUCE_PATH}")

juce_set_vst2_sdk_path("${CAST_USER_MODULE_PATH}/sdk/VST2")

# ==============================================================================
# MODULES — user framework modules
# ==============================================================================

juce_add_module("${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_core")           # JAM Core
juce_add_module("${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_debug")          # Debug instruments — console, log, model monitor
juce_add_module("${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_data_structures")# ValueTree management and data model utilities — model, parameters, JSON conversion
juce_add_module("${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_gui")            # GUI foundation — Window, Modal, Glass
juce_add_module("${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_graphics")       # Graphics utilities, blur, shadows, colours, fonts, mesh
juce_add_module("${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_animation")      # Foundation animation classes (Animator, AnimationBase, AnimationScrollingText)
juce_add_module("${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_freetype")       # Vendored FreeType font rasterization library
juce_add_module("${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_vulkan")         # Vulkan rendering backend
juce_add_module("${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_style")          # JAM Style — LookAndFeel base + ColourScheme-backed colour registry
juce_add_module("${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_markdown")       # Clean-room native CommonMark + GFM markdown parsing and rendering
juce_add_module("${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_document")       # Universal line break and reflow over jam::Document (UAX #14)
juce_add_module("${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_web")            # HTML authored-subset and CSS Syntax Level 3 subset tokenizers and parsers
juce_add_module("${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_clap")           # JAM CLAP Plugin Hosting
juce_add_module("${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_audio_devices")  # JAM Audio Device Abstractions
juce_add_module("${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_terminal")       # VT read-side engine, TTY, protocol
juce_add_module("${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_profiler")       # Profiler zones — per-thread rings drained to durations per zone
juce_add_module("${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_subprocess")     # JUCE-based subprocess launcher with streaming output and byte-cap truncation

message(STATUS "CAST: user modules added from ${CAST_USER_MODULE_PATH}")

# ==============================================================================
# TARGET — the application declaration
# ==============================================================================

set(CAST_BUNDLE_ID "com.JRENG.END")

if(CAST_PROFILE)
    string(APPEND CAST_BUNDLE_ID ".scout")
endif()

juce_add_gui_app(${PROJECT_NAME}
    PRODUCT_NAME "END"
    VERSION "0.0.1"
    BUILD_VERSION "0.0.1"
    BUNDLE_ID ${CAST_BUNDLE_ID}
    COMPANY_NAME "JRENG"
    COMPANY_COPYRIGHT "(c) 2025 JRENG. All rights reserved."
    COMPANY_WEBSITE "https://jrengmusic.com"
    COMPANY_EMAIL "info@jrengmusic.com"
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/Source/icons/end-icon.png"
    ICON_SMALL "${CMAKE_CURRENT_SOURCE_DIR}/Source/icons/end-icon.png"
    DOCUMENT_EXTENSIONS end
    NEEDS_CURL OFF
    NEEDS_WEB_BROWSER OFF
)

juce_generate_juce_header(${PROJECT_NAME})

file(GLOB_RECURSE CAST_SOURCE_FILES CONFIGURE_DEPENDS
${CMAKE_CURRENT_SOURCE_DIR}/Source/*.cpp
${CMAKE_CURRENT_SOURCE_DIR}/Source/*.h
)

target_sources(${PROJECT_NAME} PRIVATE ${CAST_SOURCE_FILES})

target_precompile_headers(${PROJECT_NAME} PRIVATE "$<$<COMPILE_LANGUAGE:CXX>:<JuceHeader.h$<ANGLE-R>>")

if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    target_compile_options(${PROJECT_NAME} PRIVATE "SHELL:-Xclang -fno-pch-timestamp")
endif()

file(GLOB CAST_MODULE_SOURCES
    "${CAST_JUCE_PATH}/modules/*/*.cpp"
    "${CAST_JUCE_PATH}/modules/*/*.mm"
    "${CAST_USER_MODULE_PATH}/*/*.cpp"
    "${CAST_USER_MODULE_PATH}/*/*.mm"
)

set_source_files_properties(${CAST_MODULE_SOURCES} PROPERTIES SKIP_PRECOMPILE_HEADERS ON)

# ==============================================================================
# DEFINES — one call, platform and configuration routed by generator expression
# ==============================================================================

target_compile_definitions(${PROJECT_NAME} PUBLIC
    DONT_SET_USING_JUCE_NAMESPACE=1                                      # No using namespace juce in JuceHeader.h
    JUCE_STRICT_REFCOUNTEDPOINTER=1                                      # Strict ReferenceCountedObjectPtr casting
    JUCE_WEB_BROWSER=0                                                   # WebBrowserComponent support
    JUCE_USE_CURL=0                                                      # libcurl for http on Linux
    JUCE_DONT_DECLARE_PROJECTINFO=1                                      # No auto-generated ProjectInfo namespace
    VMA_VULKAN_VERSION=1002000                                           # Vulkan version for Vulkan Memory Allocator
    "$<$<CONFIG:Debug>:DEBUG=1>"                                         # Debug configuration
    "$<$<CONFIG:Release>:NDEBUG=1>"                                      # Release configuration
    "CAST_CONFIG_DIRECTORY=.config/$<IF:$<CONFIG:Debug>,dev,end>"        # Config root relative to home, by build type
    "$<$<PLATFORM_ID:Windows>:WIN32_LEAN_AND_MEAN=1>"                    # Exclude rarely used Windows headers
    "$<$<PLATFORM_ID:Windows>:_WIN32_IE=0x0A00>"                         # Windows IE platform version
    "$<$<PLATFORM_ID:Windows>:JUCE_CORE_INCLUDE_NATIVE_HEADERS=1>"       # Native platform headers in juce_core
    "$<$<PLATFORM_ID:Windows>:JUCE_GRAPHICS_INCLUDE_DIRECT2D_HELPERS=1>" # Direct2D helper visibility, from the framework patch
    "$<$<PLATFORM_ID:Windows>:JUCE_CORE_INCLUDE_COM_SMART_PTR=1>"        # Windows COM smart pointer helpers
    JUCE_PLUGINHOST_VST=1                                                # VST2 plugin hosting
    JUCE_PLUGINHOST_VST3=1                                               # VST3 plugin hosting
    "$<$<PLATFORM_ID:Darwin>:JUCE_PLUGINHOST_AU=1>"                      # AU plugin hosting, macOS only
    JAM_VULKAN_RUNTIME_SHADER_COMPILER=1                                 # Runtime GLSL/slang to SPIR-V compiler in jam_vulkan
    HAVE_FREETYPE                                                        # FreeType font backend, consumed by juce_graphics_Harfbuzz.cpp
    "$<$<NOT:$<PLATFORM_ID:Windows>>:HAVE_UNISTD_H>"                     # POSIX unistd.h present, non-Windows
    "$<$<NOT:$<PLATFORM_ID:Windows>>:HAVE_FCNTL_H>"                      # POSIX fcntl.h present, non-Windows
    "$<$<BOOL:${CAST_PROFILE}>:JAM_USING_PROFILER=1>"                    # Profiler zones, profile builds only
)

# ==============================================================================
# INCLUDES — project, generated, and vendored header roots
# ==============================================================================

target_include_directories(${PROJECT_NAME} PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/Source"
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/generated"
    "${CAST_USER_MODULE_PATH}/jam_freetype/freetype/include"
    "${CAST_JUCE_PATH}/modules/juce_graphics/fonts/harfbuzz"
    "${CAST_USER_MODULE_PATH}/jam_clap"                      # Vendored <clap/...> headers
)

if(APPLE)
    target_include_directories(${PROJECT_NAME} BEFORE PRIVATE "${CAST_VULKAN_PATH}/macOS/include")
elseif(WIN32)
    target_include_directories(${PROJECT_NAME} BEFORE PRIVATE "${CAST_VULKAN_PATH}/Include")
endif()

# ==============================================================================
# LINK — modules, then platform frameworks and loaders
# ==============================================================================

target_link_libraries(${PROJECT_NAME}
    PRIVATE
        juce_gui_extra
        juce_audio_basics
        juce_audio_devices
        juce_audio_formats
        juce_audio_processors_headless
        juce_audio_processors
        juce_audio_utils
        jam_core
        jam_debug
        jam_data_structures
        jam_gui
        jam_graphics
        jam_animation
        jam_freetype
        jam_vulkan
        jam_style
        jam_markdown
        jam_document
        jam_web
        jam_clap
        jam_audio_devices
        jam_terminal
        jam_profiler
        jam_subprocess
    PUBLIC
        juce::juce_recommended_config_flags
)

if(APPLE)
    add_library(moltenVK STATIC IMPORTED GLOBAL)
    set_target_properties(moltenVK PROPERTIES
        IMPORTED_LOCATION
            "${CAST_VULKAN_PATH}/macOS/lib/MoltenVK.xcframework/macos-arm64_x86_64/libMoltenVK.a"
        INTERFACE_INCLUDE_DIRECTORIES
            "${CAST_VULKAN_PATH}/macOS/include"
    )
    target_link_libraries(${PROJECT_NAME} PRIVATE moltenVK "-framework IOKit" "-framework IOSurface")
elseif(WIN32)
    find_library(CAST_VULKAN_LOADER_LIB vulkan-1
        PATHS "${CAST_VULKAN_PATH}/Lib"
        NO_DEFAULT_PATH
        REQUIRED)
    target_link_libraries(${PROJECT_NAME} PRIVATE "${CAST_VULKAN_LOADER_LIB}" dwmapi.lib user32.lib)
endif()

if(APPLE)
    target_link_options(${PROJECT_NAME} PRIVATE "-Wl,-load_hidden,${CAST_VULKAN_PATH}/macOS/lib/libshaderc_combined.a")
    target_link_libraries(${PROJECT_NAME} PRIVATE "-weak_framework UserNotifications")
    add_library(spirvCrossCore STATIC IMPORTED GLOBAL)
    set_target_properties(spirvCrossCore PROPERTIES
        IMPORTED_LOCATION "${CAST_VULKAN_PATH}/macOS/lib/libspirv-cross-core.a"
        INTERFACE_INCLUDE_DIRECTORIES "${CAST_VULKAN_PATH}/macOS/include"
    )
elseif(WIN32)
    add_library(shadercCombined STATIC IMPORTED GLOBAL)
    set_target_properties(shadercCombined PROPERTIES
        IMPORTED_LOCATION "${CAST_USER_MODULE_PATH}/jam_vulkan/lib/shaderc_combined.lib"
        IMPORTED_LOCATION_DEBUG "${CAST_USER_MODULE_PATH}/jam_vulkan/lib/shaderc_combinedd.lib"
    )
    target_link_libraries(${PROJECT_NAME} PRIVATE shadercCombined)
    add_library(spirvCrossCore STATIC IMPORTED GLOBAL)
    set_target_properties(spirvCrossCore PROPERTIES
        IMPORTED_LOCATION "${CAST_USER_MODULE_PATH}/jam_vulkan/lib/spirv-cross-core.lib"
        IMPORTED_LOCATION_DEBUG "${CAST_USER_MODULE_PATH}/jam_vulkan/lib/spirv-cross-cored.lib"
        INTERFACE_INCLUDE_DIRECTORIES "${CAST_VULKAN_PATH}/Include"
    )
    target_link_options(${PROJECT_NAME} PRIVATE $<$<CONFIG:Debug>:/PDBPAGESIZE:16384>)
endif()

target_link_libraries(${PROJECT_NAME} PRIVATE spirvCrossCore)

# ==============================================================================
# SOURCE FLAGS — per-file suppressions for vendored third-party sources
# ==============================================================================

if(MSVC)
    set_source_files_properties(
        "${CAST_USER_MODULE_PATH}/jam_freetype/jam_freetype.cpp"
        PROPERTIES COMPILE_FLAGS "/wd4005 /wd4804"
    )
else()
    set_source_files_properties(
        "${CAST_USER_MODULE_PATH}/jam_freetype/jam_freetype.cpp"
        "${CAST_USER_MODULE_PATH}/jam_freetype/jam_freetype.mm"
        PROPERTIES COMPILE_FLAGS "-Wno-macro-redefined"
    )
    set_source_files_properties(
        "${CAST_USER_MODULE_PATH}/jam_vulkan/jam_vulkan.cpp"
        "${CAST_USER_MODULE_PATH}/jam_vulkan/jam_vulkan.mm"
        PROPERTIES COMPILE_FLAGS "-Wno-nullability-completeness -Wno-nullability-extension -fno-strict-aliasing"
    )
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

set(CAST_SHADER_INCLUDE_DIR "${CAST_USER_MODULE_PATH}/resources/shaders")

file(GLOB_RECURSE CAST_SHADER_SOURCES CONFIGURE_DEPENDS
    "${CAST_USER_MODULE_PATH}/resources/shaders/*.vert"
    "${CAST_USER_MODULE_PATH}/resources/shaders/*.frag"
    "${CAST_USER_MODULE_PATH}/resources/shaders/*.comp"
)

set(CAST_SHADER_SPV_DIR "${CMAKE_CURRENT_BINARY_DIR}/spv")
file(MAKE_DIRECTORY "${CAST_SHADER_SPV_DIR}")

foreach(CAST_SHADER_SOURCE ${CAST_SHADER_SOURCES})
    get_filename_component(CAST_SHADER_NAME "${CAST_SHADER_SOURCE}" NAME)
    set(CAST_SHADER_SPV "${CAST_SHADER_SPV_DIR}/${CAST_SHADER_NAME}.spv")
    set(CAST_SHADER_DEPFILE "${CAST_SHADER_SPV}.d")
    list(APPEND CAST_SHADER_SPV_OUTPUTS "${CAST_SHADER_SPV}")
    add_custom_command(
        OUTPUT  "${CAST_SHADER_SPV}"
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

# ==============================================================================
# RESOURCES — embedded binary data: shaders, fonts, layout
# ==============================================================================

set(CAST_SHADER_SPV_FILES ${CAST_SHADER_SPV_OUTPUTS})

if(CAST_SHADER_SPV_FILES)
    juce_add_binary_data(jam_vulkan_ShaderData
        NAMESPACE   "jam"
        HEADER_NAME "jam_VulkanShaderData.h"
        SOURCES     ${CAST_SHADER_SPV_FILES}
    )
    target_link_libraries(${PROJECT_NAME} PRIVATE jam_vulkan_ShaderData)
endif()

file(GLOB CAST_LAYOUT_FILES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/config/*.md"
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/config/theme/gfx/*.md"
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/config/theme/gfx/*.css"
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/fonts/*.ttf"            # Bundled Display and DisplayMono TrueType fonts
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/config/svg/*.svg"
    "${CAST_USER_MODULE_PATH}/resources/svg/*.svg"
    "${CAST_USER_MODULE_PATH}/jam_vulkan/shader/*.frag"
    "${CAST_USER_MODULE_PATH}/jam_vulkan/shader/*.vert"
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/plugins/*.zip"
)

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

if(APPLE)
    if(CMAKE_BUILD_TYPE STREQUAL "Release" AND CAST_SIGN)
        add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
COMMAND xattr -cr "$<TARGET_BUNDLE_DIR:${PROJECT_NAME}>"
COMMAND codesign --force --options runtime --entitlements "${CMAKE_SOURCE_DIR}/entitlements.plist" --sign "Developer ID Application: Bayu Ardianto \\(9BDSN9TDX3\\)" "$<TARGET_BUNDLE_DIR:${PROJECT_NAME}>"
COMMAND codesign --verify --verbose "$<TARGET_BUNDLE_DIR:${PROJECT_NAME}>"
            COMMENT "CAST: sign ${PROJECT_NAME}"
        )
    endif()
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

juce_add_binary_data(${PROJECT_NAME}_BinaryData
    NAMESPACE "BinaryData"
    SOURCES ${CAST_LAYOUT_FILES}
            ${CAST_SHADER_SPV_FILES}
)

target_link_libraries(${PROJECT_NAME} PRIVATE ${PROJECT_NAME}_BinaryData)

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
COMMAND makensis "/DARTEFACT=$<SHELL_PATH:$<TARGET_FILE:${PROJECT_NAME}>>" "/DOUTFILE=$<SHELL_PATH:${CAST_PACK_ARCHIVE}>" "/DRESOURCES=${CAST_INSTALLER_RESOURCES}" "/DLICENSE=$<SHELL_PATH:${CMAKE_SOURCE_DIR}/LICENSE>" "/DICON=$<SHELL_PATH:$<TARGET_PROPERTY:${PROJECT_NAME},JUCE_ICON_FILE>>" "/DSIGNTOOL=$<SHELL_PATH:${CAST_INSTALLER_SIGNTOOL}>" "$<SHELL_PATH:${CMAKE_SOURCE_DIR}/cast/installer/win/installer.nsi>"
            COMMENT "CAST: installer ${CAST_PACK_ARCHIVE}"
            VERBATIM
            USES_TERMINAL
        )
    endif()
endif()

# ==============================================================================
# REPORT
# ==============================================================================

message(STATUS "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━")
message(STATUS "CAST: configuration complete")
message(STATUS "CAST: generator ${CMAKE_GENERATOR}")
message(STATUS "CAST: build directory ${CMAKE_BINARY_DIR}")
message(STATUS "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━")
