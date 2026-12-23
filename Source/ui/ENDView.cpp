#include "ui/ENDView.h"

ENDView::ENDView()
    : messageOverlay (model.getProperties().getChildWithName (jam::Identifier::toType (Id::overlay)), [] { return ENDStyle::getInstance()->getOverlayFont(); })
{
    setProperties (ENDModel::getInstance()->getProperties().getChildWithName (jam::Identifier::toType (Id::window)));
    setOpaque (false);

    registerActions();
    registerEvents();

    commandManager->registerAllCommandsForTarget (this);
    jam::TextEditor::registerCommands (*commandManager);
    commandManager->setFirstCommandTarget (this);

    addAndMakeVisible (background);
    addMouseListener (&background, true);

    const auto windowSize { config.getRowValue (jam::Identifier::toType (Id::display), Id::size) };
    const auto* sizeItems { std::get_if<jam::Strings> (&windowSize) };
    EXPECT (sizeItems != nullptr and sizeItems->size() >= 2);
    const int width { sizeItems->at (0).getIntValue() };
    const int height { sizeItems->at (1).getIntValue() };

    messageOverlay.registerParameters (model);

    setSize (width, height);

    config.addListener (this);
    model.getProperties().addListener (this);

    jam::MessageManager::callAsync (
        [uuid = getUUID()]
        {
            if (auto* view { dynamic_cast<ENDView*> (jam::Component::findByUUID (uuid)) }; view != nullptr)
            {
                view->setMouseConfig();

                view->addSessions();
                auto keys { view->config.getChildWithName (jam::Identifier::toType (Id::keys)) };
                view->events.get (jam::Identifier::toType (Id::keys), keys);
            }
        });
}

ENDView::~ENDView()
{
    model.getProperties().removeListener (this);
    config.removeListener (this);
    commandManager->setFirstCommandTarget (nullptr);
}

void ENDView::resized()
{
    background.setBounds (getLocalBounds());

    if (auto* peer { getPeer() }; peer != nullptr)
    {
        if (not messageOverlay.isOnDesktop())
            messageOverlay.addToDesktop (jam::ComponentPeer::windowIgnoresMouseClicks | jam::ComponentPeer::windowIgnoresKeyPresses, peer->getNativeHandle());

        messageOverlay.setBounds (peer->getAreaCoveredBy (getUUID()));
    }

    if (auto* sessionView { getActiveSessionView() }; sessionView != nullptr)
        sessionView->setBounds (getLocalBounds());
}

bool ENDView::keyPressed (const jam::KeyPress& key, jam::Component*)
{
    auto state { getProperties() };
    return commandManager->invokeKey (key, state, false);
}

void ENDView::propertyChanged (jam::Properties& tree, const jam::Identifier& property)
{
    ConfigModel::applyEvents (events, tree, property);
}

jam::CommandTarget* ENDView::getNextCommandTarget()
{
    return getActiveTabView();
}

jam::Array<jam::CommandID> ENDView::getAllCommands() const
{
    jam::Array<jam::CommandID> result {};
    jam::CommandManager::addCommands (result, *commandId);

    for (const auto& [command, name] : textEditorCommandId->get())
    {
        if (commands.contains (command))
            result.add (command);
    }

    return result;
}

jam::CommandInfo ENDView::getCommandInfo (jam::CommandID commandID) const
{
    const auto name { commandId->get().contains (commandID) ? commandId->get (commandID) : textEditorCommandId->get (commandID) };
    jam::CommandInfo result { commandID };
    jam::CommandManager::setInfo (result, jam::Strings::getView (name.toString()));
    return result;
}

bool ENDView::perform (const InvocationInfo& info)
{
    const auto isPerformed { commands.contains (info.commandID) };

    if (isPerformed)
        commands.get (info.commandID);

    return isPerformed;
}

