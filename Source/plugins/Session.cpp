#include "plugins/Session.h"

Session::Session (const jam::Properties& row,
                  ENDModel& newModel,
                  jam::Properties newSessionsState,
                  jam::AudioProcessorGraph& newGraph,
                  jam::AudioProcessorGraph::NodeID newAudioInputId,
                  jam::AudioProcessorGraph::NodeID newAudioOutputId,
                  jam::AudioProcessorGraph::NodeID newMidiInputId,
                  jam::AudioPluginFormatManager& newFormatManager,
                  jam::KnownPluginList& newKnownPluginList)
    : properties (row),
      sessionsState (newSessionsState),
      model (newModel),
      graph (newGraph),
      audioInputId (newAudioInputId),
      audioOutputId (newAudioOutputId),
      midiInputId (newMidiInputId),
      formatManager (newFormatManager),
      knownPluginList (newKnownPluginList)
{
    registerEvents();
    sessionsState.addListener (this);
    loadPlugins (properties);
}

Session::~Session()
{
    sessionsState.removeListener (this);
}

jam::AudioPluginInstance& Session::getPlugin (jam::UUID uuid)
{
    return static_cast<jam::AudioPluginInstance&> (*graph.getNodeForId (plugins.at (uuid))->getProcessor());
}

bool Session::contains (jam::UUID uuid) const
{
    return plugins.contains (uuid);
}

jam::Properties Session::getProperties() const noexcept
{
    return properties;
}

jam::Properties Session::getTerminal (const jam::Properties& paneRow)
{
    return paneRow.getChildWithName (jam::Identifier::toType (Id::plugin)).getChild (0).getChildWithName (jam::Identifier::toType (Id::terminal));
}

jam::AudioPluginFormat* Session::getPluginFormat (const jam::File& file) const
{
    for (const auto& format : formatManager.getFormats())
    {
        if (format->fileMightContainThisPluginType (file.getFullPathName())) return format.get();
    }

    return nullptr;
}

void Session::registerEvents()
{
    events.add (Id::plugin, [this] (const jam::Identifier&, jam::Properties& tree)
    {
        if (tree.hasType (jam::Identifier::toType (Id::pane)) and tree.isAChildOf (properties))
        {
            const jam::UUID uuid { jam::PropertyConvert::toInt64 (tree.getProperty (Id::uuid)) };

            removePlugin (uuid);
            tree.removeProperty (Id::name, nullptr);
            tree.removeChild (tree.getChildWithName (jam::Identifier::toType (Id::plugin)), nullptr);
            loadPlugin (tree);
        }
    });

    events.add (Id::focus, [this] (const jam::Identifier&, jam::Properties& tree)
    {
        if (tree.hasType (jam::Identifier::toType (Id::pane)) and tree.isAChildOf (properties))
        {
            auto terminal { getTerminal (tree) };

            if (terminal.isValid())
            {
                terminal.setProperty (Id::focus, tree.getProperty (Id::focus), nullptr);

                if (jam::PropertyConvert::toBool (tree.getProperty (Id::focus)))
                    sessionsState.setProperty (Id::cwd, terminal.getProperty (Id::cwd), nullptr);
            }
        }
    });

    events.add (Id::cwd, [this] (const jam::Identifier&, jam::Properties& tree)
    {
        if (tree.hasType (jam::Identifier::toType (Id::terminal)) and tree.isAChildOf (properties))
        {
            const auto paneRow { tree.getParent().getParent().getParent() };

            if (jam::PropertyConvert::toBool (paneRow.getProperty (Id::focus)))
                sessionsState.setProperty (Id::cwd, tree.getProperty (Id::cwd), nullptr);
        }
    });
}

void Session::propertyChanged (jam::Properties& tree, const jam::Identifier& property)
{
    if (events.contains (property))
        events.get (property, tree);
}

void Session::loadPlugin (const jam::Properties& paneRow)
{
#if JAM_USING_PROFILER
    const jam::Profiler::Zone zone { Id::sessionPlugin };
#endif
    const jam::File file { jam::Strings::getView (jam::PropertyConvert::toString (paneRow.getProperty (Id::plugin))) };
    auto* format { getPluginFormat (file) };

    if (format != nullptr)
    {
        const auto& path { file.getFullPathName() };
        const auto known { knownPluginList.getTypeForFile (path) };
        knownPluginList.scanAndAddFile (path, known.has_value() and not format->pluginNeedsRescanning (*known), *format);

        if (const auto description { knownPluginList.getTypeForFile (path) })
        {
            formatManager.createPluginInstanceAsync (*description, graph.getSampleRate(), graph.getBlockSize(),
                                                     [this, paneRow, file] (jam::AudioPluginFormat::InstanceResult result)
            {
                if (result.instance == nullptr)
                    model.setMessage (file.getFullPathName() + Id::diagnosticSeparator + result.errorMessage);
                else if (const jam::UUID uuid { jam::PropertyConvert::toInt64 (paneRow.getProperty (Id::uuid)) }; paneRow.isAChildOf (properties)
                         and jam::File { jam::Strings::getView (jam::PropertyConvert::toString (paneRow.getProperty (Id::plugin))) } == file and not plugins.contains (uuid))
                    addPlugin (paneRow, std::move (result.instance));
            });
        }
        else
        {
            model.setMessage (path);
        }
    }
}

