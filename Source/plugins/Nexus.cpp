#include "plugins/Nexus.h"
#if JAM_MAC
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

static void (* const mouseEventCallback) (jam::Point<float>, jam::ModifierKeys, jam::Time) { [] (jam::Point<float> position, jam::ModifierKeys modifiers, jam::Time time)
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
static void (* const promptPaintedCallback)()
{
    []
    {
        Nexus::getInstance()->onPromptPainted();
    }
};

static void (* const manifestFileGetter) (char*, size_t)
{
    [] (char* hostFile, size_t numBytes)
    {
        std::snprintf (hostFile, numBytes, "%s", Nexus::getManifestFile().getFullPathName().c_str());
    }
};
#endif

static int (* const serverPortGetter)()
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

    static constexpr int anyPort { 0 };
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
        jam::ignoreUnused (deviceManager.getAvailableDeviceTypes());
    }

    player.setProcessor (graph);
    audioInputId = graph.addNode (std::make_unique<jam::AudioGraphIOProcessor> (jam::AudioGraphIOProcessor::IODeviceType::audioInputNode))->nodeID;
    audioOutputId = graph.addNode (std::make_unique<jam::AudioGraphIOProcessor> (jam::AudioGraphIOProcessor::IODeviceType::audioOutputNode))->nodeID;
    midiInputId = graph.addNode (std::make_unique<jam::AudioGraphIOProcessor> (jam::AudioGraphIOProcessor::IODeviceType::midiInputNode))->nodeID;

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
#if JAM_WINDOWS
    const jam::ScopedComInitialiser comInitialiser;
#endif
    {
#if JAM_USING_PROFILER
        const jam::Profiler::Zone zone { Id::nexusAudioDevice };
#endif
        const auto error { deviceManager.initialiseWithDefaultDevices (jam::AudioProcessor::defaultNumChannels, jam::AudioProcessor::defaultNumChannels) };

        if (error.isNotEmpty())
            model.setMessage (jam::Strings::getView (error));
    }

    triggerAsyncUpdate();
}

void Nexus::handleAsyncUpdate()
{
    deviceManager.addAudioCallback (player);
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
    for (const auto& [serviceID, serviceTable] : extensions)
        formatManager.setHostService (serviceID, serviceTable);

    formatManager.addFormat (std::make_unique<jam::ClapPluginFormat> (jam::ClapPluginInstance::HostIdentity {
        jam::String { ProjectInfo::projectName },
        jam::String { ProjectInfo::companyName },
        jam::String { ProjectInfo::productWebsite },
        jam::String { ProjectInfo::versionString } }));
    formatManager.addFormat (std::make_unique<jam::VSTPluginFormat>());
    formatManager.addFormat (std::make_unique<jam::VST3PluginFormat>());
#if JAM_MAC
    formatManager.addFormat (std::make_unique<jam::AudioUnitPluginFormat>());
#endif
}

void Nexus::registerEVE()
{
    const auto eve { getOrCreatePlugin() };

    if (eve.exists())
    {
        addPluginModule (eve);

#if JAM_MAC
        if (eve.hasFileExtension (files::audioUnitExtension.toStringView()))
            registerAudioUnit (addBundle (eve));
#endif
    }
}

void Nexus::addPluginModule (const jam::File& file)
{
    if (pluginModules.addIfNotAlreadyThere (file.getFullPathName()))
    {
#if JAM_MAC
        [[maybe_unused]] const bool isLoaded { CFBundleLoadExecutable (addBundle (file)) != 0 };
        EXPECT (isLoaded);
#endif

#if JAM_WINDOWS
        const auto executable { jam::AudioPluginFormat::getPluginExecutableFile (file) };
        auto library { std::make_unique<jam::DynamicLibrary> (jam::Strings::getView (executable.getFullPathName())) };
        [[maybe_unused]] const bool isLoaded { library->isOpen() };
        EXPECT (isLoaded);
        libraries.add (std::move (library));
#endif
    }
}

Nexus::~Nexus()
{
    stopThread (-1);
    deviceManager.removeAudioCallback (player);
    player.clearProcessor();
}

Session& Nexus::createSession()
{
    jam::UUID sessionUuid;
    jam::Properties row { jam::Identifier::toType (Id::session) };
    row.setProperty (Id::uuid, jam::PropertyValue { sessionUuid.value }, nullptr);

    auto& session { addSession (row) };
    auto sessionsTree { model.getProperties().getChildWithName (jam::Identifier::toType (Id::sessions)) };

    sessionsTree.appendChild (session.getProperties(), nullptr);

    if (jam::UUID { jam::PropertyConvert::toInt64 (sessionsTree.getProperty (Id::focusedSession)) } == jam::UUID::none())
        sessionsTree.setProperty (Id::focusedSession, jam::PropertyValue { sessionUuid.value }, nullptr);

    return session;
}

