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

string(JOIN "-" CAST_PLUGIN_LANE vst ${CAST_LANE})

if(CAST_LANE STREQUAL "debug")
    set(CAST_PREBUILT_EVE "${CMAKE_CURRENT_LIST_DIR}/../eve/Builds/Debug/EVE_artefacts/Debug/VST/EVE.vst")
else()
    set(CAST_PREBUILT_EVE "${CMAKE_CURRENT_LIST_DIR}/../eve/Builds/Release/EVE_artefacts/Release/VST/EVE.vst")
endif()

if(NOT EXISTS "${CAST_PREBUILT_EVE}")
    execute_process(COMMAND cast "${CMAKE_CURRENT_LIST_DIR}/../eve/cast/spell.md" "--${CAST_PLUGIN_LANE}" ENCODING UTF-8 COMMAND_ERROR_IS_FATAL ANY)
endif()
