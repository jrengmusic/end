#include "plugins/Nexus.h"
#if JUCE_MAC
#include <AudioToolbox/AudioToolbox.h>
#endif

static const jam::ComponentPeer::HostContextFactory contextFactory { &jam::VulkanGraphicsEngine::createContextForHandle };

static void (* const peerDeletedCallback) (void*) { [] (void* nativeHandle) { jam::VulkanGraphicsEngine::getInstance()->removePeer (nativeHandle); } };

static bool (* const keyPressedCallback) (const jam::KeyPress&) { [] (const jam::KeyPress& key) -> bool
{
    auto state { ENDModel::getInstance()->getChildWithName (jam::Identifier::toType (Id::window)) };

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
static void (*promptPaintedCallback)() { [] { Nexus::getInstance()->onPromptPainted(); } };
static void (*manifestFileGetter) (char*, size_t) { [] (char* hostFile, size_t numBytes) { Nexus::getManifestFile().getFullPathName().copyToUTF8 (hostFile, numBytes); } };
#endif

static int (*serverPortGetter)() { [] { return Nexus::getInstance()->getServerPort(); } };

Nexus::Nexus()
    : juce::Thread (ProjectInfo::projectName),
      server (model.state)
{
    registerExtensions();

    [[maybe_unused]] const bool isListening { server.beginWaitingForSocket (anyPort, jam::ModelConnection::loopbackAddress) };
    assert (isListening);

    model.getOrCreateChildWithName (jam::Identifier::toType (Id::window));

    auto sessionsTree { model.getOrCreateChildWithName (jam::Identifier::toType (Id::sessions)) };
    model.createAndAddParameter<jam::Parameter<int64_t>> (
        sessionsTree, Id::focusedSession, jam::UUID::none().value);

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

    if (auto* format { Session::getPluginFormat (formatManager, eve) })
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
    waitForThreadToExit (-1);
    deviceManager.removeAudioCallback (&player);
    player.setProcessor (nullptr);
}

Session& Nexus::createSession()
{
    jam::UUID sessionUuid;
    juce::ValueTree row { jam::Identifier::toType (Id::session).toJuceIdentifier() };
    row.setProperty (Id::uuid.toJuceIdentifier(), sessionUuid.value, nullptr);

    auto [entry, inserted] =
        sessions.try_emplace (sessionUuid, std::make_unique<Session> (row, model, model.getChildWithName (jam::Identifier::toType (Id::sessions)), graph, audioInputId, audioOutputId, midiInputId, formatManager, knownPluginList));
    assert (inserted);
    auto& [key, session] = *entry;

    auto sessionsTree { model.getChildWithName (jam::Identifier::toType (Id::sessions)) };
    sessionsTree.appendChild (session->state, nullptr);

    auto* focusedSessionParameter { model.getParameter<jam::Parameter<int64_t>> (
        jam::Identifier::toType (Id::sessions), Id::focusedSession) };
    assert (focusedSessionParameter != nullptr);

    if (jam::UUID { focusedSessionParameter->getValue() } == jam::UUID::none())
        focusedSessionParameter->setValue (sessionUuid.value);

    return *session;
}

Session& Nexus::getSession (jam::UUID sessionUuid) const { return *sessions.at (sessionUuid); }

Session& Nexus::getActiveSession() const
{
    auto* focusedSessionParameter { model.getParameter<jam::Parameter<int64_t>> (
        jam::Identifier::toType (Id::sessions), Id::focusedSession) };
    assert (focusedSessionParameter != nullptr);

    // Threat: called before the first session exists, while Id::focusedSession holds its 0 default.
    assert (jam::UUID { focusedSessionParameter->getValue() } != jam::UUID::none());

    return getSession (jam::UUID (focusedSessionParameter->getValue()));
}

juce::ValueTree Nexus::getSessionsState() const
{
    auto saved { model.getChildWithName (jam::Identifier::toType (Id::sessions)).createCopy() };

    for (const auto& [sessionUuid, session] : sessions)
        session->setPluginStates (saved);

    return saved;
}

void Nexus::setSessionsState (juce::ValueTree saved)
{
    assert (saved.hasType (jam::Identifier::toType (Id::sessions).toJuceIdentifier()));

    if (saved.hasType (jam::Identifier::toType (Id::sessions).toJuceIdentifier()) and saved.getChild (0).hasProperty (Id::uuid.toJuceIdentifier()))
    {
        auto sessionsTree { model.getChildWithName (jam::Identifier::toType (Id::sessions)) };

        while (saved.getNumChildren() > 0)
        {
            auto row { saved.getChild (0) };
            saved.removeChild (0, nullptr);
            sessionsTree.appendChild (row, nullptr);

            const jam::UUID sessionUuid { static_cast<int64_t> (row.getProperty (Id::uuid.toJuceIdentifier())) };
            const auto [entry, inserted] { sessions.try_emplace (sessionUuid, std::make_unique<Session> (row, model, sessionsTree, graph, audioInputId, audioOutputId, midiInputId, formatManager, knownPluginList)) };
            assert (inserted);
        }

        sessionsTree.setProperty (Id::cwd.toJuceIdentifier(), saved.getProperty (Id::cwd.toJuceIdentifier()), nullptr);

        auto* focusedSessionParameter { model.getParameter<jam::Parameter<int64_t>> (
            jam::Identifier::toType (Id::sessions), Id::focusedSession) };
        assert (focusedSessionParameter != nullptr);

        focusedSessionParameter->setValue (static_cast<int64_t> (saved.getProperty (Id::focusedSession.toJuceIdentifier())));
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

int Nexus::getServerPort() const noexcept { return server.getBoundPort(); }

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
    assert (unpacked.wasOk());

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
        assert (isStamped);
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
    assert (factory != nullptr);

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
    assert (url != nullptr);

    bundles.emplace_back (CFBundleCreate (kCFAllocatorDefault, url.get()), CFRelease);
    assert (bundles.back() != nullptr);

    return bundles.back().get();
}

void Nexus::registerAudioUnit (CFBundleRef bundle)
{
    const auto audioComponents { static_cast<CFArrayRef> (
        CFBundleGetValueForInfoDictionaryKey (bundle, CFSTR ("AudioComponents"))) };
    assert (audioComponents != nullptr);

    for (CFIndex i { 0 }; i < CFArrayGetCount (audioComponents); ++i)
        registerAudioComponent (bundle, static_cast<CFDictionaryRef> (CFArrayGetValueAtIndex (audioComponents, i)));
}
#endif
