#include "ui/EditorView.h"
#include "plugins/Nexus.h"

static jam::Properties findAncestorRow (jam::Properties tree, const jam::Identifier& type)
{
    while (tree.isValid() and tree.getType() != type)
        tree = tree.getParent();

    return tree;
}

EditorView::EditorView (jam::Properties tabState, jam::UUID uuid)
    : jam::PaneComponent (tabState, jam::Identifier::toType (Id::pane), uuid)
{
    const auto cwd { tabState.getParent().getParent().getProperty (Id::cwd) };

    if (jam::PropertyConvert::toString (cwd).isNotEmpty())
        getProperties().setProperty (Id::cwd, cwd, nullptr);

    initialise();
}

EditorView::EditorView (const jam::Properties& row)
    : jam::PaneComponent (row)
{
    initialise();
}

void EditorView::initialise()
{
    registerEvents();
    getProperties().addListener (this);
    addAndMakeVisible (dropTarget);

    if (getProperties().hasProperty (Id::name))
    {
        createProcessorEditor();
    }
}

EditorView::~EditorView()
{
    getProperties().removeListener (this);
}

void EditorView::resized()
{
    jam::PaneComponent::resized();
    dropTarget.setBounds (getLocalBounds());

    auto& session { getSession() };

    if (session.contains (getUUID()))
    {
        constexpr float outlineSides { 2.0f };

        const auto& style { getStyle() };
        const int inset { jam::toInt (style.getMetric<float> (Id::paneComponentPadding) + outlineSides * style.getMetric<float> (Id::paneComponentLineThickness)) };

        const auto bounds { getLocalBounds().reduced (inset) };
        auto terminal { Session::getTerminal (getProperties()) };

        if (terminal.isValid())
        {
            terminal.setProperty (Id::width, jam::PropertyValue { bounds.getWidth() }, nullptr);
            terminal.setProperty (Id::height, jam::PropertyValue { bounds.getHeight() }, nullptr);
        }

        if (editor != nullptr)
            setEditorBounds (bounds);
    }
}

bool EditorView::DropTarget::isInterestedInFileDrag (const jam::Strings& files)
{
    return files.size() == 1
           and Nexus::getInstance()->getActiveSession().getPluginFormat (jam::File { files.at (0) })
                   != nullptr;
}

void EditorView::DropTarget::fileDragEnter (const jam::Strings&, int, int)
{
    findParentComponentOfClass<jam::MatrixComponent>()->focusPane (*this);
}

void EditorView::DropTarget::filesDropped (const jam::Strings& files, int x, int y)
{
    auto& pane { *findParentComponentOfClass<jam::PaneComponent>() };
    auto& matrix { *findParentComponentOfClass<jam::MatrixComponent>() };
    const jam::Identifier edge { pane.getEdge (
        pane.getLocalPoint (this, jam::Point<int> { x, y })) };

    matrix.get (matrix.split (edge))
        .getProperties()
        .setProperty (Id::plugin, jam::PropertyValue { jam::File { files.at (0) }.getFullPathName() }, nullptr);
}

void EditorView::setEditorBounds (jam::Rectangle<int> bounds)
{
    EXPECT (editor != nullptr);

    if (editor->isResizable())
        editor->setBounds (bounds);
    else
        editor->setTopLeftPosition (bounds.getPosition());
}

jam::CommandTarget* EditorView::getNextCommandTarget()
{
    return findParentComponentOfClass<jam::CommandTarget>();
}

jam::Array<jam::CommandID> EditorView::getAllCommands() const
{
    jam::Array<jam::CommandID> commands {};
    commands.add (map::CommandId::closeTerminal);
    commands.add (map::CommandId::closePane);
    commands.add (map::CommandId::closeTerminalPane);
    return commands;
}

jam::CommandInfo EditorView::getCommandInfo (jam::CommandID commandID) const
{
    jam::CommandInfo result { commandID };
    jam::CommandManager::setInfo (
        result, jam::Strings::getView (map::CommandId::getInstance()->get (commandID)));
    return result;
}

