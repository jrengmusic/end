#include "plugins/Session.h"

Session::Session (const jam::Model& row,
                  ENDModel& newModel,
                  jam::Model newSessionsState,
                  juce::AudioProcessorGraph& newGraph,
                  juce::AudioProcessorGraph::NodeID newAudioInputId,
                  juce::AudioProcessorGraph::NodeID newAudioOutputId,
                  juce::AudioProcessorGraph::NodeID newMidiInputId,
                  juce::AudioPluginFormatManager& newFormatManager,
                  juce::KnownPluginList& newKnownPluginList)
    : state (row),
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
    loadPlugins (state);
}

Session::~Session()
{
    sessionsState.removeListener (this);
}

juce::AudioPluginInstance& Session::getPlugin (jam::UUID uuid) { return static_cast<juce::AudioPluginInstance&> (*graph.getNodeForId (plugins.at (uuid))->getProcessor()); }

bool Session::contains (jam::UUID uuid) const { return plugins.contains (uuid); }

jam::Model Session::getTerminal (const jam::Model& paneRow)
{
    return paneRow.getChildWithName (jam::Identifier::toType (Id::plugin)).getChild (0).getChildWithName (jam::Identifier::toType (Id::terminal));
}

juce::AudioPluginFormat* Session::getPluginFormat (const juce::AudioPluginFormatManager& formatManager, const juce::File& file)
{
    const auto formats (formatManager.getFormats());
    const auto pluginFormat { std::find_if (formats.begin(), formats.end(), [&file] (juce::AudioPluginFormat* format)
    {
        return format->fileMightContainThisPluginType (file.getFullPathName());
    }) };

    if (pluginFormat != formats.end()) return *pluginFormat;
    return nullptr;
}

juce::AudioPluginFormat* Session::getPluginFormat (const juce::File& file) const
{
    return getPluginFormat (formatManager, file);
}