void Session::loadPlugins (const jam::Properties& row)
{
    for (const auto child : row)
    {
        if (child.hasType (jam::Identifier::toType (Id::pane)) and child.hasProperty (Id::plugin))
            loadPlugin (child);

        loadPlugins (child);
    }
}

void Session::addPlugin (jam::Properties paneRow, std::unique_ptr<jam::AudioPluginInstance> instance)
{
#if JAM_USING_PROFILER
    const jam::Profiler::Zone zone { Id::graphNode };
#endif
    const jam::UUID uuid { jam::PropertyConvert::toInt64 (paneRow.getProperty (Id::uuid)) };

    if (paneRow.hasProperty (Id::state))
    {
        const auto stateProperty { paneRow.getProperty (Id::state) };
        const auto* savedState { std::get_if<std::shared_ptr<const jam::MemoryBlock>> (&stateProperty) };
        EXPECT (savedState != nullptr and *savedState != nullptr);
        EXPECT ((*savedState)->getSize() <= static_cast<size_t> (std::numeric_limits<int>::max()));
        instance->setStateInformation ((*savedState)->getData(), static_cast<int> ((*savedState)->getSize()));

        paneRow.removeProperty (Id::state, nullptr);
    }

    auto plugin { graph.addNode (std::move (instance)) };
    EXPECT (plugin != nullptr);

    const auto [entry, inserted] { plugins.try_emplace (uuid, plugin->nodeID) };
    EXPECT (inserted);

    addConnections (plugin->nodeID);

    auto& processor { getPlugin (uuid) };

    const auto block (processor.getStateInformation());
    const auto chunk { jam::Properties::readFromData (block.getData(), block.getSize()) };

    if (chunk.isValid() and chunk.hasProperty (Id::uuid))
    {
        jam::Properties held { chunk.getType() };
        held.setProperty (Id::uuid, chunk.getProperty (Id::uuid), nullptr);
        paneRow.getOrCreateChildWithName (jam::Identifier::toType (Id::plugin), nullptr).appendChild (held, nullptr);
    }

    paneRow.setProperty (Id::name, jam::PropertyValue { jam::String { processor.getName() } }, nullptr);
}

void Session::addConnections (jam::AudioProcessorGraph::NodeID pluginId)
{
    auto* processor { graph.getNodeForId (pluginId)->getProcessor() };
    const auto inputChannels { jam::Utilities::findMinimum (processor->getTotalNumInputChannels(),
                                                            graph.getNodeForId (audioInputId)->getProcessor()->getTotalNumOutputChannels()) };
    const auto outputChannels { jam::Utilities::findMinimum (processor->getTotalNumOutputChannels(),
                                                             graph.getNodeForId (audioOutputId)->getProcessor()->getTotalNumInputChannels()) };

    for (int channel { 0 }; channel < inputChannels; ++channel)
        graph.addConnection ({ { audioInputId, channel }, { pluginId, channel } });

    for (int channel { 0 }; channel < outputChannels; ++channel)
        graph.addConnection ({ { pluginId, channel }, { audioOutputId, channel } });

    if (processor->acceptsMidi())
        graph.addConnection ({ { midiInputId, jam::AudioProcessorGraph::midiChannelIndex },
                               { pluginId, jam::AudioProcessorGraph::midiChannelIndex } });
}

void Session::removePlugin (jam::UUID uuid)
{
    if (plugins.contains (uuid))
    {
        graph.removeNode (plugins.at (uuid));
        plugins.erase (uuid);
    }
}

void Session::setPluginStates (jam::Properties sessions) const
{
    for (const auto& [uuid, nodeId] : plugins)
    {
        auto paneRow { jam::Properties::getChildWithUUID (sessions, uuid) };
        EXPECT (paneRow.isValid());

        if (paneRow.isValid())
        {
            paneRow.setProperty (Id::state,
                                 jam::PropertyValue { std::make_shared<const jam::MemoryBlock> (graph.getNodeForId (nodeId)->getProcessor()->getStateInformation()) },
                                 nullptr);
            paneRow.removeChild (paneRow.getChildWithName (jam::Identifier::toType (Id::plugin)), nullptr);
            paneRow.removeProperty (Id::name, nullptr);
        }
    }
}
