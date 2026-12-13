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

    createAndAttachParameters();

    config.addListener (this);
    model.getProperties().addListener (this);

    jam::MessageManager::callAsync (
        [uuid = getUUID()]
        {
            if (auto* view { dynamic_cast<ENDView*> (jam::Component::findByUUID (uuid)) }; view != nullptr)
            {
                view->setMouseConfig();

                view->addSessions();
                view->commandManager->setKeyPresses (view->getKeys(), *view->editorMode);
            }
        });
}

jam::Properties ENDView::getKeys() const
{
    jam::Properties keys (config.getChildWithName (jam::Identifier::toType (Id::keys)).createCopy());
    const auto defaultKeys (jam::TextEditor::getDefaultKeys());
    const auto normalName { map::CommandId::getInstance()->get (map::CommandId::normal) };
    const auto prefixName { map::CommandId::getInstance()->get (map::CommandId::prefix) };

    for (int index { 0 }; index < defaultKeys.getNumChildren(); ++index)
    {
        const auto row { defaultKeys.getChild (index) };

        if (not row.hasType (normalName) and not row.hasType (prefixName))
            keys.appendChild (row.createCopy(), nullptr);
    }

    return keys;
}

ENDView::~ENDView()
{
    model.getProperties().removeListener (this);
    config.removeListener (this);
    commandManager->setFirstCommandTarget (nullptr);
}

void ENDView::resized()
{
    setViewState (jam::Size<int16_t> (getWidth(), getHeight()));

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
    const auto key { ConfigModel::getEventKey (events, tree, jam::Identifier { property }) };

    if (events.contains (key))
        events.get (key, tree);
}

juce::ApplicationCommandTarget* ENDView::getNextCommandTarget()
{
    return getActiveTabView();
}

void ENDView::getAllCommands (juce::Array<juce::CommandID>& commands)
{
    jam::CommandManager::addCommands (commands, *commandId);
}

void ENDView::getCommandInfo (juce::CommandID commandID, juce::ApplicationCommandInfo& result)
{
    jam::CommandManager::setInfo (result, jam::Strings::getView (commandId->get (commandID).toString()));
}

bool ENDView::perform (const InvocationInfo& info)
{
    const auto isPerformed { commands.contains (info.commandID) };

    if (isPerformed)
        commands.get (info.commandID);

    return isPerformed;
}

void ENDView::createAndAttachParameters()
{
    const auto windowSize { config.getRowValue (jam::Identifier::toType (Id::display), Id::size) };
    const auto* sizeItems { std::get_if<jam::Strings> (&windowSize) };
    EXPECT (sizeItems != nullptr and sizeItems->size() >= 2);
    const int width { sizeItems->at (0).getIntValue() };
    const int height { sizeItems->at (1).getIntValue() };

    getProperties().setProperty (Id::size, jam::PropertyValue { jam::Size<int16_t> (width, height).toInt() }, nullptr);

    messageOverlay.registerParameters (model);

    setSize (width, height);
}

void ENDView::setViewState (jam::Size<int16_t> size)
{
    getProperties().setProperty (Id::size, jam::PropertyValue { size.toInt() }, nullptr);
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
                  [] (const juce::CommandID&)
                  {
                      jam::MessageManager::callAsync ([]
                      {
                          juce::JUCEApplication::getInstance()->systemRequestedQuit();
                      });
                  });

    commands.add (map::CommandId::reload,
                  [this] (const juce::CommandID&)
                  {
                      config.loadFromPath();
                  });
}

void ENDView::registerTabActions()
{
    commands.add (map::CommandId::newTab,
                  [this] (const juce::CommandID&)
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
                  [this] (const juce::CommandID&)
                  {
                      if (auto* sessionView { getActiveSessionView() }; sessionView != nullptr)
                          sessionView->nextTab();
                  });

    commands.add (map::CommandId::prevTab,
                  [this] (const juce::CommandID&)
                  {
                      if (auto* sessionView { getActiveSessionView() }; sessionView != nullptr)
                          sessionView->prevTab();
                  });
}