Session& Nexus::addSession (jam::Properties row)
{
    const jam::UUID sessionUuid { jam::PropertyConvert::toInt64 (row.getProperty (Id::uuid)) };
    auto sessionsTree { model.getProperties().getChildWithName (jam::Identifier::toType (Id::sessions)) };
    auto [entry, inserted] {
        sessions.try_emplace (sessionUuid, std::make_unique<Session> (row, model, sessionsTree, graph, audioInputId, audioOutputId, midiInputId, formatManager, knownPluginList)) };
    EXPECT (inserted);
    auto& [key, session] { *entry };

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
            addSession (row);
        }

        sessionsTree.setProperty (Id::cwd, saved.getProperty (Id::cwd), nullptr);
        sessionsTree.setProperty (Id::focusedSession, saved.getProperty (Id::focusedSession), nullptr);
    }
}

const void* Nexus::getExtension (const char* id) const
{
    if (auto found { extensions.find (jam::Identifier { std::string_view { id } }) }; found != extensions.end())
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
jam::File Nexus::getManifestFile()
{
    return jam::File::getCurrentWorkingDirectory().getChildFile (jam::ApplicationBase::getCommandLineParameterArray().at (0));
}
#endif

jam::File Nexus::getOrCreatePlugin (const char* resourceName, const jam::File& pluginsDirectory, bool isOffloaded)
{
    int resourceSize { 0 };
    const char* resourceData { BinaryData::getNamedResource (resourceName, resourceSize) };
    jam::ZipFile zip { std::make_unique<jam::MemoryInputStream> (resourceData, static_cast<size_t> (resourceSize)) };
    EXPECT (zip.getStatus().wasOk());

    if (const auto* entry { zip.getEntry (0) })
    {
        const auto plugin { pluginsDirectory.getChildFile (entry->filename) };

        if (isOffloaded and plugin.exists())
            return plugin;

        const auto unpacked { zip.uncompressTo (pluginsDirectory, true) };
        EXPECT (unpacked.wasOk());

        return unpacked.wasOk() ? plugin : jam::File {};
    }

    return jam::File {};
}

jam::File Nexus::getOrCreatePlugin()
{
    static const jam::String pluginsHash { CAST_PLUGINS_HASH };

    const auto pluginsDirectory { jam::File::getOrCreateDirectory (ConfigDirectory::Config::path, jam::Strings::getView (Id::plugins)) };
    const auto stamp { pluginsDirectory.getChildFile (files::pluginsStamp.toStringView()) };
    const auto isOffloaded { stamp.loadFileAsString().compare (pluginsHash) == 0 };
    jam::File plugin;

    for (int resourceIndex { 0 }; resourceIndex < BinaryData::namedResourceListSize; ++resourceIndex)
    {
        const char* resourceName { BinaryData::namedResourceList[resourceIndex] };

        if (jam::File::createFileWithoutCheckingPath (BinaryData::getNamedResourceOriginalFilename (resourceName)).hasFileExtension (files::archiveExtension.toStringView()))
            plugin = getOrCreatePlugin (resourceName, pluginsDirectory, isOffloaded);
    }

    if (not isOffloaded and plugin.exists())
    {
        [[maybe_unused]] const bool isStamped { stamp.replaceWithText (pluginsHash).wasOk() };
        EXPECT (isStamped);
    }

    return plugin;
}

#if JAM_MAC
static void registerAudioComponent (CFBundleRef bundle, CFDictionaryRef entry)
{
    const auto factoryName { static_cast<CFStringRef> (CFDictionaryGetValue (entry, CFSTR ("factoryFunction"))) };
    const auto factory { reinterpret_cast<AudioComponentFactoryFunction> (
        CFBundleGetFunctionPointerForName (bundle, factoryName)) };
    EXPECT (factory != nullptr);

    const auto description { jam::AudioUnitPluginFormat::getComponentDescription (entry) };
    EXPECT (description.has_value());

    if (description.has_value())
    {
        const auto name { static_cast<CFStringRef> (CFDictionaryGetValue (entry, CFSTR ("name"))) };
        UInt32 version { 0 };
        CFNumberGetValue (static_cast<CFNumberRef> (CFDictionaryGetValue (entry, CFSTR ("version"))),
                          kCFNumberSInt32Type,
                          &version);

        AudioComponentRegister (&*description, name, version, factory);
    }
}

CFBundleRef Nexus::addBundle (const jam::File& pluginFile)
{
    const auto url { jam::createUrl (pluginFile.getFullPathName(), true) };
    EXPECT (url != nullptr);

    auto& bundle { bundles.emplace (CFBundleCreate (kCFAllocatorDefault, url.get()), &CFRelease) };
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
