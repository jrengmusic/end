#include "plugins/Nexus.h"
#if JUCE_MAC
#include <AudioToolbox/AudioToolbox.h>
#endif

static const jam::ComponentPeer::HostContextFactory contextFactory { &jam::VulkanGraphicsEngine::createContextForHandle };

static void (* const peerDeletedCallback) (void*)
{
    [] (void* nativeHandle)
    {
        jam::VulkanGraphicsEngine::getInstance()->removePeer (nativeHandle);
    }
};

static bool (* const keyPressedCallback) (const jam::KeyPress&) { [] (const jam::KeyPress& key) -> bool
{
    auto state { ENDModel::getInstance()->getProperties().getChildWithName (jam::Identifier::toType (Id::window)) };

    return jam::SharedInstance<jam::CommandManager>::getInstance()->invokeKey (key, state, true);
} };

static void (* const mouseEventCallback) (juce::Point<float>, jam::ModifierKeys, juce::Time) { [] (juce::Point<float> position, jam::ModifierKeys modifiers, juce::Time time)
{
    auto& desktop { jam::Desktop::getInstance() };
    auto* componentAtPosition { desktop.findComponentAt (position.roundToInt()) };

    if (auto* component { componentAtPosition != nullptr ? componentAtPosition : jam::Component::findByUUID (desktop.getMouseInputSource().getComponentUnderMouse()) }; component != nullptr)
    {
        if (auto* peer { component->getPeer() }; peer != nullptr)
            desktop.getMouseInputSource().handleEvent (*peer, peer->globalToLocal (position), modifiers, time);
    }
} };

#if JAM_USING_PROFILER
static void (*promptPaintedCallback)()
{
    []
    {
        Nexus::getInstance()->onPromptPainted();
    }
};
static void (*manifestFileGetter) (char*, size_t)
{
    [] (char* hostFile, size_t numBytes)
    {
        Nexus::getManifestFile().getFullPathName().copyToUTF8 (hostFile, numBytes);
    }
};
#endif

static int (*serverPortGetter)()
{
    []
    {
        return Nexus::getInstance()->getServerPort();
    }
};
Nexus::Nexus()
    : jam::Thread (ProjectInfo::projectName),
      server (model.getProperties())
{
    registerExtensions();

    const bool isListening { server.beginWaitingForSocket (anyPort, jam::PropertiesConnection::loopbackAddress) };
    jam::ignoreUnused (isListening);
    EXPECT (isListening);

    model.getProperties().getOrCreateChildWithName (jam::Identifier::toType (Id::window), nullptr);

    auto sessionsTree { model.getProperties().getOrCreateChildWithName (jam::Identifier::toType (Id::sessions), nullptr) };
    sessionsTree.setProperty (Id::focusedSession, jam::PropertyValue { jam::UUID::none().value }, nullptr);
    {
#if JAM_USING_PROFILER
        const jam::Profiler::Zone zone { Id::nexusFormats };
#endif
        addFormats();
    }

    {
#if JAM_USING_PROFILER
        const jam::Profiler::Zone zone { Id::nexusDeviceTypes };
#endif
        deviceManager.getAvailableDeviceTypes();
    }

    player.setProcessor (&graph);
    audioInputId = graph.addNode (std::make_unique<juce::AudioProcessorGraph::AudioGraphIOProcessor> (
        juce::AudioProcessorGraph::AudioGraphIOProcessor::audioInputNode))->nodeID;
    audioOutputId = graph.addNode (std::make_unique<juce::AudioProcessorGraph::AudioGraphIOProcessor> (
        juce::AudioProcessorGraph::AudioGraphIOProcessor::audioOutputNode))->nodeID;
    midiInputId = graph.addNode (std::make_unique<juce::AudioProcessorGraph::AudioGraphIOProcessor> (
        juce::AudioProcessorGraph::AudioGraphIOProcessor::midiInputNode))->nodeID;

    {
#if JAM_USING_PROFILER
        const jam::Profiler::Zone zone { Id::nexusRegisterEVE };
#endif
        registerEVE();
    }

    startThread();
}

void Nexus::run()
{
#if JUCE_WINDOWS
    const jam::ScopedComInitialiser comInitialiser;
#endif
    {
#if JAM_USING_PROFILER
        const jam::Profiler::Zone zone { Id::nexusAudioDevice };
#endif
        deviceManager.initialiseWithDefaultDevices (2, 2);
    }

    triggerAsyncUpdate();
}

void Nexus::handleAsyncUpdate()
{
    deviceManager.addAudioCallback (&player);
}

void Nexus::registerExtensions()
{
    extensions.try_emplace (Id::enaxContextFactory, &contextFactory);
    extensions.try_emplace (Id::enaxPeerDeleted, &peerDeletedCallback);
    extensions.try_emplace (Id::enaxKeyPressed, &keyPressedCallback);
    extensions.try_emplace (Id::enaxMouseEvent, &mouseEventCallback);
    extensions.try_emplace (Id::enaxServerPort, &serverPortGetter);
#if JAM_USING_PROFILER
    extensions.try_emplace (Id::enaxPromptPainted, &promptPaintedCallback);
    extensions.try_emplace (Id::enaxManifestFile, &manifestFileGetter);
#endif
}