SessionView* ENDView::getActiveSessionView() const noexcept
{
    const auto sessionsTree { model.getProperties().getChildWithName (jam::Identifier::toType (Id::sessions)) };
    const jam::UUID sessionUuid { jam::PropertyConvert::toInt64 (sessionsTree.getProperty (Id::focusedSession)) };

    return sessions.contains (sessionUuid) ? sessions.at (sessionUuid).get() : nullptr;
}

TabView* ENDView::getActiveTabView() const noexcept
{
    if (auto* sessionView { getActiveSessionView() }; sessionView != nullptr)
        return sessionView->getActiveTabView();

    return nullptr;
}

void ENDView::addSessions()
{
    const auto sessionsTree { model.getProperties().getChildWithName (jam::Identifier::toType (Id::sessions)) };

    if (sessionsTree.getNumChildren() == 0)
        nexus.createSession();

    for (auto row : sessionsTree)
        addSessionView (nexus.getSession (jam::UUID { jam::PropertyConvert::toInt64 (row.getProperty (Id::uuid)) }));

    if (getActiveTabView() == nullptr)
        commandManager->invokeDirectly (map::CommandId::newTab, false);
}

void ENDView::addSessionView (Session& session)
{
    const jam::UUID sessionUuid { jam::PropertyConvert::toInt64 (session.getProperties().getProperty (Id::uuid)) };

    auto [entry, inserted] { sessions.try_emplace (
        sessionUuid, std::make_unique<SessionView> (session.getProperties())) };
    EXPECT (inserted);
    auto& [key, sessionView] { *entry };

    addAndMakeVisible (*sessionView);
    sessionView->getProperties().setProperty (Id::focus, jam::PropertyValue { sessionView.get() == getActiveSessionView() ? 1 : 0 }, nullptr);
    resized();
}

void ENDView::addPane (const jam::Identifier& edge)
{
#if JAM_USING_PROFILER
    const jam::Profiler::Zone zone { Id::newPane };
    panePrompt.emplace (Id::panePrompt);
#endif
    if (auto* tabView { getActiveTabView() }; tabView != nullptr)
        tabView->addPane (edge);
}

void ENDView::registerApplicationActions()
{
    commands.add (map::CommandId::quit,
                  [] (const jam::CommandID&)
                  {
                      jam::MessageManager::callAsync ([]
                      {
                          jam::ApplicationBase::getInstance()->systemRequestedQuit();
                      });
                  });

    commands.add (map::CommandId::reload,
                  [this] (const jam::CommandID&)
                  {
                      config.loadFromPath();
                  });
}

void ENDView::registerTabActions()
{
    commands.add (map::CommandId::newTab,
                  [this] (const jam::CommandID&)
                  {
                      if (auto* sessionView { getActiveSessionView() }; sessionView != nullptr)
                      {
                          jam::UUID uuid {};
                          sessionView->add (uuid);

                          const jam::Identifier edge {};
                          addPane (edge);
                      }
                  });

    commands.add (map::CommandId::nextTab,
                  [this] (const jam::CommandID&)
                  {
                      if (auto* sessionView { getActiveSessionView() }; sessionView != nullptr)
                          sessionView->nextTab();
                  });

    commands.add (map::CommandId::prevTab,
                  [this] (const jam::CommandID&)
                  {
                      if (auto* sessionView { getActiveSessionView() }; sessionView != nullptr)
                          sessionView->prevTab();
                  });
}

#if JAM_USING_PROFILER
void ENDView::registerProfilerActions()
{
    const auto manifestFile { Nexus::getManifestFile() };

    if (const auto document { jam::ConfigDocument::parse (manifestFile.loadFileAsString(), manifestFile.getFullPathName()) }; document != nullptr)
    {
        const auto manifest { document->getProperties (Id::manifest) };
        const auto profilerTable { manifest.getChildWithName (jam::Identifier::toType (Id::profiler)) };
        const int panes { jam::PropertyConvert::toInt (profilerTable.getProperty (jam::Identifier::toType (Id::panes))) };

        panePrompt.emplace (Id::panePrompt);

        nexus.onPromptPainted = [this, panes]
        {
            panePrompt.reset();

            if (auto* tabView { getActiveTabView() }; tabView != nullptr)
            {
                if (tabView->getNumChildren() < panes)
                    commandManager->invokeDirectly (map::CommandId::splitVertical, false);
                else
                    commandManager->invokeDirectly (map::CommandId::quit, false);
            }
        };
    }
}
#endif

