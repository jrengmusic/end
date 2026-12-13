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
        Nexus::getInstance()->addPluginModule (
            juce::File { jam::PropertyConvert::toString (getProperties().getProperty (Id::plugin)).toJuceString() });
        createProcessorEditor();
    }
}

EditorView::~EditorView()
{
    getProperties().removeListener (this);

    if (editor != nullptr)
        getProcessorEditor().processor.editorBeingDeleted (&getProcessorEditor());
}

void EditorView::resized()
{
    jam::PaneComponent::resized();
    dropTarget.setBounds (getLocalBounds());

    const jam::UUID uuid { jam::PropertyConvert::toInt64 (getProperties().getProperty (Id::uuid)) };
    auto& session { getSession() };

    if (session.contains (uuid))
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
        .getProperties()
        .setProperty (Id::plugin, jam::PropertyValue { jam::String { juce::File { files[0] }.getFullPathName() } }, nullptr);
}

void EditorView::setEditorBounds (juce::Rectangle<int> bounds)
{
    EXPECT (editor != nullptr);

    if (getProcessorEditor().isResizable())
        editor->setBounds (bounds);
    else
        editor->setTopLeftPosition (bounds.getPosition());
}

juce::AudioProcessorEditor& EditorView::getProcessorEditor() const
{
    EXPECT (editor != nullptr);

    return static_cast<juce::AudioProcessorEditor&> (editor->getContent());
}

juce::ApplicationCommandTarget* EditorView::getNextCommandTarget()
{
    return findParentComponentOfClass<juce::ApplicationCommandTarget>();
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
                               pane.getProperties().removeProperty (Id::plugin, nullptr);
                           });

                table.add (map::CommandId::closePane,
                           [] (const juce::CommandID&, EditorView& pane)
                           {
                               pane.findParentComponentOfClass<jam::OwnerComponent>()->remove (
                                   jam::UUID { jam::PropertyConvert::toInt64 (pane.getProperties().getProperty (Id::uuid)) });
                           });

                table.add (map::CommandId::closeTerminalPane,
                           [] (const juce::CommandID&, EditorView& pane)
                           {
                               auto terminal { Session::getTerminal (pane.getProperties()) };

                               if (jam::PropertyConvert::toString (terminal.getProperty (Id::markdownFile)).isNotEmpty())
                               {
                                   terminal.setProperty (
                                       Id::markdownFile, jam::PropertyValue { jam::String {} }, nullptr);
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
    auto terminal { Session::getTerminal (getProperties()) };

    if (terminal.isValid())
        terminal.setProperty (Id::mode, jam::PropertyValue { mode }, nullptr);
}

void EditorView::registerEvents()
{
    events.add (Id::shellExited,
                [this] (const jam::Identifier&, jam::Properties& tree)
                {
                    if (jam::PropertyConvert::toBool (tree.getProperty (Id::shellExited)))
                    {
                        invokeDirectly (map::CommandId::closeTerminal, true);
                        invokeDirectly (map::CommandId::closePane, true);
                    }
                });

    events.add (Id::plugin,
                [this] (const jam::Identifier&, jam::Properties& tree)
                {
                    if (tree == getProperties())
                    {
                        if (editor != nullptr)
                        {
                            getProcessorEditor().processor.editorBeingDeleted (&getProcessorEditor());
                            editor.reset();
                        }
                    }
                });

    events.add (Id::name,
                [this] (const jam::Identifier&, jam::Properties& tree)
                {
                    if (tree == getProperties())
                    {
                        if (tree.hasProperty (Id::name))
                        {
                            Nexus::getInstance()->addPluginModule (
                                juce::File { jam::PropertyConvert::toString (tree.getProperty (Id::plugin)).toJuceString() });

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
    const jam::Identifier propertyId { property };

    if (events.contains (propertyId))
        events.get (propertyId, tree);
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
    const jam::UUID uuid { jam::PropertyConvert::toInt64 (getProperties().getProperty (Id::uuid)) };
    auto& session { getSession() };

#if JAM_USING_PROFILER
    const jam::Profiler::Zone zone { Id::paneEditor };
#endif
    std::unique_ptr<juce::Component> processorEditor { session.getPlugin (uuid).createEditorAndMakeActive() };

    if (processorEditor != nullptr)
    {
        editor = std::make_unique<jam::JuceComponent> (std::move (processorEditor));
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
