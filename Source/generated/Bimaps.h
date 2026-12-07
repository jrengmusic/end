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

namespace map
{
/*_____________________________________________________________________________*/

/**
 * @brief Config-file section registry.
 *
 * Resolves each key to its own Identifier stem naming an on-disk config
 * section file; consumer-side helpers derive the full filename and directory
 * path. The default row is display.
 */
struct FileConfig : public jam::Bimap<int>
{
    FileConfig() : jam::Bimap<int> { {
            { display, jam::String { "display" } },
            { keys,    jam::String { "keys" } },
    } } {}

    enum value : int
    {
        display = 0,
        keys    = 1,
    };

    static FileConfig* getInstance() noexcept
    {
        return jam::SharedInstance<FileConfig>::getInstance();
    }
};

//==============================================================================

/**
 * @brief Theme-file registry.
 *
 * Resolves each key to its own Identifier stem naming an on-disk theme file;
 * consumer-side helpers derive the full filename and directory path. The
 * default row is theme.
 */
struct FileThemes : public jam::Bimap<int>
{
    FileThemes() : jam::Bimap<int> { {
            { theme, jam::String { "theme" } },
    } } {}

    enum value : int
    {
        theme = 0,
    };

    static FileThemes* getInstance() noexcept
    {
        return jam::SharedInstance<FileThemes>::getInstance();
    }
};

//==============================================================================

/**
 * @brief Theme SVG graphics-asset registry.
 *
 * Resolves each key to its own Identifier stem naming an on-disk SVG file;
 * consumer-side helpers derive the full filename. The default row is tabBar.
 */
struct FileFlex : public jam::Bimap<int>
{
    FileFlex() : jam::Bimap<int> { {
            { tabBar,            jam::String { "tabBar" } },
            { tabHighlight,      jam::String { "tabHighlight" } },
            { tabButtonNormalOn, jam::String { "normalOn" } },
            { resizerBar,        jam::String { "resizerBar" } },
            { scrollbar,         jam::String { "scrollbar" } },
    } } {}

    enum value : int
    {
        tabBar            = 0,
        tabHighlight      = 1,
        tabButtonNormalOn = 2,
        resizerBar        = 3,
        scrollbar         = 4,
    };

    static FileFlex* getInstance() noexcept
    {
        return jam::SharedInstance<FileFlex>::getInstance();
    }
};

/**______________________________END OF NAMESPACE______________________________*/
}// namespace map

//==============================================================================

namespace map
{
/*_____________________________________________________________________________*/

/**
 * @brief END command-id to command-name map.
 *
 * Maps each command-id ordinal to the command name a config `keys` row uses.
 * The key is the juce::CommandID; the value is the row key.
 */
struct CommandId : public jam::Bimap<int, jam::Identifier>
{
    CommandId() : jam::Bimap<int, jam::Identifier> { {
            { quit,              jam::Identifier { "quit" } },
            { closePane,         jam::Identifier { "closePane" } },
            { closeTerminal,     jam::Identifier { "closeTerminal" } },
            { closeTerminalPane, jam::Identifier { "closeTerminalPane" } },
            { loadPlugin,        jam::Identifier { "loadPlugin" } },
            { reload,            jam::Identifier { "reload" } },
            { reducePaneWidth,   jam::Identifier { "reducePaneWidth" } },
            { reducePaneHeight,  jam::Identifier { "reducePaneHeight" } },
            { expandPaneWidth,   jam::Identifier { "expandPaneWidth" } },
            { expandPaneHeight,  jam::Identifier { "expandPaneHeight" } },
            { newTab,            jam::Identifier { "newTab" } },
            { prevTab,           jam::Identifier { "prevTab" } },
            { nextTab,           jam::Identifier { "nextTab" } },
            { splitVertical,     jam::Identifier { "splitVertical" } },
            { splitHorizontal,   jam::Identifier { "splitHorizontal" } },
            { joinLeft,          jam::Identifier { "joinLeft" } },
            { joinDown,          jam::Identifier { "joinDown" } },
            { joinUp,            jam::Identifier { "joinUp" } },
            { joinRight,         jam::Identifier { "joinRight" } },
            { swapLeft,          jam::Identifier { "swapLeft" } },
            { swapDown,          jam::Identifier { "swapDown" } },
            { swapUp,            jam::Identifier { "swapUp" } },
            { swapRight,         jam::Identifier { "swapRight" } },
            { normal,            jam::Identifier { "normal" } },
            { prefix,            jam::Identifier { "prefix" } },
            { open,              jam::Identifier { "open" } },
    } } {}

    enum value : int
    {
        quit              = 0x4700001,
        closePane         = 0x4700002,
        closeTerminal     = 0x4700023,
        closeTerminalPane = 0x4700024,
        loadPlugin        = 0x4700025,
        reload            = 0x4700003,
        reducePaneWidth   = 0x4700008,
        reducePaneHeight  = 0x4700009,
        expandPaneWidth   = 0x470000a,
        expandPaneHeight  = 0x470000b,
        newTab            = 0x470000c,
        prevTab           = 0x470000d,
        nextTab           = 0x470000e,
        splitVertical     = 0x4700010,
        splitHorizontal   = 0x4700011,
        joinLeft          = 0x4700016,
        joinDown          = 0x4700017,
        joinUp            = 0x4700018,
        joinRight         = 0x4700019,
        swapLeft          = 0x470001a,
        swapDown          = 0x470001b,
        swapUp            = 0x470001c,
        swapRight         = 0x470001d,
        normal            = 0x470001f,
        prefix            = 0x4700020,
        open              = 0x4700021,
    };

    static CommandId* getInstance() noexcept
    {
        return jam::SharedInstance<CommandId>::getInstance();
    }
};

/**______________________________END OF NAMESPACE______________________________*/
}// namespace map
