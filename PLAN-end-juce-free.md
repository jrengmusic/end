# PLAN: END JUCE-Free Cutover and Vulkan Memory-Pressure Hardening

**RFC:** none — objective from ARCHITECT prompt and `~/Documents/Poems/dev/jam/PLAN-jam-clean-room-juce.md` (Stage 9, Steps 50, 51, 52.1)
**Date:** 2026-12-21
**BLESSED Compliance:** verified

## Overview

This plan removes every JUCE dependency from `end` and deletes `jam_clap` (Part A: Steps 50 and 51).
All manifests, CMake templates, and C++ sources move to clean-room JAM modules and `jam.cast`.
Part B (Step 52.1) hardens `jam_vulkan` under GPU memory pressure so `END` keeps its last frame without flashing.

### Origin

- **Grand Scheme stage:** Stage 9 (`end`), Part A (Steps 50 and 51) and Part B (Step 52.1) (`jam/PLAN-jam-clean-room-juce.md:56,1497-1531`, `jam/TODO-jam-clean-room-juce.md:57,201-208,269,328`).
- **Prerequisite status:** Block 1 Parts A–K and Block 2 (`jam` Sprints 220–221) exist on macOS. Stage 8 (`eve/PLAN-eve-juce-free.md`) runs before Stage 9 `/go`.
- **ARCHITECT rulings this session:**
  1. `end/pluginBundle.cmake` (`end/cast/cmake.cast:561-573`): `"Direct juce free, eve juce free already planned in parallel"` (Option A). Delete `CAST_PREBUILT_EVE` and build JUCE-free `eve` directly.
  2. Open Question 11 (`jam/PLAN-jam-clean-room-juce.md:1831`): `"A"` (Option A). Skip OOM frames and keep the last presented frame without evicting GPU caches.
  3. Open Question 12 (`jam/PLAN-jam-clean-room-juce.md:1832`): Option A under `MANIFESTO.md` **S** and **E**. `jam_vulkan` owns all four GPU memory-pressure fixes because `end/Source/*` makes zero direct Vulkan calls.
- **Manifest alias ordering:** Stage 6 Step 36.1 has not run (`jam/TODO-jam-clean-room-juce.md:188`). Keep `@user-module`, `userModulePath`, and `CAST_USER_MODULE_PATH` (`jam/cast/jam.cast:39,44,558`).
- **Table P rows:** P1 (`jam::Array`), P2 (`jam::Owner`), P3 (`jam::HashMap`), P5 (`jam::Bimap`), P6 (`jam::Function::Map`, `jam::FixedSizeFunction`), P9 (`jam::Instance`, `jam::SharedInstance`, `std::shared_ptr<const jam::MemoryBlock>`), P10 (`jam::MemoryBlock`, `std::string_view`), P12 (`jam::Thread`, `jam::InterProcessLock`), P13 (`jam::String`, `jam::Strings`, `jam::Identifier`, `jam::Codec::Base64`, `jam::Codec::Utf8`).
- **Table T rows:** T1 (`AudioProcessor::getStateInformation() const`, `KnownPluginList::getTypeForFile()`, `CommandTarget::getAllCommands() const`, `CommandTarget::getCommandInfo() const`), T3 (`AudioProcessor::createEditor()` returning `std::unique_ptr<AudioProcessorEditor>`), T4 (`AudioProcessorPlayer::setProcessor (AudioProcessor&)`, `AudioDeviceManager::addAudioCallback (AudioIODeviceCallback&)`, `removeAudioCallback (AudioIODeviceCallback&)`), T7 (delete `JUCE_*` flags and `enableAllBuses()`), T9 (`jam::Properties`, `jam::PropertiesFile`), T12 (`std::string_view` in, `jam::String` / `jam::Strings` out), T13 (`AudioGraphIOProcessor::IODeviceType`, `File::TypesOfFileToFind`).
- **Table D and R rows:** D1 (`AudioDeviceManager`, `AudioProcessorPlayer`, and `AudioProcessorGraph` `StateExchange` handoffs); D3/D4/D5/D6 (pre-allocated audio/MIDI/parameter rings); R13/R16/R18 (resolved in Sprint 218 and Block 1); `DEBT-20261210T105612` (`jam/DEBT.md:6-11`).

### Difference

1. **Current JUCE surface in `end`:**
   - `end/project-info.md` still specifies `juceTargetFunction | juce_add_gui_app` (`:56`), `jucePath` (`:64`), `juceVersion` (`:70`), and `precompiledHeader | JuceHeader.h` (`:96`).
   - `end/project-info.md` still lists `jam_clap` (`:308,405`), 7 `juce_*` modules (`:317-335`), and 12 JUCE macro rows (`:351-387`).
   - `end/cast/{spell.md,cmake.cast,source.cast,bimaps.md}` still reference `juce.cast`, `juce_set_vst2_sdk_path`, `juce_generate_juce_header`, `juce_add_binary_data`, `juce_add_module`, `JUCE_ICON_FILE`, `CAST_PREBUILT_EVE`, `<JuceHeader.h>`, and `juce::CommandID`.
   - `end/Source/` contains `juce::`, `JUCE_`, or `<JuceHeader.h>` in 23 of 26 C++ files (`ENDModel.cpp`, `ConfigTheme.h`, and `ConfigShader.h` hold zero JUCE tokens).
   - `jam/jam_clap/` (155 lines) and its rows in `jam/modules.md:105-120,8761-8767`, `jam/index.md:87,115`, and `jam/cast/spell.md:220-221,4559-4573` await deletion in Step 51 (`jam/PLAN-jam-clean-room-juce.md:1509`).
2. **Clean-room JAM capabilities ready in Layer 1:**
   - `jam/cast/jam.cast` and `jam/cast/code.cast` supply `module`, `module-link`, `module-libraries`, `module-library`, `gui-app`, `bundle`, `framework-header`, `binary-data`, `property-list`, `document-types`, and `version-resource`.
   - `jam_audio_processors`, `jam_audio_devices`, and `jam_audio_utils` supply `AudioPluginFormatManager`, `ClapPluginFormat`, `VSTPluginFormat`, `VST3PluginFormat`, `AudioUnitPluginFormat`, `KnownPluginList`, `AudioProcessorGraph`, `AudioGraphIOProcessor`, `AudioPluginInstance`, `AudioProcessorEditor`, `AudioDeviceManager`, `AudioProcessorPlayer`, and `cfStringToJamString`.
   - `jam_gui_basics`, `jam_graphics`, `jam_data_structures`, `jam_events`, and `jam_core` supply `ApplicationBase`, `START_JAM_APPLICATION`, `PropertiesFile`, `InterProcessLock`, `Process`, `FileWatcher`, `ZipFile`, `DynamicLibrary`, `Codec::Base64`, `Path::parseSvg`, `Font`, `Desktop::DarkModeSettingListener`, `PopupMenu`, `CommandTarget`, `CommandInfo`, `CommandManager`, `FileDragAndDropTarget`, and `MatrixComponent::focusPane`.
3. **Framework defects in `jam_vulkan` requiring Layer 5 correction (Part B, Step 52.1):**
   - **Defect 1 — OOM disposition mismatch:** `VulkanGraphics::getDeviceLostTolerantDispositions()` (`jam_VulkanGraphics.cpp:239-240`) and `getSwapchainDispositions()` (`:263-264`) map `eErrorOutOfHostMemory` and `eErrorOutOfDeviceMemory` to `FrameDisposition::reinitialise`. That mapping contradicts `jam_VulkanGraphics.h:815-817,828-830`, which specifies `FrameDisposition::skip`.
   - **Defect 2 — Spurious cache-dirty storm and macOS CPU-fallback flash:** `VulkanGraphicsEngine::reinitialiseDeviceIfLost()` (`jam_VulkanGraphicsEngine.cpp:158-170`) dirties `GlyphAtlas` and `VulkanTextureCache` and fires `sendSynchronousChangeMessage()` even when `not device.isLost()`. When `graphics->beginFrame()` returns `false`, `createContextForHandle()` (`:427-430`) falls back to `CpuGraphicsEngine::createContext` over an active `CAMetalLayer` (`jam_VulkanMetal_mac.mm:26`). That fallback causes window flashing.
   - **Defect 3 — Missing windowed `inFlightFence` wait:** `VulkanGraphics::endFrame()` (`jam_VulkanGraphics.cpp:472,491,509`) resets and submits `inFlightFence` without calling `waitForFences` in `beginFrame()` or `endFrame()`. That omission contradicts `jam_VulkanGraphics.h:202-217` and reuses `commandBuffers.at (frameSlot)` and `stagingArena` while QUASAR drives 85% GPU load.
   - **Defect 4 — Hard `EXPECT_FALSE` on transient VMA OOM:** `VulkanImage::VulkanImage` (`jam_VulkanImage.cpp:60-63`) hits `EXPECT_FALSE` when `vmaCreateImage` returns `eErrorOutOfDeviceMemory`, contradicting `jam_VulkanImage.h:66`.

### Fresh Reads

- **Contract:** `CAROL.md:1-481`, `MANIFESTO.md:1-70`, `CODING.md`, `NAMES.md`, `output-styles.md:1-112`, `oracle.md:1-118`, `goplan.md:1-28`, `plan-writer.md:1-87`, `inventory-protocol.md:1-154`, `auditor.md:1-200`.
- **Grand Scheme, Debt & Evidence:** `jam/PLAN-jam-clean-room-juce.md:1-360,361-500,765-795,1495-1535,1820-1832`, `jam/TODO-jam-clean-room-juce.md:45-70,195-220,259-269,328`, `jam/DEBT.md:1-13`, `~/.carol/playbook/jam.md`, `jam/index.md:80-125`, `jam/modules.md:100-125,8755-8772`, `jam/cast/spell.md:215-230,4555-4575`, `~/.carol/local/models/bench/evidence/{footprint,ioreg-none,ioreg-9b,ioreg-quasar,top-caroline}.txt`.
- **Build & Sibling Exemplars:** `jam/cast/jam.cast:1-589`, `sandbox/archetype-app/{project-info.md:1-345,cast/spell.md:1-138,cast/cmake.cast:1-477}`, `eve/{project-info.md:115-210,PLAN-eve-juce-free.md:1-120,180-315}`, `cast/Source/BinaryDataWriter.cpp:1-287`.
- **JAM Owners:** `jam_core/{jam_core.h:140-304,files/jam_File.h,memory/jam_MemoryBlock.h,text/jam_CodecBase64.h,threads/jam_InterProcessLock.h:1-60,threads/jam_Process.h:1-72,zip/jam_ZipFile.h:1-70}`, `jam_events/files/jam_FileWatcher.h`, `jam_data_structures/app_properties/jam_PropertiesFile.{h,cpp}`, `jam_graphics/geometry/jam_Path.h`, `jam_gui_basics/{jam_gui_basics.h:70-165,mouse/jam_FileDragAndDropTarget.h:1-18,commands/jam_CommandTarget.h,menus/jam_PopupMenu.h,lookandfeel/jam_StylePainters.h,layout/jam_MatrixComponent.h}`, `jam_audio_devices/{audio_io/jam_AudioDeviceManager.h:1-330,native/jam_CoreFoundation_mac.h}`, `jam_audio_utils/players/jam_AudioProcessorPlayer.h:1-110`, `jam_audio_processors/{jam_audio_processors.h:1-112,processors/jam_AudioProcessor.h:330-700,processors/jam_AudioProcessorEditor.h:1-167,processors/jam_AudioGraphIOProcessor.h,format/jam_AudioPluginInstance.h:1-85,format/jam_AudioPluginFormat.h:50-165,format/jam_AudioPluginFormatManager.h:1-138,format/jam_AudioPluginFormatManager.cpp:1-60,format/jam_AudioPluginFormatManagerHelpers.h:1-19,format/jam_PluginWindow.h:1-109,format_types/vst2/jam_Vst2PluginInstance.h:1-100,format_types/vst2/jam_Vst2PluginInstance.cpp:395-420,format_types/clap/jam_ClapPluginInstance.h:1-100,format_types/clap/jam_ClapPluginInstance.cpp:1-140,190-320,690-787,format_types/clap/jam_ClapPluginFormat.h:1-138,format_types/vst3/jam_Vst3PluginInstance.h:1-100,scanning/jam_KnownPluginList.h:1-130,scanning/jam_KnownPluginList.cpp:1-150,utilities/jam_PluginHostType.h:1-80,utilities/jam_ENAXClientExtensions.h:1-55,utilities/jam_ENAXClientExtensions.cpp:1-80}`, `jam_vulkan/{jam_vulkan.h:40-161,context/jam_VulkanGraphics.h:195-225,810-930,1195-1439,context/jam_VulkanGraphics.cpp:220-560,975-1065,1160-1230,2350-2720,engine/jam_VulkanGraphicsEngine.cpp:150-175,340-436,resource/jam_VulkanImage.h:50-85,resource/jam_VulkanImage.cpp:1-75}`.
- **Project Targets (`end`):** `SPEC.md:1-543`, `docs/xml/index.xml` (`ling_*` fails on frozen `end` per Ruling 25), `project-info.md:1-431`, `pluginBundle.cmake:1-27`, `cast/{spell.md:1-255,cmake.cast:1-573,source.cast:1-6,identifiers.md:1-60,files.md:1-30,bimaps.md:1-96}`, `Source/{Main.h:1-155,Main.cpp:1-419}`, `Source/end/{ENDModel.h:1-38,ENDModel.cpp:1-14}`, `Source/config/{ConfigDirectory.h:1-153,ConfigDirectory.cpp:1-110,ConfigModel.h:1-180,ConfigModel.cpp:1-135,ConfigTheme.h:1-62,ConfigTheme.cpp:1-146,ConfigShader.h:1-57,ConfigShader.cpp:1-28}`, `Source/plugins/{Nexus.h:1-259,Nexus.cpp:1-379,Session.h:1-214,Session.cpp:1-254}`, `Source/style/{ENDStyle.h:1-43,ENDStyle.cpp:1-343}`, `Source/ui/{ENDView.h:1-273,ENDView.cpp:1-446,SessionView.h:1-118,SessionView.cpp:1-165,TabView.h:1-267,TabView.cpp:1-312,EditorView.h:1-215,EditorView.cpp:1-309}`.

