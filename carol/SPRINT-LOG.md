# SPRINT-LOG

---

## Sprint 119: One-Pane Keyboard Focus, Debug Quit Delay, Install Over an Unwritable Bundle, Nested `cast` Console ✅

**Date:** 2026-12-23
**Duration:** one session
**Scope:** regressions that ARCHITECT reported after Sprint 118. The code is in `jam` (Sprint 222) and `cast` (Sprint 22). This entry is the record for `end`.

### Agents Participated
- CONDUCTOR: found each cause by reads, validated each change, resolved the audit findings, wrote the doxygen, corrected `ARCHITECTURE.md`, logged the sprint.
- Engineer: implemented the fixes in `jam`, `cast` and the END install step.
- Auditor (three slices): focus and END install; `cast` nested run; `jam` console, banner and leak detector.
- Instrumentalist (`caroline`): Debug builds, the leak trace test and the doxygen target.

### Files Modified
- `ARCHITECTURE.md:225` — `addChildrenFromProperties` is the name that the code uses.
- `ARCHITECTURE.md:793` — `EditorView::childAdded` is the name that the code uses.
- `cast/cmake.cast` and `CMakeLists.txt` — the install step moves an unwritable bundle aside before it copies the new one. ARCHITECT committed the file in `0c779b8` and `e2d3a49`.
- `CLAUDE.md` — the last sprint line.
- `carol/SPRINT-LOG.md` — this entry. Sprint 114 leaves the log, because the log keeps five entries.

### Alignment Check
- [x] BLESSED principles followed
- [x] NAMES.md adhered
- [x] MANIFESTO.md principles applied
- [ ] ARCHITECT's runtime test of the one-pane focus fix is open.

### Problems Solved
- **A click on the only pane did not give the keyboard focus back.** `jam::Component` recorded the focus while the window did not have it. The next click then found the pane already focused and did nothing. `jam::Component` now records the focus only when the peer has it.
- **A Debug build closed about 10 s after the last pane.** The leak detector symbolicated each open allocation at quit, system allocations included. The quit now takes about 1 s.
- **`ditto: Permission denied` in the install step.** The build account cannot write to the installed bundle. The step now moves that bundle aside and copies the new one, with no `sudo`.
- **Audit.** The focus and install slice gave 4 findings. All 4 are fixed.
- **Checks.** `cast project-info.md --debug` (EVE included) and `ninja doxygen` give no error and no warning, after the audit fixes and after the doxygen.
- **Leak trace.** END Debug reports one known MoltenVK leak. A deliberate leak was reported with its correct call site.

### State for Continuation
- ARCHITECT tests the one-pane focus fix in the running application.
- `PLAN-end-juce-free.md` Part B (Steps 8 to 10) is open.
- The JUCE-free plans of `scout`, `ggwp` and `stamp` wait for ARCHITECT's lock.

### Debts Paid
- None

### Debts Deferred
- `DEBT-20261123T181545` — each daemon instance needs its own settings tree (unchanged).

---
## Sprint 118: END JUCE-Free Cutover (Clean Room Stage 9 Part A) ✅

**Date:** 2026-12-23
**Duration:** multi-session
**Scope:** `PLAN-end-juce-free.md` Part A, Steps 1 to 7 (Steps 50 and 51 of `jam/PLAN-jam-clean-room-juce.md`), then the audit, the clean builds and the doxygen pass.

### Agents Participated
- CONDUCTOR (main session): wrote and executed the PLAN, validated each step, corrected the first builds and runs, resolved the audit findings, wrote the doxygen blocks, updated the documents and the trackers, logged the sprint.
- Engineer: implemented Steps 1 to 6, deleted `jam_clap`, applied the audit fixes.
- ORACLE (adversary session): audited `end` and the touched JAM files. It reported 130 findings (`F1`–`F130`) in 13 slices.
- Instrumentalist (`caroline`): ran the Debug and the unsigned Release builds.
- Housekeeper (`caroline`): ran discovery, git evidence, the doxygen gate and the git operations. Its doxygen template gave usable blocks for two headers only, so CONDUCTOR wrote the other blocks.