bool EditorView::perform (const InvocationInfo& info)
{
    static const jam::Function::Map<jam::CommandID,
                                    jam::Function::pointerCapacity,
                                    void (EditorView&)>
        paneCommands (
            []
            {
                jam::Function::Map<jam::CommandID, jam::Function::pointerCapacity, void (EditorView&)>
                    table;

                table.add (map::CommandId::closeTerminal,
                           [] (const jam::CommandID&, EditorView& pane)
                           {
                               pane.getProperties().removeProperty (Id::plugin, nullptr);
                           });

                table.add (map::CommandId::closePane,
                           [] (const jam::CommandID&, EditorView& pane)
                           {
                               pane.findParentComponentOfClass<jam::OwnerComponent>()->remove (
                                   pane.getUUID());
                           });

                table.add (map::CommandId::closeTerminalPane,
                           [] (const jam::CommandID&, EditorView& pane)
                           {
                               auto terminal { Session::getTerminal (pane.getProperties()) };

                               if (jam::PropertyConvert::toString (terminal.getProperty (Id::markdownFile)).isNotEmpty())
                               {
                                   terminal.setProperty (
                                       Id::markdownFile, jam::PropertyValue { jam::String {} }, nullptr);
                               }
                               else
                               {
                                   pane.invoke (jam::CommandTarget::InvocationInfo { map::CommandId::closeTerminal }, false);
                                   pane.invoke (jam::CommandTarget::InvocationInfo { map::CommandId::closePane }, false);
                               }
                           });

                return table;
            }());

    paneCommands.get (info.commandID, *this);

    return true;
}

void EditorView::setMode (int mode)
{
    auto terminal { Session::getTerminal (getProperties()) };

    if (terminal.isValid())
        terminal.setProperty (Id::mode, jam::PropertyValue { mode }, nullptr);
}

void EditorView::setVisualMode (int visualMode)
{
    auto terminal { Session::getTerminal (getProperties()) };

    if (terminal.isValid())
        terminal.setProperty (Id::visualMode, jam::PropertyValue { visualMode }, nullptr);
}

void EditorView::registerEvents()
{
    events.add (Id::shellExited,
                [this] (const jam::Identifier&, jam::Properties& tree)
                {
                    if (jam::PropertyConvert::toBool (tree.getProperty (Id::shellExited)))
                    {
                        invoke (jam::CommandTarget::InvocationInfo { map::CommandId::closeTerminal }, true);
                        invoke (jam::CommandTarget::InvocationInfo { map::CommandId::closePane }, true);
                    }
                });

    events.add (Id::plugin,
                [this] (const jam::Identifier&, jam::Properties& tree)
                {
                    if (tree == getProperties())
                        editor.reset();
                });

    events.add (Id::name,
                [this] (const jam::Identifier&, jam::Properties& tree)
                {
                    if (tree == getProperties())
                    {
                        if (tree.hasProperty (Id::name))
                        {
                            createProcessorEditor();
                            resized();
                        }
                    }
                });

    events.add (Id::focus,
                [this] (const jam::Identifier&, jam::Properties& tree)
                {
                    if (tree == getProperties())
                    {
                        repaint();

                        if (editor != nullptr and isShowing() and jam::PropertyConvert::toBool (tree.getProperty (Id::focus)))
                            editor->grabKeyboardFocus();
                    }
                });
}

void EditorView::propertyChanged (jam::Properties& tree, const jam::Identifier& property)
{
    if (events.contains (property))
        events.get (property, tree);
}

void EditorView::childAdded (jam::Properties& parentTree, jam::Properties& child)
{
    if (parentTree.hasType (jam::Identifier::toType (Id::plugin)) and parentTree.getParent() == getProperties())
    {
        auto terminal { child.getChildWithName (jam::Identifier::toType (Id::terminal)) };

        if (terminal.isValid())
        {
            auto ownProperties { getProperties() };

            if (ownProperties.hasProperty (Id::cwd))
            {
                terminal.setProperty (Id::cwd, ownProperties.getProperty (Id::cwd), nullptr);
                ownProperties.removeProperty (Id::cwd, nullptr);
            }

            terminal.setProperty (Id::focus, ownProperties.getProperty (Id::focus), nullptr);
            resized();
        }
    }
}

void EditorView::createProcessorEditor()
{
    Nexus::getInstance()->addPluginModule (
        jam::File { jam::PropertyConvert::toString (getProperties().getProperty (Id::plugin)) });
    auto& session { getSession() };

#if JAM_USING_PROFILER
    const jam::Profiler::Zone zone { Id::paneEditor };
#endif
    editor = session.getPlugin (getUUID()).createEditor();

    if (editor != nullptr)
    {
        editor->setMouseClickGrabsKeyboardFocus (false);
        addAndMakeVisible (*editor);
        dropTarget.toFront (false);
    }

    auto ownProperties { getProperties() };
    events.get (Id::focus, ownProperties);
}

Session& EditorView::getSession() const
{
    const auto sessionState { findAncestorRow (getProperties(), jam::Identifier::toType (Id::session)) };
    EXPECT (sessionState.isValid());

    const jam::UUID sessionUuid { jam::PropertyConvert::toInt64 (sessionState.getProperty (Id::uuid)) };
    return Nexus::getInstance()->getSession (sessionUuid);
}
