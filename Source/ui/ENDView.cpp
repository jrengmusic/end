#include "ui/ENDView.h"

ENDView::ENDView()
    : jam::Model::Component<ENDView> (ENDModel::getInstance()->getChildWithName (jam::Identifier::toType (Id::window)))
    , messageOverlay (model.getChildWithName (jam::Identifier::toType (Id::overlay)), [] { return ENDLookAndFeel::getInstance()->getOverlayFont(); })
{
    setOpaque (false);

    registerActions();
    registerEvents();

    commandManager->registerAllCommandsForTarget (this);
    commandManager->setFirstCommandTarget (this);

    addAndMakeVisible (background);
    addMouseListener (&background, true);

    createAndAttachParameters();

    config.addListener (this);
    model.addListener (this);

    juce::MessageManager::callAsync (
        [this]
        {
            setMouseConfig();

            addSessions();
            commandManager->setKeyPresses (config.getChildWithName (jam::Identifier::toType (Id::keys)));
        });
}

ENDView::~ENDView()
{
    model.removeListener (this);
    config.removeListener (this);
    commandManager->setFirstCommandTarget (nullptr);
}

void ENDView::resized()
{
    setViewState (jam::Size<int16_t> (getWidth(), getHeight()));

    background.setBounds (getLocalBounds());

    if (auto* peer { getPeer() })
    {
        if (not messageOverlay.isOnDesktop())
            messageOverlay.addToDesktop (juce::ComponentPeer::windowIgnoresMouseClicks | juce::ComponentPeer::windowIgnoresKeyPresses, peer->getNativeHandle());

        messageOverlay.setBounds (peer->getAreaCoveredBy (*this));
    }

    if (auto* sessionView { getActiveSessionView() })
        sessionView->setBounds (getLocalBounds());
}

bool ENDView::keyPressed (const juce::KeyPress& key, juce::Component*)
{
    return commandManager->invokeKey (key, state, false);
}

void ENDView::valueTreePropertyChanged (juce::ValueTree& tree, const juce::Identifier& property)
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
    const int width { windowSize[0] };
    const int height { windowSize[1] };

    //==============================================================================
    model.createAndAddParameter<jam::Parameter<int>> (
        state, Id::size, jam::Size<int16_t> (width, height).toInt());

    messageOverlay.registerParameters (model);

    //==============================================================================
    setSize (width, height);
}

void ENDView::setViewState (jam::Size<int16_t> size)
{
    state.setProperty (Id::size.toJuceIdentifier(), size.toInt(), nullptr);
}

SessionView* ENDView::getActiveSessionView() const noexcept
{
    auto* focusedSessionParameter { model.getParameter<jam::Parameter<int64_t>> (
        jam::Identifier::toType (Id::sessions), Id::focusedSession) };
    jassert (focusedSessionParameter != nullptr);

    const jam::UUID sessionUuid { focusedSessionParameter->getValue() };

    return sessions.contains (sessionUuid) ? sessions.at (sessionUuid).get() : nullptr;
}

TabView* ENDView::getActiveTabView() const noexcept
{
    if (auto* sessionView { getActiveSessionView() })
        return sessionView->getActiveTabView();

    return nullptr;
}

void ENDView::addSessions()
{
    const auto sessionsTree { model.getChildWithName (jam::Identifier::toType (Id::sessions)) };

    if (sessionsTree.getNumChildren() == 0)
        nexus.createSession();

    for (auto row : sessionsTree)
        addSessionView (nexus.getSession (jam::UUID { row.getProperty (Id::id.toJuceIdentifier()) }));

    if (getActiveTabView() == nullptr)
        commandManager->invokeDirectly (map::CommandId::newTab, false);
}

void ENDView::addSessionView (Session& session)
{
    const jam::UUID sessionUuid { static_cast<int64_t> (session.state.getProperty (Id::id.toJuceIdentifier())) };

    auto [entry, inserted] = sessions.try_emplace (
        sessionUuid, std::make_unique<SessionView> (model, session.state));
    jassert (inserted);
    auto& [key, sessionView] = *entry;

    addAndMakeVisible (*sessionView);
    attachments.try_emplace (sessionUuid,
                             std::make_unique<jam::Model::Attachment> (*sessionView));
    sessionView->getValueTree().setProperty (Id::focus.toJuceIdentifier(), sessionView.get() == getActiveSessionView() ? 1 : 0, nullptr);
    resized();
}

void ENDView::addPane (const jam::Identifier& edge)
{
#if JAM_USING_PROFILER
    const jam::Profiler::Zone zone { Id::newPane };
    panePrompt.emplace (Id::panePrompt);
#endif
    if (auto* tabView { getActiveTabView() })
        tabView->addPane (edge);
}

