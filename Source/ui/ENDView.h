/**
 * @file ENDView.h
 * @brief Application's root view: owns the sessions, registers the commands, and wires
 *        the config-driven graphics, window and mouse events. Hosts the message overlay and the Vulkan background.
 */
#pragma once
#include <jam.h>
#include "ui/SessionView.h"
#include "config/ConfigModel.h"
#include "style/ENDStyle.h"
#include "generated/Generated.h"
#include "plugins/Nexus.h"

/**
 * @class ENDView
 * @brief Root content component. It owns every SessionView, registers the commands in the `commands` map,
 *        and dispatches the changes of the model and the config to the graphics and mouse events.
 */
class ENDView
    : public jam::Component
    , public jam::Properties::Listener
    , public jam::KeyListener
    , public jam::CommandTarget
{
public:
    using jam::Component::getUUID;
    using jam::Component::findByUUID;
    /**
     * @brief Binds the view to the window row, registers the commands and the events, adds the background, sets the size from
     *        the display config, and listens to the config and the model.
     *
     * The constructor queues an asynchronous call. The call sets the mouse configuration, adds the session views, and sets the key presses of the `keys` config.
     * It creates the first session when none exists, and invokes the new tab command when no tab is active. It takes no keyboard focus.
     */
    ENDView();

    /** @brief Stops listening to the model and the config, and clears the first command target of the command manager. */
    ~ENDView() override;

    /** @brief Lays out the background, the message overlay, and the active session view.
     *
     *  When a peer exists, adds messageOverlay to the desktop as a sibling peer of the native handle and bounds it to the view area.
     */
    void resized() override;

    using jam::Component::keyPressed;

    /**
     * @brief Passes a key press to the command manager, which matches it against its key sheet.
     * @param key                  Key press.
     * @param originatingComponent Unused.
     * @return True when the command manager used the key press.
     */
    bool keyPressed (const jam::KeyPress& key, jam::Component* originatingComponent) override;

    /**
     * @brief Dispatches a changed property or tree type through the events map.
     *
     * When the changed tree is a row of the keys config, the command manager sets its key presses again.
     *
     * @param tree     The tree whose property changed.
     * @param property The identifier of the changed property.
     */
    void propertyChanged (jam::Properties& tree, const jam::Identifier& property) override;

    /**
     * @brief Returns the active tab view as the next command target of the view.
     * @return The active tab view, or nullptr when no tab is active.
     */
    jam::CommandTarget* getNextCommandTarget() override;

    /**
     * @brief Returns the id of every command that a key of the config can invoke on the view.
     *
     * The ids are the commands of the `map::CommandId` map, and the jam::TextEditor commands that `commands` holds. jam owns the ids of the
     * mode commands, so a key row has the same name in END and in a plugin that uses the editor.
     * @return The command ids.
     */
    jam::Array<jam::CommandID> getAllCommands() const override;

    /**
     * @brief Describes a command by the name of its `map::CommandId` entry, or of its `map::TextEditorCommandId` entry when the first map has none.
     *
     * jam::CommandManager::setInfo() writes the name into the info.
     *
     * @param commandID  Command to describe.
     * @return The info of the command.
     */
    jam::CommandInfo getCommandInfo (jam::CommandID commandID) const override;

    /**
     * @brief Runs the callback that `commands` holds for the command id of the invocation.
     * @param info  Invocation that carries the command id.
     * @return True when `commands` holds the command id, and its callback has run.
     */
    bool perform (const InvocationInfo& info) override;

    /**
     * @brief Sets the shader of the background, with the opacity, the resolution and the frame rate of the graphics config.
     * @param shader  Shader that the background draws.
     */
    void setBackground (std::unique_ptr<jam::VulkanShader> shader);

private:
    /** @brief Holds a `map::CommandId` instance, constructed in place. */
    jam::SharedInstance<map::CommandId> commandId { std::in_place };
    /** @brief Holds a `map::TextEditorCommandId` instance, which gives the ids and the names of the mode commands. */
    jam::SharedInstance<map::TextEditorCommandId> textEditorCommandId { std::in_place };
    /** @brief Command manager of the view. It holds the key presses and the key sheet from the keys config. */
    jam::SharedInstance<jam::CommandManager> commandManager { std::in_place };

    /** @brief Holds a `map::MouseButton` instance, constructed in place. */
    jam::SharedInstance<map::MouseButton> mouseButton { std::in_place };
    /** @brief Holds a `map::EditorMode` instance, constructed in place. */
    jam::SharedInstance<map::EditorMode> editorMode { std::in_place };

    /** @brief Model that holds the window row, the sessions, and the overlay. */
    ENDModel& model { *ENDModel::getInstance() };
    /** @brief Application root, which owns the sessions and the plugin graph. */
    Nexus& nexus { *Nexus::getInstance() };
    /** @brief Config of the application. */
    ConfigModel& config { *ConfigModel::getInstance() };

    /**
     * @brief Registers each family of commands into `commands`: application, tab, mode, split, load plugin, close, join, swap and resize.
     *
     * The profiler family is registered too when JAM_USING_PROFILER is set.
     */
    void registerActions();

    /** @brief Registers map::CommandId::quit, which asks the application to quit, and map::CommandId::reload, which reloads the config from its path. */
    void registerApplicationActions();

    /**
     * @brief Registers newTab, nextTab and prevTab.
     *
     * newTab adds a tab row to the focused session, then adds a pane without an edge through addPane(). The EditorView of the
     * new pane takes the cwd of the sessions row, and TabView::addPane() loads its plugin.
     * nextTab and prevTab move between the tabs of the focused session.
     */
    void registerTabActions();

    /**
     * @brief Registers splitHorizontal and splitVertical. Each adds a pane to the active tab at its edge.
     *
     * splitHorizontal uses the bottom edge, and splitVertical uses the right edge. Each command passes its edge to addPane().
     * TabView::addPane() then splits the focused pane at the edge, and runs TabView::loadPlugin().
     */
    void registerSplitActions();

    /**
     * @brief Registers loadPlugin. The command calls TabView::loadPlugin() on the active tab.
     */
    void registerLoadPluginActions();

    /**
     * @brief Registers closeTerminal, closePane and closeTerminalPane. Each invokes the command on the focused pane of the active tab.
     *
     * The pane lists these commands in EditorView::getAllCommands(), and EditorView::perform() runs them.
     */
    void registerCloseActions();

    /**
     * @brief Registers one join command per join direction of TabView::getJoinCommands().
     *
     * A join calls TabView::join() on the active tab with the direction.
     */
    void registerJoinActions();

    /** @brief Registers swapLeft, swapDown, swapUp and swapRight, which swap the focused pane with its neighbour in that direction, when one exists. */
    void registerSwapActions();

    /**
     * @brief Registers reducePaneWidth, reducePaneHeight, expandPaneWidth and expandPaneHeight.
     *
     * Each resizes the focused pane along the width or the height, by the paneStep of the display config.
     */
    void registerResizeActions();

    /**
     * @brief Registers normal, open, visualCharacter, visualLine and visualBlock. Each acts on the focused pane of the active tab.
     *
     * END owns the prefix layer, and a hosted plugin removes that layer from its own keys. Thus END needs a command for each mode key of the layer.
     * normal and open pass a map::EditorMode value to EditorView::setMode(). The visual commands pass a map::VisualMode value to
     * EditorView::setVisualMode(), because the shape alone starts the selection in the plugin.
     */
    void registerModeActions();

#if JAM_USING_PROFILER
    /**
     * @brief Sets the onPromptPainted callback of Nexus. The callback splits the active tab while it has fewer panes than the profiler table of the manifest file.
     *
     * The callback resets panePrompt first. Below the full count it invokes the splitVertical command. At the full count it invokes the quit command.
     */
    void registerProfilerActions();
#endif

    /**
     * @brief Adds a session view for each session row. It creates the first session when the sessions row has none.
     *
     * When the focused session has no active tab, the call invokes the new tab command.
     */
    void addSessions();

    /**
     * @brief Adds the view of a session, keyed by its identity.
     *
     * The focus of the view row is 1 when the view is the active session view, and 0 otherwise. The call then lays out the view.
     *
     * @param session  Session whose view is added.
     */
    void addSessionView (Session& session);

    /**
     * @brief Passes an edge to the active tab, which splits at the edge or adds a pane.
     *
     * With JAM_USING_PROFILER, the call first starts a profiler zone and the pane prompt.
     *
     * @param edge       Edge to split across: Id::left, Id::right, Id::top or Id::bottom. An invalid identifier adds a pane without a split.
     */
    void addPane (const jam::Identifier& edge);

    /** @brief Registers the graphics events, the mouse events, and the event that sets the key presses when the keys config changes. */
    void registerEvents();

    /** @brief Registers the three config keys that feed setBackgroundParams(): background opacity, frame rate, and background resolution. */
    void registerGraphicsEvents();

    /** @brief Registers the enabled, imouse, orbit and reset mouse configuration events. */
    void registerMouseEvents();

    /** @brief Applies the background shader's opacity, resolution, and frame rate. */
    void setBackgroundParams();

    /** @brief Applies the interactive-mouse configuration to the background component. */
    void setMouseConfig();

    /** @brief Returns the view of the focused session.
     *  @return The focused SessionView, or nullptr when none is focused.
     */
    SessionView* getActiveSessionView() const noexcept;

    /**
     * @brief Returns the focused tab of the focused session.
     * @return The focused TabView, or nullptr when no session is focused, or when no tab of that session is focused.
     */
    TabView* getActiveTabView() const noexcept;

    //==============================================================================
    /** @brief Background that draws the shader behind the sessions. */
    jam::VulkanShaderComponent background;

    /** @brief Session views keyed by session identity. Each view is owned here. */
    jam::HashMap<jam::UUID, std::unique_ptr<SessionView>> sessions;
    /** @brief Event callbacks keyed by the property, the tree type, or the parent tree type of the changed tree. propertyChanged() runs them through ConfigModel::applyEvents(). */
    ConfigModel::Events events;
    /** @brief Member function of TabView that resizes a child by a step along an axis. The pane resize commands store `reducePane` and `expandPane`. */
    using PaneResize = void (TabView::*) (jam::UUID, const jam::Identifier&, float);
    /** @brief Inline capacity of a command callback. The capacity is the size of a tuple of the captures of the pane resize commands: `this`, an axis identifier and a PaneResize. The tuple size counts the closure padding. */
    static constexpr size_t commandCapacity { sizeof (std::tuple<ENDView*, jam::Identifier, PaneResize>) };
    /** @brief Command callbacks keyed by command id. The register functions add them, and perform() runs them. */
    jam::Function::Map<jam::CommandID, commandCapacity, void ()> commands;

    /** @brief Non-interactive message overlay, attached as a sibling desktop peer above the window. */
    jam::MessageOverlay messageOverlay;

#if JAM_USING_PROFILER
    /** @brief Profiler zone of the time from the start of a pane to its painted prompt. addPane() starts it, and the onPromptPainted callback ends it. */
    std::optional<jam::Profiler::Zone> panePrompt;
#endif

    //==============================================================================
    JAM_DECLARE_NON_COPYABLE (ENDView)
};