### Files Modified (128 paths across `end`, `jam`, `eve`, `cast` and `sandbox`)
**end (56 paths):**
- `Source/Main.{h,cpp}` — `jam::Application`, `jam::PropertiesFile`, `jam::InterProcessLock` and `START_JAM_APPLICATION` replace the JUCE types. `EXPECT` checks each write of the settings and each launch. The constructor of `ENDStyle` does its complete setup.
- `Source/config/Config{Directory,Model,Shader,Theme}.{h,cpp}` — `jam::File`, `jam::Strings` for the error messages, one static `ConfigModel::applyEvents` for the three listeners, `VulkanShaderFormat::findPresetFile` in place of a local copy.
- `Source/end/ENDModel.h`, `Source/plugins/{Nexus,Session}.{h,cpp}` — hosting through the JAM formats `ClapPluginFormat`, `VSTPluginFormat`, `VST3PluginFormat` and `AudioUnitPluginFormat`, one `jam::AudioProcessorGraph`, `CfPtr` module holds, an error message when the audio device does not open.
- `Source/style/ENDStyle.{h,cpp}`, `Source/ui/{ENDView,SessionView,TabView,EditorView}.{h,cpp}` — JAM components, commands and menus. `map::CommandId` is the one identity of the area options.
- `Source/config/theme/gfx/style.css` — one copy of 17 `--MermaidDiagram--*FontId` properties is deleted.
- `project-info.md`, `cast/{spell.md,cmake.cast,source.cast,bimaps.md,files.md,identifiers.md}` — the `gui-app` template blocks of `jam/cast/jam.cast` replace the JUCE blocks and the hand-written copies.
- `CMakeLists.txt`, `pluginBundle.cmake`, `Info.plist`, `resources.rc`, `Source/generated/*` — generated.
- `ARCHITECTURE.md`, `SPEC.md`, `CLAUDE.md`, `README.md`, `SHADERS.md`, `comparison.md`, `DEBT.md`, `PLAN-end-juce-free.md` — the text follows the code.
- `PLAN-one-lane-native-state.md`, `PLAN-style-driven-theme.md`, `PLAN-terminal-prompt-resize-and-order.md` — deleted, completed or superseded.

**jam (70 paths, then `DEBT.md`):**
- `jam_clap/` — the folder is deleted (Step 51), with its rows in `modules.md`, `index.md` and `cast/spell.md`.
- `jam_graphics/contexts/jam_GraphicsContext.h` and its four implementations (CPU, Vulkan, PDF, terminal) — `drawGlyphs` takes a `const Typeface::Entry&`. `drawAttributedText` and `drawFittedText` return `bool`.
- `jam_graphics/fonts/jam_{Font,Typeface}.{h,cpp}` — the table marks the faces that a hosted plugin supplies.
- `jam_audio_processors/processors/jam_AudioProcessorGraph.{h,cpp}` — each render sequence owns its work buffers.
- `jam_audio_processors/format/jam_PluginWindow.{h,cpp}`, `native/jam_PluginWindow.mm`, `native/jam_PluginWindow_windows.cpp` (new) — one native container for the view of each format.
- `jam_audio_processors/format_types/`, `scanning/jam_KnownPluginList.cpp`, `utilities/jam_AudioProcessorParameter.{h,cpp}` — VST2, VST3, AU and CLAP hosting corrections. A rescan replaces the old types of a file.
- `jam_core/native/jam_CfPtr_mac.h` (new) — `CfPtr` and `createUrl`, used by `jam_core`, `jam_audio_processors` and `end`.
- `jam_markdown/document/jam_ConfigValidator.cpp:497` — the validator rejects a single quote in a css cell.
- `jam_plugin_client/`, `jam_gui_basics/`, `jam_dsp/`, `jam_vulkan/`, `jam_events/`, `cast/{code,jam}.cast` — audit fixes and doxygen.
- `TODO-jam-clean-room-juce.md`, `CLAUDE.md`, `modules.md`, `index.md` — trackers and module tables.

**Other repositories:**
- `eve/CMakeLists.txt` — generated.
- `cast/test/bundle/cast/spell.md`, `sandbox/archetype-app/cast/spell.md` — two rows are deleted, as in `end/cast/spell.md`.

### Alignment Check
- [x] BLESSED principles followed
- [x] NAMES.md adhered
- [x] MANIFESTO.md principles applied
- [ ] The Windows sources were read, not compiled. ARCHITECT's runtime report covers the code before the audit fixes.