void ENDView::registerApplicationActions()
{
    commands.add (map::CommandId::quit,
                  [] (const juce::CommandID&)
                  {
                      juce::JUCEApplication::getInstance()->systemRequestedQuit();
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
                      if (auto* sessionView { getActiveSessionView() })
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
                      if (auto* sessionView { getActiveSessionView() })
                          sessionView->nextTab();
                  });

    commands.add (map::CommandId::prevTab,
                  [this] (const juce::CommandID&)
                  {
                      if (auto* sessionView { getActiveSessionView() })
                          sessionView->prevTab();
                  });
}

#if JAM_USING_PROFILER
void ENDView::registerProfilerActions()
{
    const auto manifestFile { Nexus::getManifestFile() };

    if (const auto document { jam::ConfigDocument::parse (jam::String { manifestFile.loadFileAsString() }, jam::String { manifestFile.getFullPathName() }) }; document != nullptr)
    {
        const auto manifest { document->getValueTree (Id::manifest) };
        const auto profilerTable { manifest.getChildWithName (jam::Identifier::toType (Id::profiler).toJuceIdentifier()) };
        const int panes { static_cast<int> (profilerTable[jam::Identifier::toType (Id::panes).toJuceIdentifier()]) };

        panePrompt.emplace (Id::panePrompt);

        nexus.onPromptPainted = [this, panes]
        {
            panePrompt.reset();

            if (auto* tabView { getActiveTabView() })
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
                          if (auto* tabView { getActiveTabView() })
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
                          if (auto* tabView { getActiveTabView() })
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
                          if (auto* tabView { getActiveTabView() })
                          {
                              const float step { config.getRowValue (jam::Identifier::toType (Id::display), Id::paneStep) };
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
                          if (auto* tabView { getActiveTabView() })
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
                      if (auto* tabView { getActiveTabView() })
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
                          if (auto* tabView { getActiveTabView() })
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
        events.add (id, [this] (const jam::Identifier&, juce::ValueTree&) { setBackgroundParams(); });
}

void ENDView::registerMouseEvents()
{
    for (const auto& id : { jam::Identifier::toType (Id::enabled), jam::Identifier::toType (Id::imouse), jam::Identifier::toType (Id::orbit), jam::Identifier::toType (Id::reset) })
        events.add (id, [this] (const jam::Identifier&, juce::ValueTree&) { setMouseConfig(); });
}

void ENDView::registerEvents()
{
    registerGraphicsEvents();
    registerMouseEvents();

    events.add (jam::Identifier::toType (Id::keys), [this] (const jam::Identifier&, juce::ValueTree& tree) { commandManager->setKeyPresses (tree.getParent()); });
}

void ENDView::setBackground (std::unique_ptr<jam::VulkanShader> shader)
{
    background.setShader (std::move (shader),
                          static_cast<float> (config.getRowValue (jam::Identifier::toType (Id::graphics), Id::backgroundOpacity)),
                          static_cast<float> (config.getRowValue (jam::Identifier::toType (Id::graphics), Id::backgroundResolution)),
                          static_cast<int> (config.getRowValue (jam::Identifier::toType (Id::graphics), Id::frameRate)));
}

void ENDView::setBackgroundParams()
{
    background.setParams (static_cast<float> (config.getRowValue (jam::Identifier::toType (Id::graphics), Id::backgroundOpacity)),
                          static_cast<float> (config.getRowValue (jam::Identifier::toType (Id::graphics), Id::backgroundResolution)),
                          static_cast<int> (config.getRowValue (jam::Identifier::toType (Id::graphics), Id::frameRate)));
}

void ENDView::setMouseConfig()
{
    const bool enabled { config.getRowValue (jam::Identifier::toType (Id::mouse), Id::enabled) };
    const auto imouseButton { static_cast<map::MouseButton::value> (map::MouseButton::getInstance()->get (
        jam::Strings::getView (config.getRowValue (jam::Identifier::toType (Id::mouse), Id::imouse).toString()))) };
    const auto orbitButton { static_cast<map::MouseButton::value> (map::MouseButton::getInstance()->get (
        jam::Strings::getView (config.getRowValue (jam::Identifier::toType (Id::mouse), Id::orbit).toString()))) };
    const auto resetButton { static_cast<map::MouseButton::value> (map::MouseButton::getInstance()->get (
        jam::Strings::getView (config.getRowValue (jam::Identifier::toType (Id::mouse), Id::reset).toString()))) };

    background.setMouseConfig (enabled, imouseButton, orbitButton, resetButton);
}