void Session::registerEvents()
{
    events.add (Id::plugin, [this] (const jam::Identifier&, jam::Model& tree)
    {
        if (tree.hasType (jam::Identifier::toType (Id::pane)) and tree.isAChildOf (state))
        {
            const jam::UUID uuid { jam::PropertyConvert::toInt64 (tree.getProperty (Id::uuid)) };

            removePlugin (uuid);
            tree.removeProperty (Id::name, nullptr);
            tree.removeChild (tree.getChildWithName (jam::Identifier::toType (Id::plugin)), nullptr);
            loadPlugin (tree);
        }
    });

    events.add (Id::focus, [this] (const jam::Identifier&, jam::Model tree)
    {
        if (tree.hasType (jam::Identifier::toType (Id::pane)) and tree.isAChildOf (state))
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

    events.add (Id::cwd, [this] (const jam::Identifier&, jam::Model& tree)
    {
        if (tree.hasType (jam::Identifier::toType (Id::terminal)) and tree.isAChildOf (state))
        {
            const auto paneRow { tree.getParent().getParent().getParent() };

            if (jam::PropertyConvert::toBool (paneRow.getProperty (Id::focus)))
                sessionsState.setProperty (Id::cwd, tree.getProperty (Id::cwd), nullptr);
        }
    });
}

void Session::valueTreePropertyChanged (jam::Model& tree, const jam::Identifier& property)
{
    const jam::Identifier propertyId { property };
    if (events.contains (propertyId))
        events.get (propertyId, tree);
}

void Session::loadPlugin (const jam::Model& paneRow)
{
#if JAM_USING_PROFILER
    const jam::Profiler::Zone zone { Id::sessionPlugin };
#endif
    const juce::File file { jam::PropertyConvert::toString (paneRow.getProperty (Id::plugin)).toJuceString() };
    auto* format { getPluginFormat (file) };

    if (format != nullptr)
    {
        juce::OwnedArray<juce::PluginDescription> typesFound;
        knownPluginList.scanAndAddFile (file.getFullPathName(), true, typesFound, *format);

        if (not typesFound.isEmpty())
        {
            formatManager.createPluginInstanceAsync (*typesFound.getFirst(), graph.getSampleRate(), graph.getBlockSize(),
                                                     [this, paneRow, file] (std::unique_ptr<juce::AudioPluginInstance> instance, const juce::String& error)
            {
                if (instance == nullptr)
                    model.setMessage (jam::String { file.getFullPathName() } + Id::diagnosticSeparator + jam::Strings::getView (error));
                else if (const jam::UUID uuid { jam::PropertyConvert::toInt64 (paneRow.getProperty (Id::uuid)) }; paneRow.isAChildOf (state)
                         and juce::File { jam::PropertyConvert::toString (paneRow.getProperty (Id::plugin)).toJuceString() } == file and not plugins.contains (uuid))
                    addPlugin (paneRow, std::move (instance));
            });
        }
        else
        {
            model.setMessage (jam::Strings::getView (file.getFullPathName()));
        }
    }
}

void Session::loadPlugins (const jam::Model& row)
{
    for (const auto child : row)
    {
        if (child.hasType (jam::Identifier::toType (Id::pane)) and child.hasProperty (Id::plugin))
            loadPlugin (child);

        loadPlugins (child);
    }
}

void Session::addPlugin (jam::Model paneRow, std::unique_ptr<juce::AudioPluginInstance> instance)
{
#if JAM_USING_PROFILER
    const jam::Profiler::Zone zone { Id::graphNode };
#endif
    const jam::UUID uuid { jam::PropertyConvert::toInt64 (paneRow.getProperty (Id::uuid)) };
    instance->enableAllBuses();

    if (paneRow.hasProperty (Id::state))
    {
        const auto stateProp { paneRow.getProperty (Id::state) };
        const auto* savedState { std::get_if<jam::MemoryBlock> (&stateProp) };
        assert (savedState != nullptr);

        if (savedState != nullptr)
            instance->setStateInformation (savedState->getData(), static_cast<int> (savedState->getSize()));

        paneRow.removeProperty (Id::state, nullptr);
    }

    auto plugin { graph.addNode (std::move (instance)) };
    assert (plugin != nullptr);

    const auto [entry, inserted] { plugins.try_emplace (uuid, plugin->nodeID) };
    assert (inserted);

    addConnections (plugin->nodeID);

    auto& processor { getPlugin (uuid) };

    juce::MemoryBlock block;

    if (auto* client { processor.getVSTClient() }; client != nullptr and client->getChunkData (block, false))
    {
        const auto chunk { jam::Model::readFromData (block.getData(), block.getSize()) };

        if (chunk.hasProperty (Id::uuid))
        {
            jam::Model held { chunk.getType() };
            held.setProperty (Id::uuid, chunk.getProperty (Id::uuid), nullptr);
            paneRow.getOrCreateChildWithName (jam::Identifier::toType (Id::plugin), nullptr).appendChild (held, nullptr);
        }
    }

    paneRow.setProperty (Id::name, jam::PropertyValue { jam::String { processor.getName() } }, nullptr);
}

void Session::addConnections (juce::AudioProcessorGraph::NodeID pluginId)
{
    auto* processor { graph.getNodeForId (pluginId)->getProcessor() };
    const auto inputChannels { std::min (processor->getTotalNumInputChannels(),
                                         graph.getNodeForId (audioInputId)->getProcessor()->getTotalNumOutputChannels()) };
    const auto outputChannels { std::min (processor->getTotalNumOutputChannels(),
                                          graph.getNodeForId (audioOutputId)->getProcessor()->getTotalNumInputChannels()) };

    for (int channel { 0 }; channel < inputChannels; ++channel)
        graph.addConnection ({ { audioInputId, channel }, { pluginId, channel } });

    for (int channel { 0 }; channel < outputChannels; ++channel)
        graph.addConnection ({ { pluginId, channel }, { audioOutputId, channel } });

    if (processor->acceptsMidi())
        graph.addConnection ({ { midiInputId, juce::AudioProcessorGraph::midiChannelIndex },
                               { pluginId, juce::AudioProcessorGraph::midiChannelIndex } });
}

void Session::removePlugin (jam::UUID uuid)
{
    if (plugins.contains (uuid))
    {
        graph.removeNode (plugins.at (uuid));
        plugins.erase (uuid);
    }
}

void Session::setPluginStates (jam::Model sessions) const
{
    for (const auto& [uuid, nodeId] : plugins)
    {
        auto paneRow { jam::Model::getChildWithUUID (sessions, uuid) };
        assert (paneRow.isValid());

        if (paneRow.isValid())
        {
            juce::MemoryBlock block;
            graph.getNodeForId (nodeId)->getProcessor()->getStateInformation (block);

            paneRow.setProperty (Id::state, jam::PropertyValue { jam::MemoryBlock { block.getData(), block.getSize() } }, nullptr);
            paneRow.removeChild (paneRow.getChildWithName (jam::Identifier::toType (Id::plugin)), nullptr);
            paneRow.removeProperty (Id::name, nullptr);
        }
    }
}