### Problems Solved
- **`END` has no JUCE.** `Source/`, `cast/` and the manifests have zero `juce::`, `JUCE_` and `JuceHeader`.
- **Crash at start in `jam::Document::Attributes::add`.** The `.appearance` rule of `style.css` declared 17 properties two times.
- **Assertion in `jam_SharedResources.h:156`.** `EVE` gave an index of its own typeface table to the table of `END`. The context now receives the entry and registers it in its own table.
- **Audit.** 129 findings are resolved. `F99` is rejected: ARCHITECT's disk theme `~/.config/end/themes/gfx/theme.md` (`:281`, `:933`) uses the rows that the finding deletes, and `ConfigValidator` then rejects the whole document. Two violations outside the findings are also resolved: a repeated return in `jam_AudioUnitPluginFormat.mm`, and a stale parameter name in the documentation of three contexts.
- **Builds.** `cast cast/spell.md --debug` and `cast cast/spell.md --no-sign` gave 0 errors and 0 warnings after the audit fixes.
- **Doxygen.** `ninja -C Builds/Debug doxygen` passes for `jam` and `end`.

### State for Continuation
- ARCHITECT runs the audited build. The runtime report "ran, no issue so far" is about the code before the audit fixes.
- The signed Release waits for `eve` Step 46 (`PLAN-end-juce-free.md:361`). The installed `/Applications/END.app` is the JUCE build 0.0.1.
- Part B (`PLAN-end-juce-free.md`, Steps 8 to 10; `jam/TODO-jam-clean-room-juce.md:211-212`) is the next sprint: `jam_vulkan` under GPU memory pressure.
- Windows build: check `jam_PluginWindow_windows.cpp`, `jam_Menu_windows.cpp`, `resources.rc` and `jam_vulkan/lib/build.bat`.
- ARCHITECT decided three document facts. The JUCE sentence of `README.md`: *"no"*, deleted. The subject of `comparison.md`: *"eve"*, the document describes `EVE`, and a note marks the features that `END` supplies as its host. The Linux claim at `README.md:109` and `SPEC.md:540`: *"stay"*.
- `sandbox` has no remote and holds other uncommitted work, so its one changed file is not committed.

### Debts Paid
- `DEBT-20261210T105612` (`jam` ledger) — `end` was the last consumer. JAM owns the menu items, the command manager and the command target, and `MatrixComponent::focusPane` takes a command id again. The JUCE conversions that remain in `jam_gui_basics` compile only with `juce_gui_basics`; Step 71 deletes them.

### Debts Deferred
- `DEBT-20261123T181545` — each daemon instance needs its own settings tree (unchanged).

---
## Sprint 117: Clean-Room Colour, 32-bit Truecolor, Unified Format Metadata, Cast TUI & JUCE Decoupling ✅

**Date:** 2026-12-14
**Duration:** multi-session

### Agents Participated
- CONDUCTOR (main session): planned and executed `PLAN-jam-colour-truecolor.md` and `PLAN-unified-format-metadata.md`, migrated `cast` onto `jam::Model`/`jam::Properties`/`jam::Parameters` and `jam::` runtime primitives, fixed `TextEditor` auto-scroll and alternate-screen full-width `winsize`, hardened `jam::debug::LeakDetector`, validated the adversary report, restored `--Markdown--codeFontId: var(--mono);` in `eve` and `end`, verified post-audit builds (`cast` and `end` + `eve`), and logged the sprint.
- Engineer: implemented clean-room `jam::Colour`, `AttributedString` 32-bit colour table, unified format metadata, `cast` TUI/JAM migrations, `EXPECT_MESSAGE_THREAD`, `LeakDetector` filtering, `Toolchain` `CAST_COLS`/`\x1b[G`, and post-audit compile/link repairs.
- AUDITOR (adversary session): audited `jam`, `cast`, `eve`, and `end`; reported 289 findings (`F1`–`F289`).
- CONDUCTOR (adversary session): applied audit fixes across `jam`, `cast`, `eve`, and `end`.
- Instrumentalist: executed pre-audit and post-audit verification builds (`cast spell --debug` in `cast` and `end` + `eve`) and read-only git evidence.

