#include "ui/EditorView.h"
#include "plugins/Nexus.h"

static juce::ValueTree findAncestorRow (juce::ValueTree tree, const jam::Identifier& type)
{
    while (tree.isValid() and tree.getType() != type.toJuceIdentifier())
        tree = tree.getParent();

    return tree;
}

EditorView::EditorView (jam::Model& model, juce::ValueTree tabState, jam::UUID uuid)
    : jam::PaneComponent (model, tabState, jam::Identifier::toType (Id::pane), uuid)
{
    const auto cwd { tabState.getParent().getParent().getProperty (Id::cwd.toJuceIdentifier()) };

    if (cwd.toString().isNotEmpty())
        state.setProperty (Id::cwd.toJuceIdentifier(), cwd, nullptr);

    initialise();
}

EditorView::EditorView (jam::Model& model, const juce::ValueTree& row)
    : jam::PaneComponent (model, row)
{
    initialise();
}

void EditorView::initialise()
{
    registerEvents();
    state.addListener (this);
    addAndMakeVisible (dropTarget);

    if (state.hasProperty (Id::name.toJuceIdentifier()))
    {
        Nexus::getInstance()->addPluginModule (
            juce::File { state.getProperty (Id::plugin.toJuceIdentifier()).toString() });
        createProcessorEditor();
    }
}

EditorView::~EditorView()
{
    state.removeListener (this);

    if (editor != nullptr)
        editor->processor.editorBeingDeleted (editor.get());
}

void EditorView::resized()
{
    jam::PaneComponent::resized();
    dropTarget.setBounds (getLocalBounds());

    const jam::UUID uuid { state.getProperty (Id::id.toJuceIdentifier()) };
    auto& session { getSession() };

    if (session.contains (uuid))
    {
        jassert (dynamic_cast<jam::StyleCustom*> (&getLookAndFeel()) != nullptr);

        constexpr float outlineSides { 2.0f };

        const int inset { juce::roundToInt (
            static_cast<float> (static_cast<jam::StyleCustom&> (getLookAndFeel()).getPanePadding())
            + outlineSides * jam::PaneComponent::lineThickness) };

        const auto bounds { getLocalBounds().reduced (inset) };
        auto terminal { Session::getTerminal (state) };

        if (terminal.isValid())
        {
            terminal.setProperty (Id::width.toJuceIdentifier(), bounds.getWidth(), nullptr);
            terminal.setProperty (Id::height.toJuceIdentifier(), bounds.getHeight(), nullptr);
        }

        if (editor != nullptr)
            setEditorBounds (bounds);
    }
}

bool EditorView::DropTarget::isInterestedInFileDrag (const juce::StringArray& files)
{
    return files.size() == 1
           and Nexus::getInstance()->getActiveSession().getPluginFormat (juce::File { files[0] })
                   != nullptr;
}

void EditorView::DropTarget::fileDragEnter (const juce::StringArray&, int, int)
{
    findParentComponentOfClass<jam::MatrixComponent>()->focusPane (*this);
}

void EditorView::DropTarget::filesDropped (const juce::StringArray& files, int x, int y)
{
    auto& pane { *findParentComponentOfClass<jam::PaneComponent>() };
    auto& matrix { *findParentComponentOfClass<jam::MatrixComponent>() };
    const jam::Identifier edge { pane.getEdge (
        pane.getLocalPoint (this, juce::Point<int> { x, y })) };

    matrix.get (matrix.split (edge))
        .getValueTree()
        .setProperty (Id::plugin.toJuceIdentifier(), juce::File { files[0] }.getFullPathName(), nullptr);
}

void EditorView::setEditorBounds (juce::Rectangle<int> bounds)
{
    jassert (editor != nullptr);

    if (editor->isResizable())
        editor->setBounds (bounds);
    else
        editor->setTopLeftPosition (bounds.getPosition());
}

void EditorView::lookAndFeelChanged() { resized(); }

juce::ApplicationCommandTarget* EditorView::getNextCommandTarget()
{
    return findFirstTargetParentComponent();
}

void EditorView::getAllCommands (juce::Array<juce::CommandID>& commands)
{
    commands.add (map::CommandId::closeTerminal);
    commands.add (map::CommandId::closePane);
    commands.add (map::CommandId::closeTerminalPane);
}

void EditorView::getCommandInfo (juce::CommandID commandID, juce::ApplicationCommandInfo& result)
{
    jam::CommandManager::setInfo (
        result, jam::Strings::getView (map::CommandId::getInstance()->get (commandID)));
}

