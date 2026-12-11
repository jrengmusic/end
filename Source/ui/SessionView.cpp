#include "ui/SessionView.h"

SessionView::SessionView (jam::Model& newModel, jam::Model sessionState)
    : jam::TabbedComponent { newModel, sessionState }
{
    const auto focused { getFocusedChild() };

    for (auto tab : state)
        addTabView (tab);

    if (getChildren().contains (focused))
        setCurrentTab (focused);
}

void SessionView::add (jam::UUID uuid)
{
    jam::Model row { jam::Identifier::toType (Id::tab) };
    row.setProperty (Id::uuid, uuid.value, nullptr);
    state.appendChild (row, nullptr);
}

void SessionView::valueTreeChildAdded (jam::Model& parentTree, jam::Model& child)
{
    if (parentTree == state and child.hasType (jam::Identifier::toType (Id::tab)))
        addTabView (child);
    else if (parentTree.hasType (jam::Identifier::toType (Id::plugin)))
        for (const auto& [uuid, tab] : getChildren())
            if (parentTree.isAChildOf (tab->state))
                setTabName (uuid);
}

void SessionView::addTabView (const jam::Model& tabRow)
{
    const jam::UUID uuid { jam::PropertyConvert::toInt64 (tabRow.getProperty (Id::uuid)) };

    OwnerComponent::add (uuid, std::make_unique<TabView> (model, tabRow));

    if (auto* tab { getBar().getTabButton (uuid) })
    {
        tab->label.onTextChange = [this, uuid, tab]
        {
            get (uuid).getValueTree().setProperty (Id::name, jam::PropertyValue { tab->label.getText() }, nullptr);
        };

        tab->label.onEditorHide = [this, uuid, tab]
        {
            if (tab->label.getText().compare (tab->getButtonText()) == 0)
                setTabName (uuid);

            if (auto* tabView { getActiveTabView() })
                tabView->focusPane (tabView->getFocusedPane());
        };
    }

    setTabName (uuid);
    styleSheetChanged();
}

void SessionView::valueTreeChildRemoved (jam::Model& parentTree, jam::Model& child, int)
{
    if (parentTree == state and child.hasType (jam::Identifier::toType (Id::tab)))
    {
        OwnerComponent::remove (jam::UUID { jam::PropertyConvert::toInt64 (child.getProperty (Id::uuid)) });
        styleSheetChanged();
    }
}

void SessionView::childRemoved (jam::UUID uuid, const jam::Model& row)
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

void SessionView::valueTreePropertyChanged (jam::Model& tree, const jam::Identifier& property)
{
    jam::TabbedComponent::valueTreePropertyChanged (tree, property);

    const jam::Identifier propertyId { property };
    const auto isFocusOrName { (propertyId == Id::name or propertyId == Id::focusedPane)
                               and (tree.hasType (jam::Identifier::toType (Id::tab)) or tree.hasType (jam::Identifier::toType (Id::pane))) };
    const auto isTerminalTitle { (propertyId == Id::title or propertyId == Id::foregroundProcess or propertyId == Id::cwd)
                                 and tree.hasType (jam::Identifier::toType (Id::terminal)) };
    if (isFocusOrName or isTerminalTitle)
    {
        for (const auto& [uuid, child] : getChildren())
            if (tree == child->state or tree.isAChildOf (child->state))
                setTabName (uuid);
    }
}

jam::String SessionView::getTabName (const jam::Model& tabState) const
{
    const jam::String rename { jam::PropertyConvert::toString (tabState.getProperty (Id::name)) };

    if (rename.isNotEmpty())
        return rename;

    const jam::UUID sourceUuid { jam::PropertyConvert::toInt64 (
        tabState.getProperty (Id::focusedPane)) };
    const auto sourcePane { jam::Model::getChildWithUUID (tabState, sourceUuid) };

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
    if (auto* tab { getBar().getTabButton (uuid) })
    {
        if (not tab->label.isBeingEdited())
        {
            const auto name { getTabName (get (uuid).getValueTree()) };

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