void ENDView::registerJoinActions()
{
    for (const auto& [direction, actionId] : TabView::getJoinCommands())
    {
        commands.add (actionId,
                      [this, direction = direction] (const jam::CommandID&)
                      {
                          if (auto* tabView { getActiveTabView() }; tabView != nullptr)
                              tabView->join (direction);
                      });
    }
}

void ENDView::registerSwapActions()
{
    static const std::array<std::pair<jam::CommandID, jam::Identifier>, 4> swapDirections {{
        { map::CommandId::swapLeft, Id::left },
        { map::CommandId::swapDown, Id::bottom },
        { map::CommandId::swapUp, Id::top },
        { map::CommandId::swapRight, Id::right },
    }};

    for (const auto& [actionId, direction] : swapDirections)
    {
        commands.add (actionId,
                      [this, direction = direction] (const jam::CommandID&)
                      {
                          if (auto* tabView { getActiveTabView() }; tabView != nullptr)
                              tabView->swap (direction);
                      });
    }
}

void ENDView::registerResizeActions()
{
    static const std::array<std::tuple<jam::CommandID, jam::Identifier, PaneResize>, 4> paneResizes {{
        { map::CommandId::reducePaneWidth, Id::width, &TabView::reducePane },
        { map::CommandId::reducePaneHeight, Id::height, &TabView::reducePane },
        { map::CommandId::expandPaneWidth, Id::width, &TabView::expandPane },
        { map::CommandId::expandPaneHeight, Id::height, &TabView::expandPane },
    }};

    for (const auto& [actionId, axis, resize] : paneResizes)
    {
        commands.add (actionId,
                      [this, axis = axis, resize = resize] (const jam::CommandID&)
                      {
                          if (auto* tabView { getActiveTabView() }; tabView != nullptr)
                          {
                              const float step { jam::PropertyConvert::toFloat (config.getRowValue (jam::Identifier::toType (Id::display), Id::paneStep)) };
                              (tabView->*resize) (tabView->getFocusedChild(), axis, step);
                          }
                      });
    }
}

void ENDView::registerModeActions()
{
    static const std::array<std::tuple<jam::CommandID, void (EditorView::*) (int), int>, 5> paneModes {{
        { map::TextEditorCommandId::normal, &EditorView::setMode, map::EditorMode::normal },
        { map::CommandId::open, &EditorView::setMode, map::EditorMode::open },
        { map::TextEditorCommandId::visualCharacter, &EditorView::setVisualMode, map::VisualMode::character },
        { map::TextEditorCommandId::visualLine, &EditorView::setVisualMode, map::VisualMode::line },
        { map::TextEditorCommandId::visualBlock, &EditorView::setVisualMode, map::VisualMode::block },
    }};

    for (const auto& [actionId, setter, mode] : paneModes)
    {
        commands.add (actionId,
                      [this, setter = setter, mode = mode] (const jam::CommandID&)
                      {
                          if (auto* tabView { getActiveTabView() }; tabView != nullptr)
                              (tabView->getFocusedPane().*setter) (mode);
                      });
    }
}

void ENDView::registerSplitActions()
{
    static const std::array<std::pair<jam::CommandID, jam::Identifier>, 2> splitEdges {{
        { map::CommandId::splitHorizontal, Id::bottom },
        { map::CommandId::splitVertical, Id::right },
    }};

    for (const auto& [actionId, edge] : splitEdges)
    {
        commands.add (actionId,
                      [this, edge = edge] (const jam::CommandID&)
                      {
                          addPane (edge);
                      });
    }
}