bool EditorView::perform (const InvocationInfo& info)
{
    static const jam::Function::Map<juce::CommandID,
                                    jam::Function::pointerCapacity,
                                    void (EditorView&)>
        paneCommands (
            []
            {
                jam::Function::Map<juce::CommandID, jam::Function::pointerCapacity, void (EditorView&)>
                    table;

                table.add (map::CommandId::closeTerminal,
                           [] (const juce::CommandID&, EditorView& pane)
                           {
                               pane.state.removeProperty (Id::plugin.toJuceIdentifier(), nullptr);
                           });

                table.add (map::CommandId::closePane,
                           [] (const juce::CommandID&, EditorView& pane)
                           {
                               pane.findParentComponentOfClass<jam::OwnerComponent>()->remove (
                                   jam::UUID { pane.state.getProperty (Id::id.toJuceIdentifier()) });
                           });

                table.add (map::CommandId::closeTerminalPane,
                           [] (const juce::CommandID&, EditorView& pane)
                           {
                               auto terminal { Session::getTerminal (pane.state) };

                               if (terminal.getProperty (Id::markdownFile.toJuceIdentifier()).toString().isNotEmpty())
                               {
                                   terminal.setProperty (
                                       Id::markdownFile.toJuceIdentifier(), juce::String {}, nullptr);
                               }
                               else
                               {
                                   pane.invokeDirectly (map::CommandId::closeTerminal, false);
                                   pane.invokeDirectly (map::CommandId::closePane, false);
                               }
                           });

                return table;
            }());

    paneCommands.get (info.commandID, *this);

    return true;
}

void EditorView::setMode (int mode)
{
    auto terminal { Session::getTerminal (state) };

    if (terminal.isValid())
        terminal.setProperty (Id::mode.toJuceIdentifier(), mode, nullptr);
}

void EditorView::registerEvents()
{
    events.add (Id::shellExited,
                [this] (const jam::Identifier&, juce::ValueTree& tree)
                {
                    if (static_cast<bool> (tree.getProperty (Id::shellExited.toJuceIdentifier())))
                    {
                        invokeDirectly (map::CommandId::closeTerminal, true);
                        invokeDirectly (map::CommandId::closePane, true);
                    }
                });

    events.add (Id::plugin,
                [this] (const jam::Identifier&, juce::ValueTree& tree)
                {
                    if (tree == state)
                    {
                        if (editor != nullptr)
                        {
                            editor->processor.editorBeingDeleted (editor.get());
                            editor.reset();
                        }
                    }
                });

    events.add (Id::name,
                [this] (const jam::Identifier&, juce::ValueTree& tree)
                {
                    if (tree == state)
                    {
                        if (tree.hasProperty (Id::name.toJuceIdentifier()))
                        {
                            Nexus::getInstance()->addPluginModule (
                                juce::File { tree.getProperty (Id::plugin.toJuceIdentifier()).toString() });

                            createProcessorEditor();
                            resized();
                        }
                    }
                });

    events.add (Id::focus,
                [this] (const jam::Identifier&, juce::ValueTree& tree)
                {
                    if (tree == state)
                    {
                        repaint();

                        if (editor != nullptr and isShowing() and static_cast<bool> (tree.getProperty (Id::focus.toJuceIdentifier())))
                            editor->grabKeyboardFocus();
                    }
                });
}

void EditorView::valueTreePropertyChanged (juce::ValueTree& tree, const juce::Identifier& property)
{
    const jam::Identifier propertyId { property };
    if (events.contains (propertyId))
        events.get (propertyId, tree);
}

void EditorView::valueTreeChildAdded (juce::ValueTree& parentTree, juce::ValueTree& child)
{
    if (parentTree.hasType (jam::Identifier::toType (Id::plugin).toJuceIdentifier()) and parentTree.getParent() == state)
    {
        auto terminal { child.getChildWithName (jam::Identifier::toType (Id::terminal).toJuceIdentifier()) };

        if (terminal.isValid())
        {
            if (state.hasProperty (Id::cwd.toJuceIdentifier()))
            {
                terminal.setProperty (Id::cwd.toJuceIdentifier(), state.getProperty (Id::cwd.toJuceIdentifier()), nullptr);
                state.removeProperty (Id::cwd.toJuceIdentifier(), nullptr);
            }

            terminal.setProperty (Id::focus.toJuceIdentifier(), state.getProperty (Id::focus.toJuceIdentifier()), nullptr);
            resized();
        }
    }
}

void EditorView::createProcessorEditor()
{
    const jam::UUID uuid { state.getProperty (Id::id.toJuceIdentifier()) };
    auto& session { getSession() };

#if JAM_USING_PROFILER
    const jam::Profiler::Zone zone { Id::paneEditor };
#endif
    editor.reset (session.getPlugin (uuid).createEditorAndMakeActive());
    addAndMakeVisible (editor.get());
    dropTarget.toFront (false);

    if (editor != nullptr)
        editor->setMouseClickGrabsKeyboardFocus (false);

    events.get (Id::focus, state);
}

Session& EditorView::getSession() const
{
    const auto sessionState { findAncestorRow (state, jam::Identifier::toType (Id::session)) };
    jassert (sessionState.isValid());

    const jam::UUID sessionUuid { sessionState.getProperty (Id::id.toJuceIdentifier()) };
    return Nexus::getInstance()->getSession (sessionUuid);
}