## Framework Inventory

### 1. API

| Need | Module | API | Source | Step |
|---|---|---|---|---|
| GUI app CMake target, app bundle, framework header, binary data | `jam/cast` | `@jam:module`, `@jam:module-link`, `@jam:module-libraries`, `@jam:module-library`, `@jam:gui-app`, `@jam:bundle`, `@jam:framework-header`, `@jam:binary-data` | `jam/cast/jam.cast:1-276` | Step 6 |
| Generated macOS `Info.plist` and Windows `resources.rc` | `jam/cast` | `@code:[xml]property-list`, `@code:property`, `@code:document-types`, `@code:version-resource`, `@code:icon-resource` | `sandbox/archetype-app/cast/spell.md:112-124` | Step 6 |
| Macros for assertions, platform guards, stringification, non-copyable classes | `jam_core` | `EXPECT`, `JAM_MAC`, `JAM_WINDOWS`, `JAM_DEBUG`, `JAM_STRINGIFY`, `JAM_DECLARE_NON_COPYABLE` | `jam_core/system/jam_PlatformDefs.h:43-95` | Steps 1, 2, 3, 4, 5, 8 |
| Filesystem paths, special locations, directory queries, atomic writes | `jam_core` | `jam::File`, `File::getUserHomeDirectory()`, `File::getCurrentWorkingDirectory()`, `File::getCurrentExecutableFile()`, `File::createFileWithoutCheckingPath()`, `File::findChildFiles (File::TypesOfFileToFind, ...)`, `File::replaceWithText()` | `jam_core/files/jam_File.h:26,37,510,573,967,1155,1297` | Steps 1, 3, 4, 5 |
| Zip unpacking, streams, byte order, dynamic libraries, URL, IPC lock, process control | `jam_core` | `jam::ZipFile`, `jam::MemoryInputStream`, `jam::MemoryOutputStream`, `jam::MemoryBlock`, `jam::ByteOrder::bigEndianInt`, `jam::DynamicLibrary`, `jam::URL`, `jam::InterProcessLock`, `jam::Process::setDockIconVisible`, `jam::Process::makeForegroundProcess` | `jam_core/zip/jam_ZipFile.h:32,43,50`, `jam_core/threads/jam_InterProcessLock.h:46,55,57`, `jam_core/threads/jam_Process.h:46,67` | Steps 3, 4, 5 |
| UTF-8 strings, string lists, Base64 codec, move-only containers | `jam_core` | `jam::String`, `jam::Strings`, `jam::Identifier`, `jam::Codec::Base64::isValid`, `jam::Codec::Base64::appendEncoded`, `jam::Codec::Base64::applyToBytes`, `jam::Array`, `jam::Owner`, `jam::HashMap`, `jam::Function::Map` | `jam_core/text/jam_CodecBase64.h:45-93`, `jam_core/containers/jam_Array.h:11-46`, `jam_core/containers/jam_Owner.h:13-45` | Steps 1, 2, 3, 4, 5 |
| Application lifecycle, message dispatch, directory watcher | `jam_events` | `jam::ApplicationBase`, `START_JAM_APPLICATION`, `jam::MessageManager`, `jam::FileWatcher`, `jam::FileWatcher::Listener`, `jam::FileWatcher::Event` | `jam_events/messages/jam_ApplicationBase.h:22-95`, `jam_events/files/jam_FileWatcher.h` | Steps 1, 3, 4, 5 |
| Persistent settings file and model state trees | `jam_data_structures` | `jam::Properties`, `jam::Properties::readFromData`, `jam::Model`, `jam::PropertiesFile`, `jam::PropertiesFile::Options`, `jam::PropertiesServer`, `jam::PropertiesConnection` | `jam_data_structures/values/jam_Properties.h:154`, `jam_Properties.cpp:29-45,1430-1479`, `app_properties/jam_PropertiesFile.h:35-140` | Steps 1, 3, 5 |
| Geometry, transforms, colours, fonts, SVG tick path | `jam_graphics` | `jam::Point`, `jam::Rectangle`, `jam::AffineTransform`, `jam::Justification`, `jam::Colour`, `jam::Font`, `jam::Path`, `jam::Path::parseSvg`, `jam::PathStrokeType` | `jam_graphics/geometry/jam_Path.h:696` | Steps 2, 3, 4 |
| Dark-mode listener, popup menus, commands, drag-and-drop, pane focus | `jam_gui_basics` | `jam::Desktop::DarkModeSettingListener`, `jam::PopupMenu`, `jam::PopupMenu::Item::hasActiveSubMenu()`, `jam::CommandTarget`, `jam::CommandInfo`, `jam::CommandManager`, `jam::CommandID`, `jam::FileDragAndDropTarget`, `jam::MatrixComponent::focusPane` | `jam_gui_basics/commands/jam_CommandTarget.h:84-104`, `jam_gui_basics/menus/jam_PopupMenu.h:36-132`, `jam_gui_basics/mouse/jam_FileDragAndDropTarget.h:6-16`, `jam_gui_basics/layout/jam_MatrixComponent.h:146` | Steps 2, 4 |
| Audio device management and macOS CoreFoundation string bridge | `jam_audio_devices` | `jam::AudioDeviceManager`, `AudioDeviceManager::addAudioCallback (AudioIODeviceCallback&)`, `AudioDeviceManager::removeAudioCallback (AudioIODeviceCallback&)`, `jam::cfStringToJamString` | `jam_audio_devices/audio_io/jam_AudioDeviceManager.h:191,286,293`, `jam_audio_devices/native/jam_CoreFoundation_mac.h:9` | Step 3 |
| Real-time graph player bridge | `jam_audio_utils` | `jam::AudioProcessorPlayer`, `AudioProcessorPlayer::setProcessor (AudioProcessor&)`, `AudioProcessorPlayer::clearProcessor()` | `jam_audio_utils/players/jam_AudioProcessorPlayer.h:37-72` | Step 3 |
| Plugin hosting, scanning, audio graph, editors, ENAX client hooks | `jam_audio_processors` | `jam::AudioPluginFormatManager`, `jam::AudioPluginFormat`, `jam::AudioPluginInstance`, `jam::ClapPluginFormat`, `jam::ClapPluginInstance::HostIdentity`, `jam::VSTPluginFormat`, `jam::VST3PluginFormat`, `jam::AudioUnitPluginFormat`, `jam::KnownPluginList`, `jam::PluginDescription`, `jam::AudioProcessorGraph`, `jam::AudioGraphIOProcessor`, `jam::AudioProcessorEditor`, `jam::ENAXClientExtensions` | `jam_audio_processors/jam_audio_processors.h:71-106`, `jam_AudioPluginFormatManager.h:31-136`, `jam_KnownPluginList.h:81,100`, `jam_AudioProcessor.h:398,436` | Steps 3, 4 |
| Vulkan frame dispositions, fence sync, engine context dispatch, VMA image | `jam_vulkan` | `jam::VulkanGraphics`, `VulkanGraphics::FrameDisposition`, `VulkanGraphics::getDeviceLostTolerantDispositions()`, `VulkanGraphics::getSwapchainDispositions()`, `jam::VulkanGraphicsEngine`, `jam::VulkanImage` | `jam_vulkan/context/jam_VulkanGraphics.h:200-219,814-833`, `jam_vulkan/engine/jam_VulkanGraphicsEngine.cpp:158-170,357-433`, `jam_vulkan/resource/jam_VulkanImage.h:66` | Steps 8, 9 |

### 2. Pattern usage

| Pattern | Exemplar | Use sites | Step |
|---|---|---|---|
| Pure-JAM `gui-app` manifest, `Info.plist`, `resources.rc`, and `jam.cast` CMake template | `sandbox/archetype-app/project-info.md:36-67,222-345`, `sandbox/archetype-app/cast/spell.md:55-124`, `sandbox/archetype-app/cast/cmake.cast:86-354,453-456` | `end/project-info.md`, `end/cast/spell.md`, `end/cast/cmake.cast` | Step 6 |
| Signed-Release-only `POST_BUILD` gate (`CMAKE_BUILD_TYPE STREQUAL "Release" AND CAST_SIGN AND NOT CAST_PROFILE` so `scout` profile builds skip signing and `/Applications` install) | `jam/PLAN-jam-clean-room-juce.md:389,776,1508`, `jam/cast/jam.cast:338`, `end/cast/cmake.cast:114-116,418,431` | `end/cast/cmake.cast` | Step 6 |
| `jam::CommandTarget` four-method value-return contract with `Component` UUID disambiguation | `jam_audio_processors/view/jam_PluginEditor.h:159-176`, `jam_gui_basics/commands/jam_CommandTarget.h:84-104` | `end/Source/ui/ENDView.{h,cpp}`, `end/Source/ui/EditorView.{h,cpp}` | Step 4 |
| Direct `std::unique_ptr<jam::AudioProcessorEditor>` child component without `jam::JuceComponent` wrapper | `jam_audio_processors/processors/jam_AudioProcessorEditor.h:29`, `jam_audio_processors/format/jam_PluginWindow.h:20,61` | `end/Source/ui/EditorView.{h,cpp}` | Step 4 |
| Host extension propagation through `AudioPluginFormatManager::setHostService` and `ClapPluginInstance::HostIdentity` | `jam_audio_processors/format/jam_AudioPluginFormatManager.cpp:15-23`, `jam_audio_processors/format_types/clap/jam_ClapPluginInstance.cpp:249-260,298-300` | `end/Source/plugins/Nexus.{h,cpp}` | Step 3 |
| Base64 persistence via `jam::Codec::Base64::isValid` / `applyToBytes` and safe `Properties::readFromData` `isValid()` check on opaque plugin blobs | `jam_core/text/jam_CodecBase64.h:45-93`, `eve/Source/EVEProcessor.cpp:238`, `jam_data_structures/values/jam_Properties.cpp:29-45,1468-1479` | `end/Source/Main.{h,cpp}`, `end/Source/plugins/Session.cpp` | Steps 3, 5 |
| Explicit `vk::Fence` submit-and-wait discipline with `FrameDisposition` lookup tables | `jam_vulkan/context/jam_VulkanGraphics.cpp:234-274,995-1009` | `jam_vulkan/context/jam_VulkanGraphics.{h,cpp}` | Step 8 |