#if JAM_USING_PROFILER
void ENDView::registerProfilerActions()
{
    const auto manifestFile { Nexus::getManifestFile() };

    if (const auto document { jam::ConfigDocument::parse (jam::String { manifestFile.loadFileAsString() }, jam::String { manifestFile.getFullPathName() }) }; document != nullptr)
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
                      [this, direction = direction] (const juce::CommandID&)
                      {
                          if (auto* tabView { getActiveTabView() }; tabView != nullptr)
                              tabView->join (direction);
                      });
    }
}

void ENDView::registerSwapActions()
{
    static const std::array<std::pair<juce::CommandID, jam::Identifier>, 4> swapDirections {{
        { map::CommandId::swapLeft, Id::left },
        { map::CommandId::swapDown, Id::bottom },
        { map::CommandId::swapUp, Id::top },
        { map::CommandId::swapRight, Id::right },
    }};

    for (const auto& [actionId, direction] : swapDirections)
    {
        commands.add (actionId,
                      [this, direction = direction] (const juce::CommandID&)
                      {
                          if (auto* tabView { getActiveTabView() }; tabView != nullptr)
                              tabView->swap (direction);
                      });
    }
}

void ENDView::registerResizeActions()
{
    static const std::array<std::tuple<juce::CommandID, jam::Identifier, PaneResize>, 4> paneResizes {{
        { map::CommandId::reducePaneWidth, Id::width, &TabView::reducePane },
        { map::CommandId::reducePaneHeight, Id::height, &TabView::reducePane },
        { map::CommandId::expandPaneWidth, Id::width, &TabView::expandPane },
        { map::CommandId::expandPaneHeight, Id::height, &TabView::expandPane },
    }};

    for (const auto& [actionId, axis, resize] : paneResizes)
    {
        commands.add (actionId,
                      [this, axis = axis, resize = resize] (const juce::CommandID&)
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
    static const std::array<std::pair<juce::CommandID, int>, 2> paneModes {{
        { map::CommandId::normal, map::EditorMode::normal },
        { map::CommandId::open, map::EditorMode::open },
    }};

    for (const auto& [actionId, mode] : paneModes)
    {
        commands.add (actionId,
                      [this, mode = mode] (const juce::CommandID&)
                      {
                          if (auto* tabView { getActiveTabView() }; tabView != nullptr)
                              tabView->getFocusedPane().setMode (mode);
                      });
    }
}

void ENDView::registerSplitActions()
{
    static const std::array<std::pair<juce::CommandID, jam::Identifier>, 2> splitEdges {{
        { map::CommandId::splitHorizontal, Id::bottom },
        { map::CommandId::splitVertical, Id::right },
    }};

    for (const auto& [actionId, edge] : splitEdges)
    {
        commands.add (actionId,
                      [this, edge = edge] (const juce::CommandID&)
                      {
                          addPane (edge);
                      });
    }
}

void ENDView::registerLoadPluginActions()
{
    commands.add (map::CommandId::loadPlugin,
                  [this] (const juce::CommandID&)
                  {
                      if (auto* tabView { getActiveTabView() }; tabView != nullptr)
                          tabView->loadPlugin();
                  });
}

void ENDView::registerCloseActions()
{
    for (const juce::CommandID command : { map::CommandId::closeTerminal, map::CommandId::closePane, map::CommandId::closeTerminalPane })
    {
        commands.add (command,
                      [this] (const juce::CommandID& command)
                      {
                          if (auto* tabView { getActiveTabView() }; tabView != nullptr)
                              tabView->getFocusedPane().invokeDirectly (command, false);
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

    events.add (jam::Identifier::toType (Id::keys), [this] (const jam::Identifier&, jam::Properties&) { commandManager->setKeyPresses (getKeys(), *editorMode); });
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
