/*******************************************************************************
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
********************************************************************************/

#pragma once

namespace files
{
/*_____________________________________________________________________________*/

/**
 * @brief Product asset file names — pane split/join corner-menu icons, the plugin offload stamp, and the plugin file extensions.
 *
 * Each constant is the literal name of an embedded SVG resource, of the offload
 * stamp in the plugins folder, of the settings file, or of a file extension.
 */

    extern const jam::Identifier splitVerticalNormal;      ///< Split-vertical corner-menu icon.
    extern const jam::Identifier splitHorizontalNormal;    ///< Split-horizontal corner-menu icon.
    extern const jam::Identifier joinCellsVerticalNormal;  ///< Join-cells-vertical corner-menu icon.
    extern const jam::Identifier joinCellsHorizontalNormal;///< Join-cells-horizontal corner-menu icon.
    extern const jam::Identifier pluginsStamp;             ///< Hash stamp of the plugin archives last offloaded.
    extern const jam::Identifier archiveExtension;         ///< Extension of the plugin archives in the binary data.
    extern const jam::Identifier audioUnitExtension;       ///< Extension of an Audio Unit bundle.
    extern const jam::Identifier settingsFileName;         ///< Window state file of END in the config directory.
    extern const jam::Identifier themeStyleSheet;          ///< Shipped theme stylesheet resource name.

/**______________________________END OF NAMESPACE______________________________*/
}// namespace files