### Files Modified (156 paths across `jam`, `cast`, `eve`, and `end`)
- `/Users/jreng/Documents/Poems/dev/jam` — `jam_graphics/colour/jam_Colour.{h,cpp}` (new clean-room `jam::Colour`), `jam_graphics/colours/jam_Colours.{h,cpp}` (OKLab removed, `jam::Colour` migrated), `jam_graphics/text/jam_ShapedText.{h,cpp}`, `jam_graphics/fonts/jam_Typeface.h` (`EXPECT_MESSAGE_THREAD`), `jam_core/text/jam_AttributedString.{h,cpp}` (per-string 32-bit colour table), `jam_core/debug/jam_LeakDetector.{h,cpp}` and `native/jam_StackTrace_{posix,windows}.cpp` (`JamLeakScopedUntracked`, always-on trace to `/tmp/jam-leaks.log`, OS dylib filtering), `jam_core/text/jam_Identifier.cpp`, `jam_core/utilities/jam_Utilities.{h,cpp}` (top-level `jam::` aliases), `jam_events/messages/jam_MessageManager.{h,cpp}` (`EXPECT_MESSAGE_THREAD`), `jam_gui/commands/jam_CommandManager.{h,cpp}` (detached from `juce::ApplicationCommandManager`), `jam_gui/widgets/jam_TextEditor.{h,cpp}` (auto-scroll, `page` minimum height, alternate-screen full-width `winsize`, `jam::UndoManager`/`jam::ThreadPool`), `jam_finder/finder/jam_FinderComponent.cpp` (default `fuzzy` mode), `jam_markdown/document/jam_Markdown{Document,Writer}.cpp`, `jam_terminal/` (`jam_AnsiDocument`, `jam_TerminalEncoder`, `jam_TerminalGraphicsContext`, `jam_TerminalProcessor`, `jam_StyleTerminal`), `jam_tui/`, `jam_vulkan/`, `jam_animation/`, `jam_clap/`, `jam_document/`, `cast/`, `generated/`.
- `/Users/jreng/Documents/Poems/dev/cast` — `Source/Cast{Application,AppProcessor,Model,Style,View}.{h,cpp}`, `Source/{Model,Processor,Validator,Toolchain,AliasWriter,Jobs,main}.{h,cpp}`, `help/HelpFrames.cpp`, `cast/{.cast-format,identifiers.md,text.md}`, `Source/generated/`, `SPEC.md`, `project-info.md`, `CMakeLists.txt`.
- `/Users/jreng/Documents/Poems/dev/eve` — `Source/EVEView.cpp` (`Id::page` link-hint collision moved to `lists`, markdown `page` height), `Source/layout/style.css` (Display Serif markdown fonts, `--Markdown--codeFontId: var(--mono);`, Mermaid `@font-face` cleanup), `Source/fonts/DisplaySerif*.ttf` and `DisplaySerifMono*.ttf`, `project-info.md`, `CMakeLists.txt`.
- `/Users/jreng/Documents/Poems/dev/end` — `Source/config/theme/gfx/style.css` (Display Serif markdown fonts, `--Markdown--codeFontId: var(--mono);`, Mermaid `@font-face` cleanup), `Source/fonts/DisplaySerif*.ttf` and `DisplaySerifMono*.ttf`, `project-info.md`, `CMakeLists.txt`, `carol/SPRINT-LOG.md`.

### Alignment Check
- [x] BLESSED principles followed
- [x] NAMES.md adhered
- [x] MANIFESTO.md principles applied

### Problems Solved
- Implemented clean-room `jam::Colour` in `jam_graphics/colour/` and 32-bit truecolor via `AttributedString` per-string colour table across `ShapedText`, `TerminalEncoder`, `TerminalGraphicsContext`, and `AnsiDocument`; removed OKLab LUT.
- Folded `RFC-unified-format-metadata.md` across `jam_markdown` and `cast`, including duplicate-key validation in `Validator::isFrontmatterFormat`.
- Added `TextEditor` `page` minimum viewport height, resolved `EVEView` `Id::page` collision by moving link-hint pagination onto `lists`, bundled `DisplaySerif*.ttf` and `DisplaySerifMono*.ttf` in `eve` and `end`, and preserved `--Markdown--codeFontId: var(--mono);` as default.
- Migrated `cast` onto `jam::Model`/`jam::Properties`/`jam::Parameters` and replaced `juce::ApplicationCommandManager`, `juce::Timer`, `juce::ThreadPool`, `juce::UndoManager`, and `JUCE_ASSERT_MESSAGE_THREAD` (`EXPECT_MESSAGE_THREAD`) across `jam` and `cast`.
- Fixed `TextEditor` auto-scroll, alternate-screen full-width `winsize`, `FinderComponent` default `fuzzy` mode, and `cast` child-chain `CAST_COLS` + `\x1b[G` in-place line updates.
- Hardened `jam::debug::LeakDetector` with `JamLeakScopedUntracked`, always-on `/tmp/jam-leaks.log` tracing, and macOS system-dylib filtering; verified 0 leaks in `cast` and `cast_HelpFrames`.
- Completed post-audit verification builds (`cast spell --debug` in `cast` and `end` + `eve`) with 0 errors, 0 warnings, 0 assertions, and 0 leaks.

