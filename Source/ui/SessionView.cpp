#include "ui/SessionView.h"

SessionView::SessionView (jam::Properties sessionState)
    : jam::TabbedComponent { sessionState }
{
    const auto focused { getFocusedChild() };

    for (auto tab : getProperties())
        addTabView (tab);

    if (getChildren().contains (focused))
        setCurrentTab (focused);
}

void SessionView::add (jam::UUID uuid)
{
    jam::Properties row { jam::Identifier::toType (Id::tab) };
    row.setProperty (Id::uuid, jam::PropertyValue { uuid.value }, nullptr);
    getProperties().appendChild (row, nullptr);
}

void SessionView::childAdded (jam::Properties& parentTree, jam::Properties& child)
{
    if (parentTree == getProperties() and child.hasType (jam::Identifier::toType (Id::tab)))
        addTabView (child);
    else if (parentTree.hasType (jam::Identifier::toType (Id::plugin)))
        for (const auto& [uuid, tab] : getChildren())
            if (parentTree.isAChildOf (tab->getProperties()))
                setTabName (uuid);
}

void SessionView::addTabView (const jam::Properties& tabRow)
{
    const jam::UUID uuid { jam::PropertyConvert::toInt64 (tabRow.getProperty (Id::uuid)) };

    OwnerComponent::add (uuid, std::make_unique<TabView> (tabRow));

    if (auto* tab { getBar().getTabButton (uuid) }; tab != nullptr)
    {
        tab->label.onTextChange = [this, uuid, tab]
        {
            get (uuid).getProperties().setProperty (Id::name, jam::PropertyValue { tab->label.getText() }, nullptr);
        };

        tab->label.onEditorHide = [this, uuid, tab]
        {
            if (tab->label.getText().compare (tab->getButtonText()) == 0)
                setTabName (uuid);

            if (auto* tabView { getActiveTabView() }; tabView != nullptr)
                tabView->focusPane (tabView->getFocusedPane());
        };
    }

    setTabName (uuid);
    styleSheetChanged();
}

void SessionView::childRemoved (jam::Properties& parentTree, jam::Properties& child, int)
{
    if (parentTree == getProperties() and child.hasType (jam::Identifier::toType (Id::tab)))
    {
        OwnerComponent::remove (jam::UUID { jam::PropertyConvert::toInt64 (child.getProperty (Id::uuid)) });
        styleSheetChanged();
    }
}

void SessionView::childRemoved (jam::UUID uuid, const jam::Properties& row)
{
    jam::TabbedComponent::childRemoved (uuid, row);

    if (getNumChildren() == 0)
        commandManager->invokeDirectly (map::CommandId::quit, false);
}

TabView& SessionView::get (jam::UUID uuid)
{
    return static_cast<TabView&> (OwnerComponent::get (uuid));
}

TabView* SessionView::getActiveTabView() noexcept
{
    const auto focused { getFocusedChild() };

    return getChildren().contains (focused)
               ? static_cast<TabView*> (getChildren().at (focused).get())
               : nullptr;
}

void SessionView::propertyChanged (jam::Properties& tree, const jam::Identifier& property)
{
    jam::TabbedComponent::propertyChanged (tree, property);

    const jam::Identifier propertyId { property };
    const auto isFocusOrName { (propertyId == Id::name or propertyId == Id::focusedPane)
                               and (tree.hasType (jam::Identifier::toType (Id::tab)) or tree.hasType (jam::Identifier::toType (Id::pane))) };
    const auto isTerminalTitle { (propertyId == Id::title or propertyId == Id::foregroundProcess or propertyId == Id::cwd)
                                 and tree.hasType (jam::Identifier::toType (Id::terminal)) };

    if (isFocusOrName or isTerminalTitle)
    {
        for (const auto& [uuid, child] : getChildren())
            if (tree == child->getProperties() or tree.isAChildOf (child->getProperties()))
                setTabName (uuid);
    }
}

jam::String SessionView::getTabName (const jam::Properties& tabState) const
{
    const jam::String rename { jam::PropertyConvert::toString (tabState.getProperty (Id::name)) };

    if (rename.isNotEmpty())
        return rename;

    const jam::UUID sourceUuid { jam::PropertyConvert::toInt64 (
        tabState.getProperty (Id::focusedPane)) };
    const auto sourcePane { jam::Properties::getChildWithUUID (tabState, sourceUuid) };

    if (sourcePane.isValid())
    {
        const auto terminal { Session::getTerminal (sourcePane) };

        if (terminal.isValid())
        {
            for (const auto& id : { Id::title, Id::foregroundProcess })
            {
                const jam::String paneTitle { jam::PropertyConvert::toString (terminal.getProperty (id)) };

                if (paneTitle.isNotEmpty())
                    return paneTitle;
            }

            const juce::URL cwd { jam::PropertyConvert::toString (terminal.getProperty (Id::cwd)).toJuceString() };
            const jam::String directoryName { cwd.isLocalFile() ? jam::String { cwd.getLocalFile().getFileName() } : jam::String {} };

            if (directoryName.isNotEmpty())
                return directoryName;
        }

        return jam::PropertyConvert::toString (sourcePane.getProperty (Id::name));
    }

    return {};
}

void SessionView::setTabName (jam::UUID uuid)
{
    if (auto* tab { getBar().getTabButton (uuid) }; tab != nullptr)
    {
        if (not tab->label.isBeingEdited())
        {
            const auto name { getTabName (get (uuid).getProperties()) };

            jam::TabbedComponent::setTabName (uuid, name);
        }
    }
}

void SessionView::styleSheetChanged()
{
    const auto& style { *ENDStyle::getInstance() };

    setTabBarDepth (style.getTabBarDepth (*this));
    setPosition (style.getTabPosition());
}