void Nexus::addFormats()
{
    juce::addDefaultFormatsToManager (formatManager);
    formatManager.addFormat (std::make_unique<jam::ClapPluginFormat> (
        extensions,
        jam::String { ProjectInfo::projectName },
        jam::String { ProjectInfo::companyName },
        jam::String { hostUrl },
        jam::String { ProjectInfo::versionString },
        jam::String { ConfigDirectory::Config::getPath (jam::Strings::getView (Id::plugins)).getFullPathName() }));
}

void Nexus::registerEVE()
{
    const auto eve { getOrCreatePlugin() };

    if (auto* format { Session::getPluginFormat (formatManager, eve) }; format != nullptr)
    {
        juce::PluginDescription description {};
        description.pluginFormatName = format->getName();
        description.fileOrIdentifier = eve.getFullPathName();
        description.lastFileModTime = eve.getLastModificationTime();
        knownPluginList.addType (description);
    }

#if JUCE_MAC
    if (eve.hasFileExtension (files::audioUnitExtension.toString().toJuceString()))
        registerAudioUnit (addBundle (eve));
#endif
}

void Nexus::addPluginModule (const juce::File& file)
{
    if (pluginModules.addIfNotAlreadyThere (jam::Strings::getView (file.getFullPathName())))
    {
#if JUCE_MAC
        addBundle (file);
#endif

#if JUCE_WINDOWS
        libraries.add (std::make_unique<juce::DynamicLibrary> (file.getFullPathName()));
#endif
    }
}

Nexus::~Nexus()
{
    stopThread (-1);
    deviceManager.removeAudioCallback (&player);
    player.setProcessor (nullptr);
}

Session& Nexus::createSession()
{
    jam::UUID sessionUuid;
    jam::Properties row { jam::Identifier::toType (Id::session) };
    row.setProperty (Id::uuid, jam::PropertyValue { sessionUuid.value }, nullptr);

    auto sessionsTree { model.getProperties().getChildWithName (jam::Identifier::toType (Id::sessions)) };
    auto [entry, inserted] {
        sessions.try_emplace (sessionUuid, std::make_unique<Session> (row, model, sessionsTree, graph, audioInputId, audioOutputId, midiInputId, formatManager, knownPluginList)) };
    EXPECT (inserted);
    auto& [key, session] { *entry };

    sessionsTree.appendChild (session->getProperties(), nullptr);

    if (jam::UUID { jam::PropertyConvert::toInt64 (sessionsTree.getProperty (Id::focusedSession)) } == jam::UUID::none())
        sessionsTree.setProperty (Id::focusedSession, jam::PropertyValue { sessionUuid.value }, nullptr);

    return *session;
}

Session& Nexus::getSession (jam::UUID sessionUuid) const
{
    return *sessions.at (sessionUuid);
}

Session& Nexus::getActiveSession() const
{
    const auto sessionsTree { model.getProperties().getChildWithName (jam::Identifier::toType (Id::sessions)) };
    const jam::UUID focused { jam::PropertyConvert::toInt64 (sessionsTree.getProperty (Id::focusedSession)) };
    EXPECT (focused != jam::UUID::none());

    return getSession (focused);
}

jam::Properties Nexus::getSessionsState() const
{
    auto saved { model.getProperties().getChildWithName (jam::Identifier::toType (Id::sessions)).createCopy() };

    for (const auto& [sessionUuid, session] : sessions)
        session->setPluginStates (saved);

    return saved;
}

void Nexus::setSessionsState (jam::Properties saved)
{
    EXPECT (saved.hasType (jam::Identifier::toType (Id::sessions)));

    if (saved.hasType (jam::Identifier::toType (Id::sessions)) and saved.getChild (0).hasProperty (Id::uuid))
    {
        auto sessionsTree { model.getProperties().getChildWithName (jam::Identifier::toType (Id::sessions)) };

        while (saved.getNumChildren() > 0)
        {
            auto row { saved.getChild (0) };
            saved.removeChild (0, nullptr);
            sessionsTree.appendChild (row, nullptr);

            const jam::UUID sessionUuid { jam::PropertyConvert::toInt64 (row.getProperty (Id::uuid)) };
            const auto [entry, inserted] { sessions.try_emplace (sessionUuid, std::make_unique<Session> (row, model, sessionsTree, graph, audioInputId, audioOutputId, midiInputId, formatManager, knownPluginList)) };
            EXPECT (inserted);
        }

        sessionsTree.setProperty (Id::cwd, saved.getProperty (Id::cwd), nullptr);
        sessionsTree.setProperty (Id::focusedSession, saved.getProperty (Id::focusedSession), nullptr);
    }
}

const void* Nexus::getExtension (const char* id) const
{
    if (auto found { extensions.find (std::string_view { id }) }; found != extensions.end())
    {
        const auto& [key, extension] { *found };
        return extension;
    }

    return nullptr;
}