### State for Continuation
- None — sprint fully closed, nothing open.

### Debts Paid
- None

### Debts Deferred
- None

---

## Sprint 116: Unified Value, Property, Properties, Model, and Component Seams ✅

**Date:** 2026-12-13
**Duration:** multi-session

### Agents Participated
- CONDUCTOR (main session): executed `PLAN-jam-model-properties.md` across `jam`, `eve`, and `end`; consolidated `jam_Utilities.h`; split `jam::SerialContext` and `jam::AsyncUpdater`; extracted `jam::SharedObject<ObjectType>`; fixed EVE/END cursor focus sync and Vulkan Doxygen warnings; logged the sprint.
- Engineer: implemented Steps 1–10, `jam_Utilities.h`, `SerialContext`/`AsyncUpdater`, `SharedObject`, `Properties::getOrCreate`, and `TextEditor`/`EVEView` focus fixes.
- AUDITOR (adversary session): audited `jam`, `eve`, and `end`; reported 396 findings (`F1`–`F396`).
- CONDUCTOR (adversary session): validated all findings via Design by Contract Filter; resolved 361 findings, rejected 34, resolved 12 additional DCF fixes (`C1`–`C12`), ran verification builds for `eve` and `end`, and completed the Doxygen pass with 0 warnings.

### Files Modified (468 paths across `jam`, `eve`, `end`, and `caroline`)
- `/Users/jreng/Documents/Poems/dev/jam` — `jam_core` (`jam_Utilities.h`, `jam_PropertyValue.h`, `jam_SharedObject.h`, `jam_SerialContext.{h,cpp}`, `jam_Listener.h`, `jam_Document.{h,cpp}`, `jam_ThreadPool.{h,cpp}`), `jam_events` (`jam_AsyncUpdater.{h,cpp}`, `jam_ApplicationBase.{h,cpp}`, `jam_FileWatcher.{h,cpp}`, `jam_MessageManager.{h,cpp}`, `jam_Timer.{h,cpp}`), `jam_data_structures` (`jam_Value.{h,cpp}`, `jam_Property.h`, `jam_Properties.{h,cpp}`, `jam_PropertyConvert.{h,cpp}`, `jam_Parameters.{h,cpp}`, `jam_Model.{h,cpp}`, `jam_PropertiesSynchroniser.{h,cpp}`, `jam_PropertiesConnection.{h,cpp}`, `jam_PropertiesServer.{h,cpp}`), `jam_gui` (`jam_Component.{h,cpp}`, `jam_Registry.{h,cpp}`, `jam_TextEditor.{h,cpp}`, `jam_TextEditorStatusBar.{h,cpp}`, layout, widgets, buttons, windows, style, view), `jam_plugin_bootstrap`, `jam_audio_processors`, `jam_finder`, `jam_debug`, `jam_profiler`, `jam_markdown` (`jam_ModelLayout.{h,cpp}`), `jam_markdown_graphics`, `jam_terminal`, `jam_tui`, `jam_graphics`, `jam_vulkan`, `jam_web`, `jam_dsp`, `jam_mermaid_diagram`, `jam_opentype`, `jam_pdf`, `jam_subprocess`, `jam_model_context_protocol`, `cast/`, `user-modules-info.md`, `user-modules-index.md`.
- `/Users/jreng/Documents/Poems/dev/eve` — `Source/EVEProcessor.{h,cpp}`, `Source/EVEStandaloneApp.{h,cpp}`, `Source/EVETerminalProcessor.{h,cpp}`, `Source/EVEView.{h,cpp}`, `Source/TerminalMemoryTTY.{h,cpp}`.
- `/Users/jreng/Documents/Poems/dev/end` — `.project`, `Source/Main.{h,cpp}`, `Source/config/Config{Directory,Model,Shader,Theme}.{h,cpp}`, `Source/end/ENDModel.cpp`, `Source/plugins/{Nexus,Session}.{h,cpp}`, `Source/style/ENDStyle.{h,cpp}`, `Source/ui/{ENDView,EditorView,SessionView,TabView}.{h,cpp}`.
- `/Users/jreng/Documents/Poems/dev/caroline` — `Source/Toolchain.cpp:306` (`ModelContextClient::open` caller updated for `jam::File`).