void ENDView::registerLoadPluginActions()
{
    commands.add (map::CommandId::loadPlugin,
                  [this] (const jam::CommandID&)
                  {
                      if (auto* tabView { getActiveTabView() }; tabView != nullptr)
                          tabView->loadPlugin();
                  });
}

void ENDView::registerCloseActions()
{
    for (const jam::CommandID command : { map::CommandId::closeTerminal, map::CommandId::closePane, map::CommandId::closeTerminalPane })
    {
        commands.add (command,
                      [this] (const jam::CommandID& command)
                      {
                          if (auto* tabView { getActiveTabView() }; tabView != nullptr)
                              tabView->getFocusedPane().invoke (jam::CommandTarget::InvocationInfo { command }, false);
                      });
    }
}

void ENDView::registerActions()
{
    registerApplicationActions();
    registerTabActions();
    registerSplitActions();
    registerLoadPluginActions();
    registerCloseActions();
    registerJoinActions();
    registerSwapActions();
    registerResizeActions();
    registerModeActions();
#if JAM_USING_PROFILER
    registerProfilerActions();
#endif
}

void ENDView::registerGraphicsEvents()
{
    for (const auto& id : { jam::Identifier::toType (Id::backgroundOpacity), jam::Identifier::toType (Id::frameRate), jam::Identifier::toType (Id::backgroundResolution) })
        events.add (id, [this] (const jam::Identifier&, jam::Properties&) { setBackgroundParams(); });
}

void ENDView::registerMouseEvents()
{
    for (const auto& id : { jam::Identifier::toType (Id::enabled), jam::Identifier::toType (Id::imouse), jam::Identifier::toType (Id::orbit), jam::Identifier::toType (Id::reset) })
        events.add (id, [this] (const jam::Identifier&, jam::Properties&) { setMouseConfig(); });
}

void ENDView::registerEvents()
{
    registerGraphicsEvents();
    registerMouseEvents();

    events.add (jam::Identifier::toType (Id::keys), [this] (const jam::Identifier&, jam::Properties&) { commandManager->setKeyPresses (jam::TextEditor::getDefaultKeys(), config.getChildWithName (jam::Identifier::toType (Id::keys)), *editorMode); });
}

void ENDView::setBackground (std::unique_ptr<jam::VulkanShader> shader)
{
    background.setShader (std::move (shader),
                          jam::PropertyConvert::toFloat (config.getRowValue (jam::Identifier::toType (Id::graphics), Id::backgroundOpacity)),
                          jam::PropertyConvert::toFloat (config.getRowValue (jam::Identifier::toType (Id::graphics), Id::backgroundResolution)),
                          jam::PropertyConvert::toInt (config.getRowValue (jam::Identifier::toType (Id::graphics), Id::frameRate)));
}

void ENDView::setBackgroundParams()
{
    background.setParams (jam::PropertyConvert::toFloat (config.getRowValue (jam::Identifier::toType (Id::graphics), Id::backgroundOpacity)),
                          jam::PropertyConvert::toFloat (config.getRowValue (jam::Identifier::toType (Id::graphics), Id::backgroundResolution)),
                          jam::PropertyConvert::toInt (config.getRowValue (jam::Identifier::toType (Id::graphics), Id::frameRate)));
}

void ENDView::setMouseConfig()
{
    const auto mouseRow { jam::Identifier::toType (Id::mouse) };
    const auto getMouseButton { [this, &mouseRow] (const jam::Identifier& id)
    {
        return static_cast<map::MouseButton::value> (mouseButton->get (
            jam::Strings::getView (jam::PropertyConvert::toString (config.getRowValue (mouseRow, id)))));
    } };

    const bool enabled { jam::PropertyConvert::toBool (config.getRowValue (mouseRow, Id::enabled)) };
    background.setMouseConfig (enabled, getMouseButton (Id::imouse), getMouseButton (Id::orbit), getMouseButton (Id::reset));
}