int Nexus::getServerPort() const noexcept
{
    return server.getBoundPort();
}

#if JAM_USING_PROFILER
juce::File Nexus::getManifestFile()
{
    return juce::File::getCurrentWorkingDirectory().getChildFile (juce::JUCEApplicationBase::getCommandLineParameterArray().getReference (0));
}
#endif

juce::File Nexus::getOrCreatePlugin (const char* resourceName, const juce::File& pluginsDirectory, bool isOffloaded)
{
    int resourceSize { 0 };
    const char* resourceData { BinaryData::getNamedResource (resourceName, resourceSize) };
    juce::MemoryInputStream stream { resourceData, static_cast<size_t> (resourceSize), false };
    juce::ZipFile zip { stream };
    const auto plugin { pluginsDirectory.getChildFile (zip.getEntry (0)->filename) };

    if (isOffloaded and plugin.exists())
        return plugin;

    const auto unpacked { zip.uncompressTo (pluginsDirectory, true) };
    EXPECT (unpacked.wasOk());

    return unpacked.wasOk() ? plugin : juce::File {};
}

juce::File Nexus::getOrCreatePlugin()
{
    static const jam::String pluginsHash { CAST_PLUGINS_HASH };

    const auto pluginsDirectory { jam::File::getOrCreateDirectory (ConfigDirectory::Config::path, jam::Strings::getView (Id::plugins)) };
    const auto stamp { pluginsDirectory.getChildFile (files::pluginsStamp.toString().toJuceString()) };
    const auto isOffloaded { jam::String { stamp.loadFileAsString() }.compare (pluginsHash) == 0 };
    juce::File plugin;

    for (int resourceIndex { 0 }; resourceIndex < BinaryData::namedResourceListSize; ++resourceIndex)
    {
        const char* resourceName { BinaryData::namedResourceList[resourceIndex] };

        if (juce::File::createFileWithoutCheckingPath (BinaryData::getNamedResourceOriginalFilename (resourceName)).hasFileExtension (files::archiveExtension.toString().toJuceString()))
            plugin = getOrCreatePlugin (resourceName, pluginsDirectory, isOffloaded);
    }

    if (not isOffloaded and plugin.exists())
    {
        [[maybe_unused]] const bool isStamped { stamp.replaceWithText (pluginsHash.toJuceString()) };
        EXPECT (isStamped);
    }

    return plugin;
}

#if JUCE_MAC
static OSType getOSType (CFDictionaryRef entry, CFStringRef key)
{
    return juce::ByteOrder::bigEndianInt (
        juce::String::fromCFString (static_cast<CFStringRef> (CFDictionaryGetValue (entry, key))).toRawUTF8());
}

static void registerAudioComponent (CFBundleRef bundle, CFDictionaryRef entry)
{
    const auto factoryName { static_cast<CFStringRef> (CFDictionaryGetValue (entry, CFSTR ("factoryFunction"))) };
    const auto factory { reinterpret_cast<AudioComponentFactoryFunction> (
        CFBundleGetFunctionPointerForName (bundle, factoryName)) };
    EXPECT (factory != nullptr);

    const AudioComponentDescription description {
        getOSType (entry, CFSTR ("type")),
        getOSType (entry, CFSTR ("subtype")),
        getOSType (entry, CFSTR ("manufacturer")),
        0,
        0 };
    const auto name { static_cast<CFStringRef> (CFDictionaryGetValue (entry, CFSTR ("name"))) };
    UInt32 version { 0 };
    CFNumberGetValue (static_cast<CFNumberRef> (CFDictionaryGetValue (entry, CFSTR ("version"))),
                      kCFNumberSInt32Type,
                      &version);

    AudioComponentRegister (&description, name, version, factory);
}

CFBundleRef Nexus::addBundle (const juce::File& pluginFile)
{
    const std::unique_ptr<std::remove_pointer_t<CFURLRef>, decltype (&CFRelease)> url {
        CFURLCreateFromFileSystemRepresentation (
            kCFAllocatorDefault,
            reinterpret_cast<const UInt8*> (pluginFile.getFullPathName().toRawUTF8()),
            static_cast<CFIndex> (pluginFile.getFullPathName().getNumBytesAsUTF8()),
            true),
        CFRelease };
    EXPECT (url != nullptr);

    auto& bundle { bundles.emplace (CFBundleCreate (kCFAllocatorDefault, url.get()), CFRelease) };
    EXPECT (bundle != nullptr);

    return bundle.get();
}

void Nexus::registerAudioUnit (CFBundleRef bundle)
{
    const auto audioComponents { static_cast<CFArrayRef> (
        CFBundleGetValueForInfoDictionaryKey (bundle, CFSTR ("AudioComponents"))) };
    EXPECT (audioComponents != nullptr);

    for (CFIndex i { 0 }; i < CFArrayGetCount (audioComponents); ++i)
        registerAudioComponent (bundle, static_cast<CFDictionaryRef> (CFArrayGetValueAtIndex (audioComponents, i)));
}
#endif