### Alignment Check
- [x] BLESSED principles followed
- [x] NAMES.md adhered
- [x] MANIFESTO.md principles applied

### Problems Solved
- Unified observable data and UI binding into `Value`, `Property`, `Properties`, `Parameters`, and `Model`; purged legacy template `jam_Properties.h`, `ParameterBase`, `ParameterText`, `jam_Traits.h`, and `jam_WidgetBindings.cpp`.
- Consolidated `jam_Math.h` and single-helper utility headers into `jam_Utilities.h` (`jam::Utilities` plus `jam::*` aliases) and renamed `to_underlying` to `toUnderlying`.
- Separated off-thread `jam::SerialContext` (`jam_core`) from message-thread `jam::AsyncUpdater` (`jam_events`) across all modules.
- Extracted `jam::SharedObject<ObjectType>` in `jam_core/memory/jam_SharedObject.h` as the SSOT pooled RAII handle backing `jam::Value` and `jam::Properties`, with out-of-line default constructors.
- Added `jam::Properties::getOrCreate` overloads, restored `TextEditor` state handover without aliasing, and fixed macOS `Cmd+Q` parity.
- Synced EVE cursor visibility with keyboard and pane focus (`TextEditor::focusGained`/`focusLost` repaints and `EVEView` `root.giveAwayKeyboardFocus()` on `Id::focus == false`).
- Resolved 361 validated adversary audit findings and 12 additional DCF fixes (`C1`–`C12`), removed all ephemeral `ODE` logs, and fixed Doxygen warnings in `jam_VulkanGraphics.h:122` and `jam_VulkanGraphicsEngine.h:443`.

### State for Continuation
- `eve` (`ninja -C Builds/Debug`) and `end` (`ninja -C Builds/Debug`) built cleanly with 0 errors and 0 warnings before the final `TextEditor`/`EVEView` focus and Vulkan Doxygen edits; verify runtime focus behavior after rebuild.
- `F396` (`/Users/jreng/Documents/Poems/dev/whatdbg/Source/Processor.h:319`) was outside `Audit Scope` and remains open in `whatdbg`.

### Debts Paid
- None

### Debts Deferred
- None

---
## Sprint 115: Migrate END State, Config, Session, and Views to `jam::Model` ✅

**Date:** 2026-12-11
**Duration:** one session

### Agents Participated
- CONDUCTOR: verified zero `juce::ValueTree` / `juce::UndoManager` / `juce::Value` leftovers in `Source/`, diagnosed SDK `26.2` vs `27.2` LTO linker warnings to stale `../eve/Builds/Release` objects built by `pluginBundle.cmake`, verified `jam_data_structures` compilation in `Builds/Release`, and logged the sprint.

### Files Modified (22 total — commit `321490c`)
- `Source/Main.{h,cpp}`, `Source/config/Config{Directory,Model,Shader,Theme}.{h,cpp}` — migrated configuration, directory, shader, and theme state from `juce::ValueTree` to `jam::Model`.
- `Source/plugins/{Nexus,Session}.{h,cpp}` — migrated plugin host and session tree management to `jam::Model` and `jam::UndoManager`.
- `Source/style/ENDStyle.{h,cpp}`, `Source/ui/{ENDView,EditorView,SessionView,TabView}.{h,cpp}` — updated model listeners and UI bindings to `jam::Model`.

### Alignment Check
- [x] BLESSED principles followed
- [x] NAMES.md adhered
- [x] MANIFESTO.md principles applied

### Problems Solved
- Completed END cutover from `juce::ValueTree` to clean-room `jam::Model` with zero JUCE ValueTree remnants.
- Isolated SDK `26.2` vs `27.2` LTO warnings during `cast spell` to stale `../eve/Builds/Release` artifacts.

### State for Continuation
- Clean `../eve/Builds` alongside `Builds` if rebuilding Release after an SDK bump to keep `pluginBundle.cmake` objects on matching SDK `27.2`.

### Debts Paid
- None

### Debts Deferred
- None

---
