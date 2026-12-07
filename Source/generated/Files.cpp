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

#include <JuceHeader.h>
#include "Files.h"

namespace files
{
/*_____________________________________________________________________________*/

/**
 * @brief Product asset file names — pane split/join corner-menu icons, the plugin offload stamp, and the plugin file extensions.
 *
 * Each constant is the literal name of an embedded SVG resource, of the offload
 * stamp in the plugins folder, of the settings file, or of a file extension.
 */

    const jam::Identifier splitVerticalNormal       { "split_vertical_normal.svg" };
    const jam::Identifier splitHorizontalNormal     { "split_horizontal_normal.svg" };
    const jam::Identifier joinCellsVerticalNormal   { "join_cells_vertical_normal.svg" };
    const jam::Identifier joinCellsHorizontalNormal { "join_cells_horizontal_normal.svg" };
    const jam::Identifier pluginsStamp              { ".plugins-stamp" };
    const jam::Identifier archiveExtension          { "zip" };
    const jam::Identifier audioUnitExtension        { "component" };
    const jam::Identifier settingsFileName          { "END.settings" };
    const jam::Identifier themeStyleSheet           { "style.css" };

/**______________________________END OF NAMESPACE______________________________*/
}// namespace files