### 3. Names

| Family | Members | Intent | Step |
|---|---|---|---|
| `CommandTarget` query and dispatch family (`NAMES.md` Rule 5) | `getNextCommandTarget()`, `getAllCommands() const`, `getCommandInfo (CommandID) const`, `perform (const InvocationInfo&)` (`jam_CommandTarget.h:84-104`) | Traverses the command hierarchy and returns command metadata by value | Step 4 |
| `AudioProcessorPlayer` attachment pair (`NAMES.md` Rule 1) | `setProcessor (AudioProcessor&)`, `clearProcessor()` (`jam_AudioProcessorPlayer.h:64,72`) | Binds or detaches a referenced processor through `StateExchange` without nullable pointers | Step 3 |
| `AudioDeviceManager` callback registration pair (`NAMES.md` Rule 1) | `addAudioCallback (AudioIODeviceCallback&)`, `removeAudioCallback (AudioIODeviceCallback&)` (`jam_AudioDeviceManager.h:286,293`) | Registers or removes an audio callback by reference | Step 3 |
| `VulkanGraphics` frame-state boolean and wait family (`NAMES.md` Rule 5) | `renderPassActive`, `sceneContentValid`, `isSwapchainStale`, `inFlightFence`, `inFlightFencePending`, `waitForInFlightFence()` (`jam_VulkanGraphics.h:1185,1226,1386`) | Tracks active GPU submission state and synchronizes frame-resource reuse on the message thread | Step 8 |
| `File` location and atomic write family (`NAMES.md` Rule 5) | `getUserHomeDirectory()`, `getCurrentWorkingDirectory()`, `getCurrentExecutableFile()`, `createFileWithoutCheckingPath()`, `replaceWithText()` (`jam_File.h:37,510,573,1155,1297`) | Resolves canonical paths and writes text atomically with `jam::Result` status | Steps 1, 3, 5 |

### 4. Synthesis

| Rule | Established form | Exemplar |
|---|---|---|
| "String ownership boundary (JAM projects)." (`CODING.md`, T12) | Store owned text in `jam::String` and `jam::Strings`, pass borrowed text as `std::string_view`, pass UTF-8 byte counts via `.size()`, and delete every `.toJuceString()` bridge. | `end/Source/end/ENDModel.cpp:11-14` |
| "No `==` / `!=` on strings — use `Identifier`." (`CODING.md`, P3) | Key `Nexus::extensions` by `jam::Identifier` (`jam::AudioPluginInstance::HostServiceTable`) instead of `jam::String`. | `jam_audio_processors/format/jam_AudioPluginInstance.h:36` |
| "No out-parameters. Return the value. A getter is `const` and takes no out-parameter." (`CODING.md`, T1) | `getStateInformation()` returns `jam::MemoryBlock`, `getTypeForFile()` returns `std::optional<PluginDescription>`, `getAllCommands()` returns `jam::Array<CommandID>`, and `getCommandInfo()` returns `jam::CommandInfo`. | `jam_audio_processors/processors/jam_AudioProcessor.h:436`, `jam_gui_basics/commands/jam_CommandTarget.h:89,98` |
| "Pass ownership with `std::unique_ptr`" & "No non-owning naked pointers as members." (`CODING.md`, T3, T4) | `createEditor()` returns `std::unique_ptr<AudioProcessorEditor>`, `ZipFile` takes `std::unique_ptr<InputStream>`, and `setProcessor` / `addAudioCallback` / `removeAudioCallback` take references. | `jam_audio_utils/players/jam_AudioProcessorPlayer.h:64,72`, `jam_audio_devices/audio_io/jam_AudioDeviceManager.h:286,293` |
| "Move-only containers and direct `Point` fields." (`CODING.md`, P1) | Initialize move-only `jam::Array` returns with parentheses `const auto files (dir.findChildFiles (...))`, index via `.at()`, and read `jam::Point` `.x` and `.y` directly. | `end/Source/ui/TabView.cpp:220-221` |
| "Direct lookup over branch chains." (`MANIFESTO.md` **L**, **S**, P3/P6) | Drive Vulkan `vk::Result` handling exclusively through `getDeviceLostTolerantDispositions()` and `getSwapchainDispositions()` matching their header contract. | `jam_vulkan/context/jam_VulkanGraphics.h:814-833` |

### 5. Extend / Extract

