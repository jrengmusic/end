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

/**
 * @file Identifiers.h
 * @brief Identifier and name-string constants for END's own vocabulary.
 */

#pragma once

namespace Id
{
/*_____________________________________________________________________________*/

/**
 * @brief Identifier vocabulary END consumes beyond jam's own vocabulary.
 *
 * Each entry is a provenance/stamp key or vocabulary word this project's config
 * tree and views read; the value is the on-tree string this project has always
 * used, byte-identical.
 */

extern const jam::Identifier alwaysOnTop;
extern const jam::Identifier alwaysVisible;
extern const jam::Identifier applicationBackground;
extern const jam::Identifier applicationInitialise;
extern const jam::Identifier applicationMembers;
extern const jam::Identifier applicationShutdown;
extern const jam::Identifier applicationWindow;
extern const jam::Identifier backgroundOpacity;
extern const jam::Identifier backgroundResolution;
extern const jam::Identifier button;
extern const jam::Identifier buttonOn;
extern const jam::Identifier configResources;
extern const jam::Identifier configSave;
extern const jam::Identifier configTables;
extern const jam::Identifier enabled;
extern const jam::Identifier filter;
extern const jam::Identifier focusedBackground;
extern const jam::Identifier focusedOutline;
extern const jam::Identifier focusedSession;
extern const jam::Identifier frameRate;
extern const jam::Identifier graphNode;
extern const jam::Identifier graphics;
extern const jam::Identifier graphicsEngine;
extern const jam::Identifier imouse;
extern const jam::Identifier mouse;
extern const jam::Identifier newPane;
extern const jam::Identifier nexusAudioDevice;
extern const jam::Identifier nexusDeviceTypes;
extern const jam::Identifier nexusFormats;
extern const jam::Identifier nexusRegisterEVE;
extern const jam::Identifier orbit;
extern const jam::Identifier outline;
extern const jam::Identifier pane;
extern const jam::Identifier paneEditor;
extern const jam::Identifier panePrompt;
extern const jam::Identifier panes;
extern const jam::Identifier paneStep;
extern const jam::Identifier plugin;
extern const jam::Identifier plugins;
extern const jam::Identifier port;
extern const jam::Identifier postProcessing;
extern const jam::Identifier postProcessingOpacity;
extern const jam::Identifier postProcessingResolution;
extern const jam::Identifier profiler;
extern const jam::Identifier reset;
extern const jam::Identifier server;
extern const jam::Identifier session;
extern const jam::Identifier sessionPlugin;
extern const jam::Identifier sessions;
extern const jam::Identifier shaderFormat;
extern const jam::Identifier state;
extern const jam::Identifier successMessage;
extern const jam::Identifier tab;
extern const jam::Identifier tabBar;
extern const jam::Identifier tabDepth;
extern const jam::Identifier tabHighlight;
extern const jam::Identifier tabPaddingBottom;
extern const jam::Identifier tabPaddingLeft;
extern const jam::Identifier tabPaddingRight;
extern const jam::Identifier tabPaddingTop;
extern const jam::Identifier tabTextPadding;
extern const jam::Identifier textOff;
extern const jam::Identifier textOn;
extern const jam::Identifier theme;
extern const jam::Identifier themeLoad;
extern const jam::Identifier themeSave;
extern const jam::Identifier themes;
extern const jam::Identifier titleBarButtons;
extern const jam::Identifier useGpu;
extern const jam::Identifier zoom;

/**______________________________END OF NAMESPACE______________________________*/
}// namespace Id
