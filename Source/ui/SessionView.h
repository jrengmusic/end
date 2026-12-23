/**
 * @file SessionView.h
 * @brief One session's tab bar — hosts TabView tabs and keeps each tab's
 *        displayed name in sync with its state.
 */
#pragma once
#include <jam.h>
#include "ui/TabView.h"
#include "style/ENDStyle.h"
#include "generated/Generated.h"

/**
 * @class SessionView
 * @brief Owns one session's TabView tabs and drives the tab bar's depth,
 *        position, and per-tab displayed name from config and state.
 *
 * It gives no keyboard focus itself, except that the tab label hands the focus back to the focused pane of the
 * active tab when its editor hides.
 */
class SessionView
    : public jam::TabbedComponent
{
public:
    /**
     * @brief Adopts the session row and mounts a TabView for each tab row under it. The tab bar starts with zero depth.
     *
     * Adding a tab makes it the current tab. The focused tab that the row held becomes current only when it is mounted;
     * otherwise the last mounted tab stays current.
     *
     * @param sessionState  Row of the session that holds the tabs.
     */
    explicit SessionView (jam::Properties sessionState);

    /** @brief Default destructor. */
    ~SessionView() override = default;

    /** @brief Appends a tab row to the session's state. The tab mounts from the child-added event.
     *  @param uuid Identity of the new tab.
     */
    void add (jam::UUID uuid);

    /** @brief Returns the focused tab.
     *  @return The focused TabView, or nullptr when no mounted tab is focused.
     */
    TabView* getActiveTabView() noexcept;

private:
    /** @brief Returns a child tab by identity.
     *  @param uuid Identity of the tab.
     *  @return The matching TabView.
     */
    TabView& get (jam::UUID uuid);

    /** @brief Command manager of the session view. childRemoved() invokes the quit command through it when the last tab leaves the session. */
    jam::SharedInstance<jam::CommandManager> commandManager { std::in_place };

    /**
     * @brief Reapplies the displayed name of each tab that owns the changed tree.
     *
     * The call first runs the handler of jam::TabbedComponent, which runs the base handler of jam::OwnerComponent.
     * On a tab or pane row, Id::name or Id::focusedPane reapplies the tab name.
     * On a terminal row, Id::title, Id::foregroundProcess, or Id::cwd reapplies the tab name.
     * A tab owns the tree when the tree is its row or a descendant row.
     *
     * @param tree      The tree whose property changed.
     * @param property  The identifier of the changed property.
     */
    void propertyChanged (jam::Properties& tree, const jam::Identifier& property) override;

    /**
     * @brief Mounts a tab for a new tab row, and names the tab again when a plugin tree attaches to one of its panes.
     *
     * @param parentTree  Tree that received the child.
     * @param child       Tree that was added.
     */
    void childAdded (jam::Properties& parentTree, jam::Properties& child) override;

    /**
     * @brief Removes the tab of a tab row that leaves the session row.
     *
     * @param parentTree  Tree that lost the child.
     * @param child       Tree that was removed.
     */
    void childRemoved (jam::Properties& parentTree, jam::Properties& child, int) override;

    /**
     * @brief Invokes the quit command when the last tab leaves the session.
     *
     * @param uuid  Identity of the removed tab.
     * @param row   Row of the removed tab.
     */
    void childRemoved (jam::UUID uuid, const jam::Properties& row) override;

    /** @brief Reapplies tab bar depth and position from the current theme. */
    void styleSheetChanged() override;

    /**
     * @brief Returns the name that a tab displays.
     *
     * A non-empty Id::name rename on tabState wins first.
     * Otherwise the call looks up sourcePane by Id::focusedPane, then inspects Session::getTerminal (sourcePane).
     * From a valid terminal row, it checks Id::title, then Id::foregroundProcess.
     * Next it takes the local directory name from Id::cwd when jam::URL is a local file.
     * If the terminal gives no non-empty name, it falls back to Id::name on sourcePane.
     * It returns an empty string when sourcePane is invalid.
     *
     * @param tabState  Row of the tab.
     * @return The name, or an empty string when no source holds a value.
     */
    jam::String getTabName (const jam::Properties& tabState) const;

    /**
     * @brief Writes the name from getTabName() to the tab bar and to the tab label.
     *
     * The call does nothing while the label editor is open, because jam::Label::setText() closes the editor and discards its text.
     * The call does nothing when the tab bar has no button for the tab.
     * The label receives the text without a notification, so the write does not return to Id::name.
     *
     * @param uuid Identity of a mounted tab. The call looks the tab up with get(), so the tab must be mounted.
     */
    void setTabName (jam::UUID uuid);

    /**
     * @brief Mounts the TabView of a tab row in the tab bar, then applies its displayed name and the depth and position of the theme.
     *
     * The label writes its text to Id::name of the tab row when an edit ends with a changed text.
     * When the label editor hides and the label text equals the button text, setTabName() gives the tab its current name.
     * Then the focused pane of the active tab receives a focusPane() call.
     *
     * @param tabRow  Row of the tab to mount.
     */
    void addTabView (const jam::Properties& tabRow);

    //==============================================================================
    JAM_DECLARE_NON_COPYABLE (SessionView)
};