| Need | Owner Module | Existing Abstraction | Proposed Extension / Extraction | Step |
|---|---|---|---|---|
| Skip frames on Vulkan host/device OOM without triggering `deferDeviceReinitialise()` | `jam_vulkan` | `VulkanGraphics::getDeviceLostTolerantDispositions()` and `getSwapchainDispositions()` (`jam_VulkanGraphics.h:814-833`, `jam_VulkanGraphics.cpp:234-274`) | Map `vk::Result::eErrorOutOfHostMemory` and `vk::Result::eErrorOutOfDeviceMemory` to `FrameDisposition::skip` in both static tables, matching the existing header specification. | Step 8 |
| Deterministic `inFlightFence` synchronization across windowed `beginFrame()`, `endFrame()`, and `submitAndWait()` without OOM deadlock | `jam_vulkan` | `VulkanGraphics::beginFrame()`, `endFrame()`, `submitAndWait()`, `createSyncObjects()`, and `inFlightFence` (`jam_VulkanGraphics.h:200-219,1226`, `jam_VulkanGraphics.cpp:276-558,995-1009,2693-2701`) | Add `bool inFlightFencePending { false };` and `bool waitForInFlightFence();`; set `inFlightFencePending = true` whenever `queue.submit (..., *inFlightFence)` returns `eSuccess` (including when `submitAndWait`'s `waitForFences` fails), recreate `inFlightFence` via `createSyncObjects()` (`inFlightFencePending = false`) only when `queue.submit` fails after `resetFences`, and call `waitForInFlightFence()` after `present` in `endFrame()` and at `beginFrame()` entry. | Step 8 |
| Non-crashing invalid-image return on transient VMA `eErrorOutOfDeviceMemory` | `jam_vulkan` | `VulkanImage::VulkanImage` (`jam_VulkanImage.h:66`, `jam_VulkanImage.cpp:17-64`) | Replace `EXPECT_FALSE;` at `jam_VulkanImage.cpp:62` with a `#if JAM_DEBUG` `Logger::write` diagnostic so `VulkanImage::create2D` returns an invalid `VulkanImage` (`isValid() == false`) on allocation failure as documented. | Step 8 |
| Prevent dirty-cache upload storm and macOS `CpuGraphicsEngine` flash over active `CAMetalLayer` on skipped frames | `jam_vulkan` | `VulkanGraphicsEngine::reinitialiseDeviceIfLost()` (`jam_VulkanGraphicsEngine.cpp:158-170`) and `createContextForHandle()` (`:357-433`) | Gate atlas/texture dirtying and `sendSynchronousChangeMessage()` in `reinitialiseDeviceIfLost()` inside `if (device.isLost())`, and guard the `#if JAM_MAC` `CpuGraphicsEngine::createContext` fallback at `:428` with `if (result == nullptr and not hasVulkanSurface)` so an attached Vulkan window keeps its last presented `CAMetalLayer` drawable when `beginFrame()` skips. | Step 9 |

### 6. Absence

| Need | Query | Result |
|---|---|---|
| Project-local hand-rolled framework fallback or Vulkan workaround in `end` | Targeted `saw_read` excerpts across `jam/index.md`, `jam_core`, `jam_events`, `jam_data_structures`, `jam_graphics`, `jam_gui_basics`, `jam_audio_devices`, `jam_audio_processors`, `jam_audio_utils`, `jam_vulkan`, and all 26 files in `end/Source/` | Zero unproven absences. Layer 1 APIs cover every `end` cutover need, and Layer 5 fixes in `jam_vulkan` resolve all four GPU memory-pressure defects at their owner. |

### Type Table

| JUCE type (`end` file:line) | JAM type | JAM file | Module | Members | Contract rows | Failure result | Users |
|---|---|---|---|---|---|---|---|
| `juce::JUCEApplication`, `juce::JUCEApplicationBase` (`Main.h:11`, `ENDView.cpp:200`, `Nexus.cpp:277`) | `jam::ApplicationBase`, `START_JAM_APPLICATION` | `jam_events/messages/jam_ApplicationBase.h` | `jam_events` | `initialise`, `shutdown`, `systemRequestedQuit`, `quit`, `getCommandLineParameters`, `getCommandLineParameterArray` | T6, T12 | Non-zero exit code on unhandled init failure | `Main.{h,cpp}`, `ENDView.cpp`, `Nexus.cpp` |
| `juce::PropertiesFile` (`Main.h:63-64`) | `jam::PropertiesFile` | `jam_data_structures/app_properties/jam_PropertiesFile.h` | `jam_data_structures` | `containsKey`, `getValue`, `getIntValue`, `setValue`, `saveIfNeeded` | T9, T12 | In-memory empty map when `File {}` is passed (`jam_PropertiesFile.cpp:166,248`) | `Main.{h,cpp}` |
| `juce::InterProcessLock` (`Main.h:72`) | `jam::InterProcessLock` | `jam_core/threads/jam_InterProcessLock.h` | `jam_core` | `enter`, `exit` | P12, T12 | `enter (0)` returns `false` when held | `Main.{h,cpp}` |
| `juce::Process` (`Main.cpp:53-54,222`) | `jam::Process` | `jam_core/threads/jam_Process.h` | `jam_core` | `setDockIconVisible`, `makeForegroundProcess` | — | No-op if OS rejects visibility change | `Main.cpp` |
| `juce::File` (`ConfigDirectory.h:52,58,75,96`, `ConfigModel.h:156`, `Nexus.h:98,112,119,152,169`, `Session.h:109,116`, `Main.cpp:326,400`, `EditorView.cpp:38,83,101`) | `jam::File` | `jam_core/files/jam_File.h` | `jam_core` | `getUserHomeDirectory`, `getCurrentWorkingDirectory`, `getCurrentExecutableFile`, `createFileWithoutCheckingPath`, `findChildFiles`, `getChildFile`, `hasFileExtension`, `loadFileAsString`, `replaceWithText` | P1, T1, T12, T13 | Empty `File {}` or `Result::fail` | `Main`, `Config*`, `Nexus`, `Session`, `EditorView` |
| `jam::File::Watcher` (`ConfigModel.h:58,156,162`) | `jam::FileWatcher` | `jam_events/files/jam_FileWatcher.h` | `jam_events` | `addFolder`, `coalesceEvents`, `addListener`, `Listener::fileChanged` | T13 | Ignores non-existent watched path | `ConfigModel.{h,cpp}` |
| `juce::MemoryBlock` (`Main.cpp:202,296`, `Session.cpp:192,246`) | `jam::MemoryBlock` + `jam::Codec::Base64` + `jam::Properties::readFromData` | `jam_core/memory/jam_MemoryBlock.h`, `jam_core/text/jam_CodecBase64.h`, `jam_data_structures/values/jam_Properties.h` | `jam_core`, `jam_data_structures` | `getData`, `getSize`, `append`, `Base64::isValid`, `Base64::appendEncoded`, `Base64::applyToBytes`, `Properties::readFromData` | P10, P13, T1 | `Base64::isValid` returns `false` on malformed text; `Properties::readFromData` returns `isValid() == false` without asserting on opaque third-party plugin blobs (`jam_Properties.cpp:29-45,1468-1479`) | `Main.cpp`, `Session.cpp` |
| `juce::MemoryInputStream`, `juce::ZipFile` (`Nexus.cpp:285-286`) | `jam::MemoryInputStream`, `jam::ZipFile` | `jam_core/streams/jam_MemoryInputStream.h`, `jam_core/zip/jam_ZipFile.h` | `jam_core` | `ZipFile (std::unique_ptr<InputStream>)`, `getEntry`, `uncompressTo` | T3 | `Result::fail` on corrupt archive | `Nexus.cpp` |
| `juce::DynamicLibrary` (`Nexus.h:212`, `Nexus.cpp:178`) | `jam::DynamicLibrary` | `jam_core/threads/jam_DynamicLibrary.h` | `jam_core` | `DynamicLibrary (std::string_view)` | P2, T12 | Null native handle on load failure | `Nexus.{h,cpp}` |
| `juce::ByteOrder`, `juce::String::fromCFString` (`Nexus.cpp:327-328`) | `jam::ByteOrder`, `jam::cfStringToJamString` | `jam_core/memory/jam_ByteOrder.h`, `jam_audio_devices/native/jam_CoreFoundation_mac.h` | `jam_core`, `jam_audio_devices` | `bigEndianInt`, `cfStringToJamString` | P13 | Zero / empty `jam::String` on null `CFStringRef` | `Nexus.cpp` |
| `juce::URL` (`SessionView.cpp:133`) | `jam::URL` | `jam_core/network/jam_URL.h` | `jam_core` | `isLocalFile`, `getLocalFile` | T12 | `isLocalFile() == false` on non-file URI | `SessionView.cpp` |
| `juce::AudioPluginFormatManager`, `jam::ClapPluginFormat` (`jam_clap`) (`Nexus.h:225`, `Nexus.cpp:140-147`, `Session.h:50,109,201`) | `jam::AudioPluginFormatManager`, `jam::ClapPluginFormat`, `jam::VSTPluginFormat`, `jam::VST3PluginFormat`, `jam::AudioUnitPluginFormat` | `jam_audio_processors/format/jam_AudioPluginFormatManager.h`, `format_types/*` | `jam_audio_processors` | `setHostService`, `addFormat`, `getFormats`, `createPluginInstanceAsync` | P2, P3, P6 | `InstanceResult` with null `instance` and `errorMessage` | `Nexus.{h,cpp}`, `Session.{h,cpp}` |
| `juce::KnownPluginList`, `juce::PluginDescription` (`Nexus.h:227`, `Nexus.cpp:156`, `Session.h:51,204`, `Session.cpp:130-135`) | `jam::KnownPluginList`, `jam::PluginDescription` | `jam_audio_processors/scanning/jam_KnownPluginList.h`, `processors/jam_PluginDescription.h` | `jam_audio_processors` | `addType`, `scanAndAddFile`, `getTypeForFile` | T1, T12 | `std::nullopt` when scan finds no matching plugin | `Nexus.{h,cpp}`, `Session.{h,cpp}` |
| `juce::AudioProcessorGraph`, `AudioGraphIOProcessor` (`Nexus.h:229-235`, `Nexus.cpp:88-93`, `Session.h:46-49,189-198`) | `jam::AudioProcessorGraph`, `jam::AudioGraphIOProcessor` | `jam_audio_processors/processors/jam_AudioProcessorGraph.h`, `jam_AudioGraphIOProcessor.h` | `jam_audio_processors` | `addNode`, `removeNode`, `getNodeForId`, `addConnection`, `getSampleRate`, `getBlockSize`, `midiChannelIndex`, `IODeviceType` | D1, D3, T13 | Null node pointer on invalid `NodeID` | `Nexus.{h,cpp}`, `Session.{h,cpp}` |
| `juce::AudioPluginInstance`, `juce::AudioProcessorEditor`, `jam::JuceComponent` (`Session.h:64,135`, `EditorView.h:155,205`) | `jam::AudioPluginInstance`, `jam::AudioProcessorEditor` | `jam_audio_processors/format/jam_AudioPluginInstance.h`, `processors/jam_AudioProcessorEditor.h` | `jam_audio_processors` | `getStateInformation`, `setStateInformation`, `createEditor`, `getName`, `isResizable` | T1, T3 | `createEditor()` returns `nullptr` for headless processor | `Session.{h,cpp}`, `EditorView.{h,cpp}` |
| `juce::AudioProcessorPlayer`, `juce::AudioDeviceManager` (`Nexus.h:237-239`, `Nexus.cpp:84-87,114,122,186-187`) | `jam::AudioProcessorPlayer`, `jam::AudioDeviceManager` | `jam_audio_utils/players/jam_AudioProcessorPlayer.h`, `jam_audio_devices/audio_io/jam_AudioDeviceManager.h` | `jam_audio_utils`, `jam_audio_devices` | `setProcessor`, `clearProcessor`, `getAvailableDeviceTypes`, `initialiseWithDefaultDevices`, `addAudioCallback`, `removeAudioCallback` | D1, D3, T4 | Non-empty error `jam::String` if device open fails | `Nexus.{h,cpp}` |
| `juce::DarkModeSettingListener`, `juce::Desktop` (`ENDStyle.h:9`, `ENDStyle.cpp:40,45`) | `jam::Desktop::DarkModeSettingListener`, `jam::Desktop` | `jam_gui_basics/desktop/jam_Desktop.h` | `jam_gui_basics` | `addDarkModeSettingListener`, `removeDarkModeSettingListener`, `darkModeSettingChanged` | T15 | Listener not invoked after removal | `ENDStyle.{h,cpp}` |
| `juce::FontOptions`, `juce::Path`, `juce::PathStrokeType`, `juce::Drawable::parseSVGPath`, `juce::Colour`, `juce::Rectangle`, `juce::Point`, `juce::AffineTransform`, `juce::Justification` (`ENDStyle.{h,cpp}`, `Nexus.cpp:23`, `TabView.{h,cpp}`, `EditorView.{h,cpp}`) | `jam::Font`, `jam::Path`, `jam::PathStrokeType`, `jam::Path::parseSvg`, `jam::Colour`, `jam::Rectangle`, `jam::Point`, `jam::AffineTransform`, `jam::Justification` | `jam_graphics/jam_graphics.h` | `jam_graphics` | `Path::parseSvg`, `Point::x`, `Point::y` | P1 | Empty `Path` on malformed SVG string | `ENDStyle`, `Nexus`, `TabView`, `EditorView` |
| `juce::ApplicationCommandTarget`, `juce::ApplicationCommandInfo`, `juce::CommandID`, `juce::PopupMenu`, `juce::FileDragAndDropTarget`, `juce::StringArray` (`ENDView.{h,cpp}`, `TabView.{h,cpp}`, `EditorView.{h,cpp}`) | `jam::CommandTarget`, `jam::CommandInfo`, `jam::CommandID`, `jam::PopupMenu`, `jam::FileDragAndDropTarget`, `jam::Strings` | `jam_gui_basics/commands/jam_CommandTarget.h`, `menus/jam_PopupMenu.h`, `mouse/jam_FileDragAndDropTarget.h` | `jam_gui_basics`, `jam_core` | `getNextCommandTarget`, `getAllCommands`, `getCommandInfo`, `perform`, `Item::hasActiveSubMenu`, `isInterestedInFileDrag`, `fileDragEnter`, `filesDropped` | P1, P6, T1, T12 | `perform` returns `false` on unhandled command | `ENDView`, `TabView`, `EditorView`, `ENDStyle` |

### Storage Table

| Owner | Member / Buffer | Primitive | Table P row | Access pattern |
|---|---|---|---|---|
| `Nexus` | `bundles` (`Nexus.h:207`) | `jam::Array<std::unique_ptr<std::remove_pointer_t<CFBundleRef>, decltype (&CFRelease)>>` | P1 | Append-only macOS `CFBundleRef` retention for `Nexus` lifetime |
| `Nexus` | `libraries` (`Nexus.h:212`) | `jam::Owner<jam::DynamicLibrary>` | P2 | Append-only Windows ENAX module retention with stable addresses |
| `Nexus` | `pluginModules` (`Nexus.h:216`) | `jam::Strings` | P13 | Deduplicated UTF-8 module paths via `addIfNotAlreadyThere` |
| `Nexus` | `extensions` (`Nexus.h:222`) | `jam::AudioPluginInstance::HostServiceTable` (`jam::HashMap<jam::Identifier, const void*>`) | P3 | Static setup at construction; O(1) `Identifier` lookup in `enax_get_extension` and `setHostService` |
| `Nexus` | `sessions` (`Nexus.h:248`) | `jam::HashMap<jam::UUID, std::unique_ptr<Session>>` | P3 | Keyed session ownership destroyed before `graph` |
| `Session` | `plugins` (`Session.h:207`) | `jam::HashMap<jam::UUID, jam::AudioProcessorGraph::NodeID>` | P3 | Keyed pane-UUID to graph-node lookup on message thread |
| `Session` | `Id::state` blob (`Session.cpp:174,249`) | `std::shared_ptr<const jam::MemoryBlock>` | P9, P10 | Constant serialized plugin state snapshot stored in `jam::PropertyValue` |
| `ENDStyle` | `graphics` (`ENDStyle.h:27`) | `jam::HashMap<jam::Identifier, jam::Svg::Flex::Segments>` | P3 | Theme SVG flex segments keyed by `Identifier` |
| `ENDView` | `sessions` (`ENDView.h:254`) | `jam::HashMap<jam::UUID, std::unique_ptr<SessionView>>` | P3 | Keyed `SessionView` ownership on message thread |
| `ENDView`, `EditorView`, `ConfigModel`, `Session` | `commands`, `paneCommands`, `events` | `jam::Function::Map<...>` | P6 | Zero-heap inline dispatch tables keyed by `jam::CommandID` or `jam::Identifier` |

### Thread Table

| Owner | Member / Boundary | Threads | Table D row | Mechanism |
|---|---|---|---|---|
| `Nexus` | `Nexus::run()` -> `handleAsyncUpdate()` (`Nexus.cpp:105-123`) | `Nexus` device-init `jam::Thread` -> Message thread | D1, D6 | Background thread calls `deviceManager.initialiseWithDefaultDevices (2, 2)`, then `triggerAsyncUpdate()` attaches `deviceManager.addAudioCallback (player)` on the message thread |
| `Nexus` / `jam_audio_devices` / `jam_audio_utils` | `deviceManager` -> `player` -> `graph` (`Nexus.h:229,237-239`) | Message thread -> Audio device thread | D1, D3, D4 | `AudioDeviceManager`, `AudioProcessorPlayer`, and `AudioProcessorGraph` publish callback and topology updates via lock-free `jam::StateExchange` with pre-allocated buffers |
| `ENDModel` | `ENDModel::setMessage` (`ENDModel.cpp:11-14`) | Any thread -> Message/UI thread | D5 | Lock-free `Model::storeValue` into pre-allocated `Parameters` text ring |
| `VulkanGraphics` | `inFlightFence` / `inFlightFencePending` (`jam_VulkanGraphics.h:1226`) | Message thread -> GPU queue | — | Message-thread-only `EXPECT_MESSAGE_THREAD` submission and `waitForFences` before per-frame command-buffer/arena reset |

### Call-Site Table

| File:line | Old call | New call |
|---|---|---|
| `end/cast/source.cast:2` | `#include <JuceHeader.h>` | `#include <jam.h>` |
| `end/cast/bimaps.md:64` | `juce::CommandID` | `jam::CommandID` |
| `end/cast/cmake.cast:537` | `$<TARGET_PROPERTY:${PROJECT_NAME},JUCE_ICON_FILE>` | `${CAST_BUNDLE_ICON_${PROJECT_NAME}}` |
| `end/cast/cmake.cast:564-572` | `if(NOT EXISTS "${CAST_PREBUILT_EVE}") execute_process(...) endif()` | `execute_process(COMMAND cast "${CMAKE_CURRENT_LIST_DIR}/:::pluginManifest:::" "--${CAST_PLUGIN_LANE}" ENCODING UTF-8 COMMAND_ERROR_IS_FATAL ANY)` |
| `Source/end/ENDModel.h:6,37` | `#include <JuceHeader.h>`, `JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ENDModel)` | `#include <jam.h>`, `JAM_DECLARE_NON_COPYABLE (ENDModel)` |
| `Source/config/ConfigDirectory.h:2,52,55,58,75,96,122` | `<JuceHeader.h>`, `juce::File`, `JUCE_STRINGIFY (CAST_CONFIG_DIRECTORY)` | `<jam.h>`, `jam::File`, `JAM_STRINGIFY (CAST_CONFIG_DIRECTORY)` |
| `Source/config/ConfigDirectory.cpp:12-14,21-24,31-34,41-44,60,73` | `juce::File::getSpecialLocation (juce::File::userHomeDirectory)`, `.toJuceString()`, `jam::File { jam::String { file.getFullPathName() } }` | `jam::File::getUserHomeDirectory()`, direct `std::string_view` / `jam::File` |
| `Source/config/ConfigModel.h:2,58,156,162,179`, `.cpp:131` | `<JuceHeader.h>`, `jam::File::Watcher`, `const juce::File&`, `JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR` | `<jam.h>`, `jam::FileWatcher`, `const jam::File&`, `JAM_DECLARE_NON_COPYABLE` |
| `Source/config/ConfigTheme.cpp:3,12,91,100,103,112,123,128` | `const juce::File&`, `.toJuceString()`, unchecked `file.replaceWithText (...)` | `const jam::File&`, direct `jam::String` / `std::string_view`, `EXPECT (file.replaceWithText (...).wasOk())` |
| `Source/config/ConfigShader.cpp:10-16` | `juce::File`, `dir.findChildFiles (juce::File::findFiles, false, ...toJuceString())`, `presetFiles.getReference (0)` | `jam::File`, `dir.findChildFiles (jam::File::TypesOfFileToFind::findFiles, false, ...)`, `presetFiles.at (0)` |
| `Source/style/ENDStyle.h:2,9,17` | `<JuceHeader.h>`, `juce::DarkModeSettingListener`, `juce::FontOptions getOverlayFont() const` | `<jam.h>`, `jam::Desktop::DarkModeSettingListener`, `jam::Font getOverlayFont() const` |
| `Source/style/ENDStyle.cpp:8-30,40,45,130,172,180,184,240-342` | `juce::Rectangle`, `juce::AffineTransform`, `juce::Desktop`, `juce::FontOptions`, `juce::Justification`, `juce::Colour`, `juce::PopupMenu::Item`, `juce::Path`, `juce::Drawable::parseSVGPath`, `juce::PathStrokeType`, `juce::Point`, `item.subMenu != nullptr and item.subMenu->getNumItems() > 0` | `jam::Rectangle`, `jam::AffineTransform`, `jam::Desktop`, `jam::Font`, `jam::Justification`, `jam::Colour`, `jam::PopupMenu::Item`, `jam::Path`, `jam::Path::parseSvg`, `jam::PathStrokeType`, `jam::Point`, `item.hasActiveSubMenu()` |
| `Source/plugins/Nexus.h:2-3,98-258` | `<JuceHeader.h>`, `JUCE_MAC`, `JUCE_WINDOWS`, `juce::File`, `juce::DynamicLibrary`, `jam::HashMap<jam::String, const void*>`, `juce::AudioPluginFormatManager`, `juce::KnownPluginList`, `juce::AudioProcessorGraph`, `juce::AudioProcessorPlayer`, `juce::AudioDeviceManager` | `<jam.h>`, `JAM_MAC`, `JAM_WINDOWS`, `jam::File`, `jam::DynamicLibrary`, `jam::AudioPluginInstance::HostServiceTable`, `jam::AudioPluginFormatManager`, `jam::KnownPluginList`, `jam::AudioProcessorGraph`, `jam::AudioProcessorPlayer`, `jam::AudioDeviceManager` |
| `Source/plugins/Nexus.cpp:2,23,87-94,107,122,138-188,258-368` | `juce::Point<float>`, `juce::Time`, `player.setProcessor (&graph)`, `juce::AudioProcessorGraph::AudioGraphIOProcessor`, `deviceManager.addAudioCallback (&player)`, `juce::addDefaultFormatsToManager`, `jam::ClapPluginFormat (extensions, ...)`, stub `knownPluginList.addType` before `registerAudioUnit`, `removeAudioCallback (&player)`, `player.setProcessor (nullptr)`, `JUCEApplicationBase::getCommandLineParameterArray().getReference (0)`, `juce::ZipFile { stream }`, `stamp.replaceWithText (...)`, `juce::String::fromCFString` | `jam::Point<float>`, `jam::Time`, `player.setProcessor (graph)`, `jam::AudioGraphIOProcessor (jam::AudioGraphIOProcessor::IODeviceType::*)`, `deviceManager.addAudioCallback (player)`, `formatManager.setHostService` + `jam::ClapPluginFormat (HostIdentity)` + `VSTPluginFormat` + `VST3PluginFormat` + `AudioUnitPluginFormat`, `registerAudioUnit` before `knownPluginList.scanAndAddFile (eve.getFullPathName(), true, *format)`, `removeAudioCallback (player)`, `player.clearProcessor()`, `jam::ApplicationBase::getCommandLineParameterArray().at (0)`, `jam::ZipFile { std::make_unique<jam::MemoryInputStream> (...) }`, `stamp.replaceWithText (...).wasOk()`, `jam::cfStringToJamString` |
| `Source/plugins/Session.{h:7,46-213, cpp:6-249}` | `juce::AudioProcessorGraph`, `juce::AudioPluginFormatManager`, `juce::KnownPluginList`, `juce::AudioPluginInstance`, `juce::AudioPluginFormat`, `knownPluginList.scanAndAddFile (..., typesFound, *format)`, `createPluginInstanceAsync` 2-arg callback, `instance->enableAllBuses()`, `processor.getVSTClient()`, `getStateInformation (block)` | `jam::AudioProcessorGraph`, `jam::AudioPluginFormatManager`, `jam::KnownPluginList`, `jam::AudioPluginInstance`, `jam::AudioPluginFormat`, `knownPluginList.scanAndAddFile (..., true, *format)` + `knownPluginList.getTypeForFile (...)`, `createPluginInstanceAsync` `InstanceResult` callback, `processor.getStateInformation()` value return + `chunk.isValid() and chunk.hasProperty (Id::uuid)` |
| `Source/ui/ENDView.{h:7,23,67-84,262,272, cpp:94-117,196-381}` | `<JuceHeader.h>`, `juce::ApplicationCommandTarget`, `void getAllCommands (juce::Array<juce::CommandID>&)`, `void getCommandInfo (juce::CommandID, juce::ApplicationCommandInfo&)`, `juce::JUCEApplication::getInstance()` | `<jam.h>`, `jam::CommandTarget`, `using jam::Component::getUUID; using jam::Component::findByUUID;`, `jam::Array<jam::CommandID> getAllCommands() const`, `jam::CommandInfo getCommandInfo (jam::CommandID) const`, `jam::ApplicationBase::getInstance()` |
| `Source/ui/SessionView.{h:7, cpp:133}` | `<JuceHeader.h>`, `juce::URL` | `<jam.h>`, `jam::URL` |
| `Source/ui/TabView.{h:7,121,214,248,256,266, cpp:95-131,266-312}` | `<JuceHeader.h>`, `juce::CommandID`, `juce::PopupMenu`, `juce::Point<int>`, `offset.getX()`, `offset.getY()` | `<jam.h>`, `jam::CommandID`, `jam::PopupMenu`, `jam::Point<int>`, `offset.x`, `offset.y` |
| `Source/ui/EditorView.{h:6,31,64-80,106-156,205,214, cpp:37-49,80-186,213-230,280-300}` | `<JuceHeader.h>`, `juce::ApplicationCommandTarget`, `juce::FileDragAndDropTarget`, `juce::StringArray`, `std::unique_ptr<jam::JuceComponent> editor`, `createEditorAndMakeActive()`, `editorBeingDeleted` | `<jam.h>`, `jam::CommandTarget`, `jam::FileDragAndDropTarget` (`const jam::Strings&`), `std::unique_ptr<jam::AudioProcessorEditor> editor`, `session.getPlugin (uuid).createEditor()` |
| `Source/Main.{h:2,11,17-18,29,38-39,63-64,72,84, cpp:16,52-55,202,221-223,231-239,252,259,296-308,326,363,367,389,400-402,419}` | `<JuceHeader.h>`, `juce::JUCEApplication`, `JUCE_DEBUG`, `JUCE_MAC`, `JUCE_WINDOWS`, `juce::PropertiesFile`, `juce::InterProcessLock`, `juce::Process`, `MemoryBlock::toBase64Encoding` / `fromBase64Encoding`, `START_JUCE_APPLICATION` | `<jam.h>`, `jam::ApplicationBase`, `JAM_DEBUG`, `JAM_MAC`, `JAM_WINDOWS`, `jam::PropertiesFile`, `jam::InterProcessLock`, `jam::Process`, `jam::Codec::Base64::appendEncoded` / `isValid` + `applyToBytes`, `START_JAM_APPLICATION` |
| `jam_vulkan/context/jam_VulkanGraphics.cpp:239-240,263-264` | `{ vk::Result::eErrorOutOfHostMemory, FrameDisposition::reinitialise }`, `{ vk::Result::eErrorOutOfDeviceMemory, FrameDisposition::reinitialise }` | `{ vk::Result::eErrorOutOfHostMemory, FrameDisposition::skip }`, `{ vk::Result::eErrorOutOfDeviceMemory, FrameDisposition::skip }` |
| `jam_vulkan/context/jam_VulkanGraphics.cpp:282,472-555,995-1009` | Unwaited `resetFences (*inFlightFence)` and `queue.submit (..., *inFlightFence)` | `waitForInFlightFence()` at `beginFrame()` entry and post-`present` `endFrame()`, guarded by `inFlightFencePending` |
| `jam_vulkan/resource/jam_VulkanImage.cpp:60-63` | `EXPECT_FALSE;` on `vmaCreateImage` failure | `#if JAM_DEBUG Logger::write (...); #endif` returning an invalid `VulkanImage` |
| `jam_vulkan/engine/jam_VulkanGraphicsEngine.cpp:162-170,427-430` | Unconditional `GlyphAtlas::setDirty()` / `textureCache.setDirty()` / `sendSynchronousChangeMessage()`, and `if (result == nullptr) result = CpuGraphicsEngine::createContext (...)` | Dirty/notify inside `if (device.isLost())`, and `if (result == nullptr and not hasVulkanSurface) result = CpuGraphicsEngine::createContext (...)` |

## Validation Gate

CONDUCTOR validates each step before the next step against MANIFESTO.md (BLESSED), NAMES.md, CODING.md, and locked PLAN decisions.
CONDUCTOR allows zero deviation and zero scope drift.
@Auditor runs once per sprint part after ARCHITECT's runtime report, or after the first verification build under explicit `no gate`.

### Tests

| Test | Input | Expected result | Reference source |
|---|---|---|---|
| G3 zero-JUCE and primitive scan | `saw_read` `find` for `juce::`, `JUCE_`, `JuceHeader.h`, `jassert`, `std::vector`, `std::string`, `std::mutex`, `std::thread`, `std::function` across `end/{project-info.md,CMakeLists.txt,pluginBundle.cmake,cast,Source}` | Zero matches (except `std::string_view` borrowed views and `std::shared_ptr<const jam::MemoryBlock>` per Table P row P9) | `jam/PLAN-jam-clean-room-juce.md:772,1501` |
| `end/SPEC.md` conformance checklist (G1 baseline vs G4 Debug / G6 unsigned Release / G8 installed) | 1. **Window & style (`SPEC.md` §1.3–1.4):** launch `END`, resize/move window, toggle `alwaysOnTop`, `titleBarButtons`, `appearance` (`AUTO`/`LIGHT`/`DARK`), hot-edit `~/.config/{dev,end}/display.md` and `theme.md` (valid + malformed rows), hot-reload background and post-process shaders.<br>2. **Tabs & panes (`SPEC.md` §1.1, §2):** `newTab`, `nextTab`, `prevTab`, tab double-click rename + `onEditorHide` focus return, `splitVertical`, `splitHorizontal`, corner-drag split/join preview and commit, `PaneEdge` seam drag, `Area Options` popup menu (icons, enabled/disabled neighbours, split/join/swap), `reducePane*`/`expandPane*`, directional `MatrixCommandId` focus, `normal`/`open`/`prefix` key layers.<br>3. **Close & cwd cascade (`SPEC.md` §1.7, §2):** new pane inherits last focused `cwd`, closing markdown view clears `markdownFile` first, `closeTerminalPane` / shell `exit` closes pane -> last pane closes tab -> last tab quits or hides window.<br>4. **Plugin scan & hosting (`SPEC.md` §1.5–1.7):** `pluginBundle.cmake` builds JUCE-free `EVE` directly; `Nexus::getOrCreatePlugin` offloads archive and writes `.plugins-stamp`; host JUCE-free `EVE` via ENAX (shared `VulkanGraphicsEngine`, IPC `PropertiesServer`, focus/size/cwd sync) and drag-drop third-party CLAP, VST2, VST3, and AU plugins.<br>5. **Standalone vs daemon server (`SPEC.md` §1.7–1.8):** with `server: false`, `settings` writes no disk file and `cmd+q` exits cleanly with 0 leaks; with `server: true`, first launch spawns detached `--server` holding `END.server` lock, window close hides Dock icon while keeping `Nexus`/shells alive, second launch reconnects via `END.settings` `port` and re-materializes the window and plugin states. | Candidate matches installed JUCE `END` baseline across all 5 groups with zero `LeakDetector` leaks in Debug (G4), skips `/Applications/END.app` overwrite under `--debug` and `--no-sign` (G6), and preserves signing identity for `whatdbg` TCC inheritance on signed Release install (G7–G8). | `end/SPEC.md:53-512`, `jam/PLAN-jam-clean-room-juce.md:770-778,1501-1511` |
| `jam_clap` retirement check (Step 51) | `saw_read` `find` for `jam_clap` across `jam/{modules.md,index.md,cast}` and all active `project-info.md` manifests in `dev/` | `jam/jam_clap/` does not exist and zero active manifests or tables reference `jam_clap` | `jam/PLAN-jam-clean-room-juce.md:1509,1511` |
| Vulkan GPU memory-pressure load test (Part B, Step 52.1) | Open `END` with active shader/panes while `caroline` loads and generates with `qwen3.5:9b` (~5.5 GB) and `qwen4:35b-quasar` (~8.74 GB, ~85% GPU load) on macOS (and Windows DirectComposition path) | `END` renders with zero window flashing, zero CPU-fallback tearing, zero `deferDeviceReinitialise()` calls, zero load-induced swapchain recreation, and keeps the last presented frame if a frame skips on OOM | `jam/PLAN-jam-clean-room-juce.md:1521-1531` |

### Audit Slices

Each post-code `@Auditor` slice stays at 6 files or fewer (`CAROL.md` Specialists).

- **Part A (32 files across 6 slices):**
  1. **Slice 1 (6 files):** `end/Source/end/ENDModel.h`, `end/Source/config/{ConfigDirectory.h,ConfigDirectory.cpp,ConfigModel.h,ConfigModel.cpp,ConfigTheme.cpp}`.
  2. **Slice 2 (5 files):** `end/Source/config/ConfigShader.cpp`, `end/Source/style/{ENDStyle.h,ENDStyle.cpp}`, `end/Source/{Main.h,Main.cpp}`.
  3. **Slice 3 (4 files):** `end/Source/plugins/{Nexus.h,Nexus.cpp,Session.h,Session.cpp}`.
  4. **Slice 4 (6 files):** `end/Source/ui/{ENDView.h,ENDView.cpp,SessionView.h,SessionView.cpp,TabView.h,TabView.cpp}`.
  5. **Slice 5 (5 files):** `end/Source/ui/{EditorView.h,EditorView.cpp}`, `jam/{modules.md,index.md,cast/spell.md}`.
  6. **Slice 6 (6 files):** `end/SPEC.md`, `end/project-info.md`, `end/cast/{spell.md,cmake.cast,source.cast,bimaps.md}`.
- **Part B (4 files in 1 slice):**
  1. **Slice 1 (4 files):** `jam/jam_vulkan/context/{jam_VulkanGraphics.h,jam_VulkanGraphics.cpp}`, `jam/jam_vulkan/resource/jam_VulkanImage.cpp`, `jam/jam_vulkan/engine/jam_VulkanGraphicsEngine.cpp`.

### Rollback

- Back up `/Applications/END.app` before running the signed Release install (`G7`).
- Restore `/Applications/END.app` from backup if `G8` fails, preserving macOS TCC permissions for `whatdbg` (`jam/PLAN-jam-clean-room-juce.md:779,1508`).
- Revert uncommitted edits via `saw undo <tx-id>` or ARCHITECT-instructed `git` before `/log`.

### Tracker Lines

- `jam/TODO-jam-clean-room-juce.md:57` — update the Stage 9 (`end`) row as Part A and Part B complete.
- `jam/TODO-jam-clean-room-juce.md:203` — check off `Step 50 — Tables and sources; pay DEBT-20261210T105612 in end`.
- `jam/TODO-jam-clean-room-juce.md:204` — check off `Step 51 — Conformance and cutover; delete jam_clap`.
- `jam/TODO-jam-clean-room-juce.md:205` — drain and close `DEBT-20261210T105612` in `jam/DEBT.md` after `eve` and `end` log.
- `jam/TODO-jam-clean-room-juce.md:207` — check off `Step 52.1 — Harden jam_vulkan under GPU memory pressure` and open `caroline` `DEBT-20261218T022606`.
- `jam/TODO-jam-clean-room-juce.md:269` — update the `end` `juce::` line count to `0 (<date>)`.
- `jam/TODO-jam-clean-room-juce.md:328` — mark `jam_clap` deleted in Step 51.
- `end/SPEC.md:15,33,247,271` — update JUCE, `jam_clap`, and `juce::PluginHostType::END` wording to pure JAM and `jam_audio_processors` in Step 7.

## Steps

### Step 1: Cut over `ENDModel` and `Source/config/*` to pure JAM (Part A — Step 50)
**Scope:** `end/Source/end/ENDModel.h`, `end/Source/config/{ConfigDirectory.h,ConfigDirectory.cpp,ConfigModel.h,ConfigModel.cpp,ConfigTheme.cpp,ConfigShader.cpp}`.
**Action:**
1. Replace `#include <JuceHeader.h>` with `#include <jam.h>` in `ENDModel.h:6`, `ConfigDirectory.h:2`, and `ConfigModel.h:2`.
2. Replace `JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR` with `JAM_DECLARE_NON_COPYABLE` in `ENDModel.h:37` and `ConfigModel.h:179`.
3. Replace `JUCE_STRINGIFY (CAST_CONFIG_DIRECTORY)` in `ConfigDirectory.h:55` with `JAM_STRINGIFY (CAST_CONFIG_DIRECTORY)`.
4. Replace every `juce::File` in `ConfigDirectory.{h,cpp}`, `ConfigModel.{h,cpp}`, `ConfigTheme.cpp`, and `ConfigShader.cpp` with `jam::File`.
5. Replace `juce::File::getSpecialLocation (juce::File::userHomeDirectory)` (`ConfigDirectory.cpp:13`) with `jam::File::getUserHomeDirectory()`.
6. Replace `jam::File::Watcher`, `Listener`, and `Event` in `ConfigModel.h:58,156,162` and `ConfigModel.cpp:131` with `jam::FileWatcher`, `jam::FileWatcher::Listener`, and `jam::FileWatcher::Event`.
7. Delete every `.toJuceString()` bridge and redundant `jam::File { jam::String { file.getFullPathName() } }` wrapper (`ConfigDirectory.cpp:23,33,43,73`, `ConfigTheme.cpp:12,100,103,123,128`, `ConfigShader.cpp:14`).
8. Check `const auto written { file.replaceWithText (BinaryData::getString (fileName)) }; EXPECT (written.wasOk());` in `ConfigTheme::saveToPath` (`ConfigTheme.cpp:103`).
9. Call `const auto presetFiles (dir.findChildFiles (jam::File::TypesOfFileToFind::findFiles, false, jam::VulkanShaderFormat::getExtension().at (jam::VulkanShaderFormat::slang)));` in `ConfigShader.cpp:11-16` and read `presetFiles.at (0)`.
10. Remove stale `juce::` tokens from existing header blocks in touched headers without writing new comments (`CAROL.md` Code Hygiene).
**Inventory:** Layer 1 API rows `jam_core` and `jam_events`; Layer 3 Names row `File`; Layer 4 Synthesis rows 1 and 5; Table P rows P1 and P13; Table T rows T12 and T13.
**Validation:** CONDUCTOR checks zero `juce::`, `JUCE_`, or `JuceHeader.h` remain in `Source/end/*` and `Source/config/*` and verifies `Result::wasOk()`.

### Step 2: Cut over `ENDStyle` to pure JAM and `jam::PopupMenu::Item` (Part A — Step 50)
**Scope:** `end/Source/style/{ENDStyle.h,ENDStyle.cpp}`.
**Action:**
1. Replace `#include <JuceHeader.h>` with `#include <jam.h>` in `ENDStyle.h:2`.
2. Inherit `private jam::Desktop::DarkModeSettingListener` (`ENDStyle.h:9`) and call `jam::Desktop::getInstance()` (`ENDStyle.cpp:40,45`).
3. Change `ENDStyle::getOverlayFont() const` return type from `juce::FontOptions` to `jam::Font` (`ENDStyle.h:17`, `ENDStyle.cpp:130`, `jam/PLAN-jam-clean-room-juce.md:1499`).
4. Replace `juce::Rectangle`, `juce::Point`, `juce::AffineTransform`, `juce::Justification`, `juce::Colour`, `juce::Path`, `juce::PathStrokeType`, and `juce::PopupMenu::Item` across `ENDStyle.cpp` with `jam::` types.
5. Replace `juce::Drawable::parseSVGPath ("M43 11L16.875 37L5 25.1818")` (`ENDStyle.cpp:259`) with `jam::Path::parseSvg ("M43 11L16.875 37L5 25.1818")`.
6. Replace `item.subMenu != nullptr and item.subMenu->getNumItems() > 0` (`ENDStyle.cpp:284`) with `item.hasActiveSubMenu()`.
**Inventory:** Layer 1 API rows `jam_graphics` and `jam_gui_basics`; Layer 4 Synthesis row 5; `DEBT-20261210T105612`.
**Validation:** CONDUCTOR checks zero `juce::`, `FontOptions`, or `Drawable` remain in `Source/style/*` and verifies `getOverlayFont()` returns `jam::Font`.

### Step 3: Cut over `Nexus` and `Session` plugin hosting and audio graph to pure JAM (Part A — Step 50)
**Scope:** `end/Source/plugins/{Nexus.h,Nexus.cpp,Session.h,Session.cpp}`.
**Action:**
1. Replace `#include <JuceHeader.h>`, `#if JUCE_MAC`, `#if JUCE_WINDOWS`, and `JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR` in `Nexus.{h,cpp}` and `Session.{h,cpp}` with `#include <jam.h>`, `#if JAM_MAC`, `#if JAM_WINDOWS`, and `JAM_DECLARE_NON_COPYABLE`.
2. Update `Nexus` members (`Nexus.h:212,222-239`) to `jam::Owner<jam::DynamicLibrary> libraries`, `jam::AudioPluginInstance::HostServiceTable extensions`, `jam::AudioPluginFormatManager formatManager`, `jam::KnownPluginList knownPluginList`, `jam::AudioProcessorGraph graph`, `jam::AudioProcessorGraph::NodeID audioInputId`, `audioOutputId`, `midiInputId`, `jam::AudioProcessorPlayer player`, and `jam::AudioDeviceManager deviceManager`.
3. Change `mouseEventCallback` (`Nexus.cpp:23`) to `static void (* const mouseEventCallback) (jam::Point<float>, jam::ModifierKeys, jam::Time)`, matching `jam_ENAXClientExtensions.cpp:13,25`.
4. Call `player.setProcessor (graph)` (`Nexus.cpp:87`) and build `jam::AudioGraphIOProcessor` nodes with `jam::AudioGraphIOProcessor::IODeviceType::{audioInputNode,audioOutputNode,midiInputNode}` (`:88-93`).
5. Call `deviceManager.addAudioCallback (player)` in `handleAsyncUpdate()` (`Nexus.cpp:122`), and call `deviceManager.removeAudioCallback (player)` plus `player.clearProcessor()` in `~Nexus()` (`:186-187`).
6. Key `extensions` by `jam::Identifier` (`Nexus.cpp:127-135,260`) and register each service through `formatManager.setHostService (serviceId, serviceTable)`. Register `jam::ClapPluginFormat (jam::ClapPluginInstance::HostIdentity { jam::String { ProjectInfo::projectName }, jam::String { ProjectInfo::companyName }, jam::String { hostUrl }, jam::String { ProjectInfo::versionString } })` (`jam_ClapPluginFormat.h:43`), `jam::VSTPluginFormat`, `jam::VST3PluginFormat`, and `#if JAM_MAC` `jam::AudioUnitPluginFormat` in `Nexus::addFormats()` (`:138-148`). `jam::ClapPluginFormat` takes only `HostIdentity` because `KnownPluginList::scanAndAddFile` passes explicit plugin paths.
7. In `Nexus::registerEVE()` (`Nexus.cpp:150-167`), run `#if JAM_MAC if (eve.hasFileExtension (files::audioUnitExtension.toStringView())) registerAudioUnit (addBundle (eve)); #endif` first, then call `knownPluginList.scanAndAddFile (eve.getFullPathName(), true, *format)` so `knownPluginList` stores the full `PluginDescription` (including `uniqueIdentifier`) for VST2, VST3, AU, and CLAP (`jam_KnownPluginList.cpp:101-118`).
8. Migrate `addPluginModule`, `getManifestFile`, `getOrCreatePlugin`, `getOSType`, and `addBundle` (`Nexus.cpp:169-181,274-368`) to `jam::File`, `jam::DynamicLibrary`, `jam::ApplicationBase::getCommandLineParameterArray().at (0)`, `jam::ZipFile { std::make_unique<jam::MemoryInputStream> (...) }`, `jam::File::createFileWithoutCheckingPath`, `stamp.replaceWithText (pluginsHash).wasOk()`, `jam::ByteOrder::bigEndianInt (jam::cfStringToJamString (...).c_str())`, and `.c_str()` / `.size()`.
9. In `Session` (`Session.{h,cpp}`), migrate all types to `jam::`, iterate `const auto& format : formatManager.getFormats()` in `getPluginFormat` (`Session.cpp:52-62`), and call `knownPluginList.scanAndAddFile (file.getFullPathName(), true, *format)` plus `knownPluginList.getTypeForFile (file.getFullPathName())` in `loadPlugin` (`:130-143`) with `jam::AudioPluginFormat::InstanceResult`.
10. Delete `instance->enableAllBuses()` and read `const auto block { processor.getStateInformation() };` by value in `Session::addPlugin` (`Session.cpp:169,192`) and `setPluginStates` (`:246`). Guard the `Id::uuid` peek with `chunk.isValid() and chunk.hasProperty (Id::uuid)` after `jam::Properties::readFromData (block.getData(), block.getSize())` (`EVEProcessor.cpp:238`). `Properties::readFromData` bounds-checks opaque third-party plugin blobs without asserting (`jam_Properties.cpp:29-45,1468-1479`). Connect MIDI via `jam::AudioProcessorGraph::midiChannelIndex` and strip stale `juce::` tokens from `Nexus.h` and `Session.h`.
**Inventory:** Layer 1 API rows `jam_core`, `jam_events`, `jam_data_structures`, `jam_audio_devices`, `jam_audio_utils`, `jam_audio_processors`; Layer 2 Pattern rows 5 and 6; Layer 3 Names rows 2, 3, 5; Layer 4 Synthesis rows 1, 2, 3, 4; Table P rows P2, P3, P9, P10, P13; Table T rows T1, T3, T4, T7, T9, T12, T13; Table D rows D1, D3, D4, D6.
**Validation:** CONDUCTOR checks zero `juce::`, `JUCE_`, or `jam_clap` tokens remain in `Source/plugins/*` and verifies reference calls on `player` and `deviceManager`.

### Step 4: Cut over `ENDView`, `SessionView`, `TabView`, and `EditorView` to pure JAM (Part A — Step 50)
**Scope:** `end/Source/ui/{ENDView.h,ENDView.cpp,SessionView.h,SessionView.cpp,TabView.h,TabView.cpp,EditorView.h,EditorView.cpp}`.
**Action:**
1. Replace `#include <JuceHeader.h>` and `JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR` across all eight files with `#include <jam.h>` and `JAM_DECLARE_NON_COPYABLE`.
2. Migrate `ENDView` and `EditorView` from `juce::ApplicationCommandTarget` to `jam::CommandTarget`, adding `using jam::Component::getUUID; using jam::Component::findByUUID;`.
3. Return `jam::CommandTarget*` from `getNextCommandTarget()`, return `jam::Array<jam::CommandID>` by value from `getAllCommands() const`, and return `jam::CommandInfo` by value from `getCommandInfo (jam::CommandID) const`.
4. Replace every `juce::CommandID` with `jam::CommandID`, and call `jam::ApplicationBase::getInstance()->systemRequestedQuit()` in `ENDView.cpp:200`.
5. Replace `juce::URL` in `SessionView::getTabName` (`SessionView.cpp:133`) with `jam::URL { jam::PropertyConvert::toString (terminal.getProperty (Id::cwd)) }`.
6. Replace `juce::CommandID`, `juce::PopupMenu`, and `juce::Point<int>` in `TabView.{h,cpp}` with `jam::` types, and change `offset.getX()` / `offset.getY()` (`TabView.cpp:98,101,117`) to `offset.x` / `offset.y`.
7. Verify `focusPane` calls (`TabView.cpp:19`, `SessionView.cpp:51`, `EditorView.cpp:89`) bind to `jam::MatrixComponent::focusPane (Component&, CommandID = map::MatrixCommandId::focusPane)` (`jam_MatrixComponent.h:146`, `jam/DEBT.md:10`).
8. Migrate `EditorView::DropTarget` (`EditorView.h:106-135`, `.cpp:80-102`) to `jam::FileDragAndDropTarget` taking `const jam::Strings& files` and indexing `files.at (0)` with `jam::File`.
9. Change `editor` (`EditorView.h:205`) to `std::unique_ptr<jam::AudioProcessorEditor>`, delete `getProcessorEditor()` and `editorBeingDeleted` (`EditorView.cpp:47-48,114-119,215`), call `session.getPlugin (uuid).createEditor()` in `createProcessorEditor()` (`:288`), check `editor->isResizable()` in `setEditorBounds` (`:108`), and strip stale `juce::` tokens from `Source/ui/*.h` header blocks.
**Inventory:** Layer 1 API rows `jam_core`, `jam_events`, `jam_graphics`, `jam_gui_basics`, `jam_audio_processors`; Layer 2 Pattern rows 3 and 4; Layer 3 Names row 1; Layer 4 Synthesis rows 1, 3, 4, 5; `DEBT-20261210T105612`.
**Validation:** CONDUCTOR checks zero `juce::`, `JUCE_`, `JuceComponent`, or `ApplicationCommand*` remain in `Source/ui/*` and verifies `offset.x` / `offset.y`.

### Step 5: Cut over `ENDApplication` (`Main.{h,cpp}`) to `jam::ApplicationBase` and `jam::Codec::Base64` (Part A — Step 50)
**Scope:** `end/Source/{Main.h,Main.cpp}`.
**Action:**
1. Replace `#include <JuceHeader.h>`, `#if JUCE_DEBUG`, `#if JUCE_WINDOWS`, `#if JUCE_MAC`, `juce::JUCEApplication`, and `START_JUCE_APPLICATION (ENDApplication)` with `#include <jam.h>`, `#if JAM_DEBUG`, `#if JAM_WINDOWS`, `#if JAM_MAC`, `jam::ApplicationBase`, and `START_JAM_APPLICATION (ENDApplication)`.
2. Update `getApplicationName()`, `getApplicationVersion()`, and `initialise (const jam::String& commandLine)` signatures in `Main.h:17-18,84` and `Main.cpp:231-252` to `jam::String`.
3. Migrate `logger` (`Main.h:38-39`), `settings` (`Main.h:63-64` with `jam::PropertiesFile` and `jam::File {}`), and `serverLock` (`Main.h:72` with `jam::InterProcessLock`) to pure JAM.
4. Replace `juce::Process::setDockIconVisible` and `makeForegroundProcess` (`Main.cpp:53-54,222`) with `jam::Process::setDockIconVisible` and `jam::Process::makeForegroundProcess`.
5. Encode `savedSessions` in `ENDApplication::shutdown()` (`Main.cpp:202`) with `jam::Codec::Base64::appendEncoded` and write `Id::sessions.toStringView()` into `settings`.
6. Validate `jam::Codec::Base64::isValid (encoded)` in `ENDApplication::host()` (`Main.cpp:296-302`) before decoding into `jam::MemoryBlock savedSessions` (`jam_CodecBase64.h:45,74`). Call `jam::Codec::Base64::applyToBytes (encoded, {}, [&savedSessions] (uint8_t byte) { savedSessions.append (&byte, 1); })` before `jam::Properties::readFromData`.
7. Pass `Id::port.toStringView()` and `Id::window.toStringView()` to `settings` (`Main.cpp:307,335,363,389`), call `jam::File::getCurrentExecutableFile()` (`:326`), construct `const jam::File cacheFile` (`:400-402`), and strip stale `juce::` tokens from `Main.h` header blocks.
**Inventory:** Layer 1 API rows `jam_core`, `jam_events`, `jam_data_structures`; Layer 2 Pattern row 6; Layer 3 Names row 5; Layer 4 Synthesis row 1; Table P rows P10, P12, P13; Table T rows T9 and T12.
**Validation:** CONDUCTOR checks zero `juce::`, `JUCE_`, or `JuceHeader.h` remain across all 26 files in `end/Source/`.

### Step 6: Cut over `end/project-info.md` and `end/cast/*` to `jam.cast` and direct JUCE-free `EVE` bundling (Part A — Step 50)
**Scope:** `end/project-info.md`, `end/cast/{spell.md,cmake.cast,source.cast,bimaps.md}`.
**Action:**
1. Change `end/cast/source.cast:2` to `#include <jam.h>` and `end/cast/bimaps.md:64` to `jam::CommandID`.
2. Update `end/project-info.md` `## project info` (`:34`) and `## cmake` (`:49-107`): delete `juceTargetFunction`, `jucePath`, `juceVersion`, `documentExtensions`, `needsCurl`, and `needsWebBrowser`; add `targetType | gui-app`, `fileVersion | 0,0,1,0`, `winIconFile | icon.ico`, `plistFile | ${CMAKE_CURRENT_SOURCE_DIR}/Info.plist`, `resourceFile | ${CMAKE_CURRENT_SOURCE_DIR}/resources.rc`, and `precompiledHeader | jam.h`.
3. Replace `## user module` and `## juce module` (`end/project-info.md:279-336`) with one 4-column topological `## modules` table of 18 JAM modules (`jam_core`, `jam_events`, `jam_data_structures`, `jam_document`, `jam_web`, `jam_style`, `jam_markdown`, `jam_graphics`, `jam_vulkan`, `jam_gui_basics`, `jam_animation`, `jam_debug`, `jam_audio_basics`, `jam_audio_devices`, `jam_audio_processors`, `jam_audio_utils`, `jam_terminal`, `jam_profiler`), deleting `jam_clap` and all 7 `juce_*` rows.
4. Delete all 12 JUCE rows from `## define` (`end/project-info.md:351-387`), add `nominmax` and `jamLeakDetector` (`JAM_LEAK_DETECTOR=$<IF:$<CONFIG:Debug>,1,0>`), and delete the `clap` row from `## include` (`:405`).
5. Add `## shader binary`, `## app binary`, `## bundle icon` (`Source/icons/end-icon.png`), `## property list`, `## document extensions` (`end`), `## document type`, and `## version resource` to `end/project-info.md` (`sandbox/archetype-app/project-info.md:286-345`).
6. Update `end/cast/spell.md` and `end/cast/cmake.cast` to `@jam | ../../jam/cast/jam.cast`, generate `@InfoPlist` and `@VersionResource`, and wire `find_package(Threads REQUIRED)`, `@jam:module`, `@jam:module-link`, `@jam:module-libraries`, `@jam:module-library`, `@jam:gui-app`, `@jam:bundle`, `@jam:framework-header`, and `@jam:binary-data`.
7. Place `end`'s platform plugin archive filter and `CAST_PLUGINS_HASH` property on `Source/plugins/Nexus.cpp` (`end/cast/cmake.cast:370-398`) directly before `:::app-binary:::`.
8. Gate `POST_BUILD` signing and `/Applications` installation inside `if(CMAKE_BUILD_TYPE STREQUAL "Release" AND CAST_SIGN AND NOT CAST_PROFILE)`. `AND NOT CAST_PROFILE` keeps `scout` `.scout` profile builds (`end/cast/cmake.cast:114-116,418,431`) from signing or overwriting `/Applications/END.app`. Replace `$<TARGET_PROPERTY:${PROJECT_NAME},JUCE_ICON_FILE>` in `makensis` (`end/cast/cmake.cast:537`) with `${CAST_BUNDLE_ICON_${PROJECT_NAME}}`.
9. Delete the `CAST_PREBUILT_EVE` guard (`end/cast/cmake.cast:564-570,572`) from `plugin-bundle` so generated `end/pluginBundle.cmake` builds JUCE-free `eve` directly.
**Inventory:** Layer 1 API row `jam/cast`; Layer 2 Pattern rows 1 and 2; Table T row T7; ARCHITECT Ruling 1.
**Validation:** CONDUCTOR runs G3 `saw_read` `find` across `end/{project-info.md,cast,Source}`, `CMakeLists.txt`, and `pluginBundle.cmake`, confirming zero `juce`, `JUCE`, `JuceHeader`, or `jam_clap` hits.

### Step 7: Run `end` G1–G8 conformance & cutover and delete `jam_clap` (Part A — Step 51)
**Scope:** `end` conformance verification, `end/SPEC.md`, `~/Documents/Poems/dev/jam/jam_clap/` (delete folder), `~/Documents/Poems/dev/jam/{modules.md,index.md,cast/spell.md}`.
**Action:**
1. Record the G1 baseline on installed `/Applications/END.app` across all 5 `end/SPEC.md` conformance groups in `### Tests`.
2. Build Debug (`cast cast/spell.md --debug` via `bash_run`, G4) once Stage 8 (`eve` JUCE-free) lands, verifying `pluginBundle.cmake` builds `EVE` and `END` links with zero warnings.
3. Delete `~/Documents/Poems/dev/jam/jam_clap/` and delete all `jam_clap` rows from `jam/modules.md:105-120,8761-8767`, `jam/index.md:87,115`, and `jam/cast/spell.md:220-221,4559-4573`.
4. Update `end/SPEC.md:15,33,247,271` to pure JAM terminology, run `cast ../jam/cast/spell.md`, and verify zero `jam_clap` references remain.
5. Stop at the gated implementation endpoint (`Implementation complete. Waiting for ARCHITECT runtime report.`) for ARCHITECT's daily-terminal runtime check (G5).
6. After ARCHITECT's runtime report, run post-code `@Auditor` across Slices 1–6, run unsigned Release (`cast cast/spell.md --no-sign`, G6), run `@Engineer` Doxygen pass, and on ARCHITECT's word run signed Release (`cast cast/spell.md`, G7–G8) and `/log` Part A.
**Inventory:** Layer 2 Pattern row 2; Grand Scheme Canary Gates G1–G8 (`jam/PLAN-jam-clean-room-juce.md:770-779,1503-1511`).
**Validation:** CONDUCTOR verifies `Builds/Debug/END.app` builds with 0 warnings and 0 leaks, `jam_clap` does not exist, and `/Applications/END.app` stays untouched until G7.

### Step 8: Fix OOM `FrameDisposition` tables, `inFlightFence` synchronization, and `VulkanImage` OOM return in `jam_vulkan` (Part B — Step 52.1)
**Scope:** `~/Documents/Poems/dev/jam/jam_vulkan/context/{jam_VulkanGraphics.h,jam_VulkanGraphics.cpp}`, `~/Documents/Poems/dev/jam/jam_vulkan/resource/jam_VulkanImage.cpp`.
**Action:**
1. Map `vk::Result::eErrorOutOfHostMemory` and `vk::Result::eErrorOutOfDeviceMemory` to `VulkanGraphics::FrameDisposition::skip` in `getDeviceLostTolerantDispositions()` (`jam_VulkanGraphics.cpp:239-240`) and `getSwapchainDispositions()` (`:263-264`), matching `jam_VulkanGraphics.h:815-817,828-830`.
2. Add `bool inFlightFencePending { false };` beside `inFlightFence` (`jam_VulkanGraphics.h:1226`) and declare `bool waitForInFlightFence();` on `VulkanGraphics`.
3. Implement `waitForInFlightFence()` in `jam_VulkanGraphics.cpp` to return `true` when `not inFlightFencePending`, and otherwise call `device.getDevice().waitForFences (*inFlightFence, vk::True, UINT64_MAX)`, clear `inFlightFencePending` on `eSuccess`, and dispatch through `getDeviceLostTolerantDispositions()`.
4. Call `if (not waitForInFlightFence()) return false;` at `VulkanGraphics::beginFrame()` entry after `if (numActiveContexts > 0) return true;` (`jam_VulkanGraphics.cpp:282`, `jam_VulkanGraphics.h:202-204`).
5. In `VulkanGraphics::endFrame()` (`jam_VulkanGraphics.cpp:472-555`), set `inFlightFencePending = true` when `submitResult == vk::Result::eSuccess`, restore `createSyncObjects()` (`inFlightFencePending = false`) if `submitResult != vk::Result::eSuccess` after `resetFences (*inFlightFence)`, and call `waitForInFlightFence()` after `present` (`:547`, `jam_VulkanGraphics.h:212-217`).
6. Handle both `fence == *inFlightFence` error outcomes in `VulkanGraphics::submitAndWait (vk::CommandBuffer, vk::Fence)` (`jam_VulkanGraphics.cpp:995-1009`). Recreate `createSyncObjects()` (`inFlightFencePending = false`) when `queue.submit` fails after `resetFences (fence)`. Keep `inFlightFence` intact and set `inFlightFencePending = true` when `queue.submit` succeeds and `waitForFences` fails.
7. Replace `EXPECT_FALSE;` in `VulkanImage::VulkanImage` (`jam_VulkanImage.cpp:62`) with `#if JAM_DEBUG jam::Logger::write (jam::String { "VulkanImage: image allocation failed: " } + formatVkResult (imageResult)); #endif` so `create2D` returns an invalid `VulkanImage` on VMA OOM (`jam_VulkanImage.h:66`).
**Inventory:** Layer 1 API row `jam_vulkan`; Layer 2 Pattern row 7; Layer 3 Names row 4; Layer 4 Synthesis row 6; Layer 5 Extend / Extract rows 1, 2, 3; ARCHITECT Rulings 2 and 3.
**Validation:** CONDUCTOR checks `MANIFESTO.md` (**B**, **L**, **S**, **E**, **D**), verifies zero unsubmitted unsignaled `inFlightFence` paths exist under OOM, and confirms zero new comments pre-audit.

### Step 9: Guard `reinitialiseDeviceIfLost()` and suppress macOS CPU fallback over active Vulkan surfaces in `VulkanGraphicsEngine` (Part B — Step 52.1)
**Scope:** `~/Documents/Poems/dev/jam/jam_vulkan/engine/jam_VulkanGraphicsEngine.cpp`.
**Action:**
1. Move `GlyphAtlas::getInstance()->setDirty()`, `textureCache.evictUnusedEntries()`, `textureCache.setDirty()`, and `sendSynchronousChangeMessage()` inside `if (device.isLost())` in `VulkanGraphicsEngine::reinitialiseDeviceIfLost()` (`jam_VulkanGraphicsEngine.cpp:158-170`).
2. Track `bool hasVulkanSurface { false };` in `VulkanGraphicsEngine::createContextForHandle()` (`jam_VulkanGraphicsEngine.cpp:357-432`), set `hasVulkanSurface = true;` when `graphics != nullptr` (`:370`), and guard `#if JAM_MAC` at `:428` with `if (result == nullptr and not hasVulkanSurface)`.
3. Build `end` Debug (`cast cast/spell.md --debug`) and verify already-free `jam_vulkan` consumers compile with zero errors and zero warnings.
4. Stop at the gated implementation endpoint for ARCHITECT's live GPU memory-pressure verification under `caroline` `qwen3.5:9b` and `qwen4:35b-quasar` (`jam/PLAN-jam-clean-room-juce.md:1525-1531`).
5. After ARCHITECT's runtime report, run post-code `@Auditor` on Part B Slice 1, run `@Engineer` Doxygen pass, log Part B, open `caroline` `DEBT-20261218T022606`, and delete `end/PLAN-end-juce-free.md` (`jam/PLAN-jam-clean-room-juce.md:56,128`).
**Inventory:** Layer 1 API row `jam_vulkan`; Layer 5 Extend / Extract row 4; ARCHITECT Rulings 2 and 3.
**Validation:** CONDUCTOR verifies `END` builds clean with 0 warnings and 0 leaks, `reinitialiseDeviceIfLost()` dirties caches only on device loss, and skipped frames keep the last presented `CAMetalLayer` drawable.

## BLESSED Alignment

- **B — Bound:** `ENDApplication` owns `ConfigModel`, `ENDModel`, `ENDStyle`, `Nexus`, and `jam::Window` in declaration order (`Main.h:49-78`). `Nexus` destroys `server`, `sessions`, and `graph` in reverse order (`Nexus.h:229-255`). `EditorView` owns `std::unique_ptr<jam::AudioProcessorEditor>` directly (`EditorView.h:205`). `VulkanGraphics` tracks every submitted `inFlightFence` and recreates it only when `queue.submit` fails after `resetFences`.
- **L — Lean:** `end` removes `jam_clap` and all 7 `juce_*` modules. `VulkanGraphics` updates its two existing `FrameDisposition` tables (`jam_VulkanGraphics.cpp:235,258`) with zero new cache-eviction state.
- **E — Explicit:** Callers verify `File::replaceWithText` `jam::Result` returns with `EXPECT (.wasOk())`. `AudioProcessorPlayer` and `AudioDeviceManager` take references (`T4`). `VulkanImage` returns an invalid object on VMA OOM (`jam_VulkanImage.h:66`).
- **S — Single Source of Truth:** `end/cast/cmake.cast` generates `CMakeLists.txt` and `pluginBundle.cmake` from `end/project-info.md` and `jam/cast/jam.cast`. `jam_vulkan` owns all GPU disposition, fence synchronization, and fallback suppression rules.
- **S — Stateless:** `ENDView`, `SessionView`, `TabView`, and `EditorView` hold zero shadow state outside `ENDModel` and `ConfigModel`.
- **E — Encapsulation:** `end/Source/*` makes zero raw Vulkan calls. `jam_audio_processors` encapsulates CLAP, VST2, VST3, and AU hosting behind `AudioPluginFormatManager` and `AudioPluginInstance`.
- **D — Deterministic:** `waitForInFlightFence()` prevents command-buffer and staging-arena reset while GPU work executes under 85% QUASAR load. Skipped frames deterministically keep the last presented swapchain drawable.

## Risks / Open Questions

None. All three Stage 9 decision gates are closed.
1. **Stage 8 (`eve`) dependency in `end/pluginBundle.cmake`:** ARCHITECT locked Option A (`"Direct juce free, eve juce free already planned in parallel"`).
2. **Grand Scheme Open Question 11 (`jam/PLAN-jam-clean-room-juce.md:1831`):** ARCHITECT locked Option A (`"A"` — skip OOM frames and keep the last presented frame without evicting GPU caches).
3. **Grand Scheme Open Question 12 (`jam/PLAN-jam-clean-room-juce.md:1832`):** `MANIFESTO.md` **S** and **E** select Option A (`jam_vulkan` owns all four fixes; `end` serves as the runtime verification harness).
