#include "Main.h"
#include "config/ConfigDirectory.h"

static map::ImageResample::value getImageResampleFilter (ConfigModel& config)
{
    static const jam::SharedInstance<map::ImageResample> imageResample { std::in_place };

    const auto filterName { jam::PropertyConvert::toString (
        config.getRowValue (jam::Identifier::toType (Id::graphics), Id::filter)) };

    return static_cast<map::ImageResample::value> (
        map::ImageResample::getInstance()->get (filterName));
}

/** @cond */
#if JUCE_WINDOWS
extern "C" __declspec (dllexport) const void* enax_get_extension (const char* id);
#else
extern "C" __attribute__ ((visibility ("default"))) const void* enax_get_extension (const char* id);
#endif
/** @endcond */

const void* enax_get_extension (const char* id)
{
    return Nexus::getInstance()->getExtension (id);
}

ENDApplication::ENDApplication()
{
}

ENDApplication::~ENDApplication()
{
    config.removeListener (this);
    model.getProperties().removeListener (this);
}

void ENDApplication::propertyChanged (jam::Properties& tree,
                                      const jam::Identifier& property)
{
    const auto key { ConfigModel::getEventKey (events, tree, jam::Identifier { property }) };

    if (events.contains (key))
        events.get (key, tree);
}

void ENDApplication::childAdded (jam::Properties& parentTree, jam::Properties& child)
{
    if (parentTree == model.getProperties() and child.hasType (jam::Identifier::toType (Id::end)))
    {
        getOrCreateWindow().toFront (true);
#if JUCE_MAC
        juce::Process::setDockIconVisible (true);
        juce::Process::makeForegroundProcess();
#endif
    }
}

void ENDApplication::registerEvents()
{
    events.add (jam::Identifier::toType (Id::alwaysOnTop),
                [this] (const jam::Identifier&, jam::Properties& row)
                {
                    window->setAlwaysOnTop (jam::PropertyConvert::toBool (row.getProperty (Id::value)));
                });

    events.add (jam::Identifier::toType (Id::titleBarButtons),
                [this] (const jam::Identifier&, jam::Properties& row)
                {
                    window->setWindowButtons (jam::PropertyConvert::toBool (row.getProperty (Id::value)));
                });

    events.add (jam::Identifier::toType (Id::useGpu),
                [this] (const jam::Identifier&, jam::Properties&)
                {
                    setBackground();
                    setPostProcess();
                });

    events.add (jam::Identifier::toType (Id::background),
                [this] (const jam::Identifier&, jam::Properties& row)
                {
                    if (row.getParent().getType() == jam::Identifier::toType (Id::graphics))
                        setBackground();
                });

    events.add (jam::Identifier::toType (Id::filter),
                [this] (const jam::Identifier&, jam::Properties&)
                {
                    setBackground();
                    setPostProcess();
                });

    events.add (jam::Identifier::toType (Id::postProcessing),
                [this] (const jam::Identifier&, jam::Properties&)
                {
                    setPostProcess();
                });

    events.add (jam::Identifier::toType (Id::postProcessingOpacity),
                [this] (const jam::Identifier&, jam::Properties&)
                {
                    setPostProcessParams();
                });

    events.add (jam::Identifier::toType (Id::postProcessingResolution),
                [this] (const jam::Identifier&, jam::Properties&)
                {
                    setPostProcessParams();
                });
}

void ENDApplication::setBackground()
{
    auto* engine { jam::VulkanGraphicsEngine::getInstance() };
    const bool gpuEnabled { engine->isGpuAvailable() };

    const auto projectName { jam::PropertyConvert::toString (
        config.getRowValue (jam::Identifier::toType (Id::graphics), Id::background)) };

    if (gpuEnabled and projectName.isNotEmpty())
    {
        const auto shaderState { static_cast<const jam::Properties&> (config.background) };
        const auto filter { getImageResampleFilter (config) };

        const int shaderFormat { jam::PropertyConvert::toInt (shaderState.getProperty (Id::shaderFormat)) };

        auto compiled { jam::VulkanShaderCompiler::compile (
            shaderState, true, shaderFormat, filter) };

        if (compiled != nullptr)
            static_cast<ENDView*> (window->getContentComponent())
                ->setBackground (std::move (compiled));
    }
    else
    {
        static_cast<ENDView*> (window->getContentComponent())->setBackground (nullptr);
    }
}

void ENDApplication::setPostProcess()
{
    auto* engine { jam::VulkanGraphicsEngine::getInstance() };
    const bool gpuEnabled { engine->isGpuAvailable() };

    const auto projectName { jam::PropertyConvert::toString (
        config.getRowValue (jam::Identifier::toType (Id::graphics), Id::postProcessing)) };
    const float opacity { jam::PropertyConvert::toFloat (config.getRowValue (
        jam::Identifier::toType (Id::graphics), Id::postProcessingOpacity)) };
    const float resolutionScale { jam::PropertyConvert::toFloat (config.getRowValue (
        jam::Identifier::toType (Id::graphics), Id::postProcessingResolution)) };

    if (gpuEnabled and projectName.isNotEmpty())
    {
        const auto shaderState { static_cast<const jam::Properties&> (config.postProcessing) };
        const auto filter { getImageResampleFilter (config) };

        const int shaderFormat { jam::PropertyConvert::toInt (shaderState.getProperty (Id::shaderFormat)) };

        auto compiled { jam::VulkanShaderCompiler::compile (
            shaderState, false, shaderFormat, filter) };

        if (compiled != nullptr)
            engine->setPostProcess (std::move (compiled), opacity, resolutionScale);
    }
    else
    {
        engine->setPostProcess (nullptr, opacity, resolutionScale);
    }
}

void ENDApplication::setPostProcessParams()
{
    auto* engine { jam::VulkanGraphicsEngine::getInstance() };
    engine->setPostProcessParams (
        jam::PropertyConvert::toFloat (
            config.getRowValue (jam::Identifier::toType (Id::graphics), Id::postProcessingOpacity)),
        jam::PropertyConvert::toFloat (
            config.getRowValue (jam::Identifier::toType (Id::graphics), Id::postProcessingResolution)));
}

void ENDApplication::shutdown()
{
#if JAM_USING_PROFILER
    {
        const jam::Profiler::Zone zone { Id::applicationShutdown };
#endif
        if (window != nullptr)
            destroyWindow();

        model.getProperties().removeListener (this);

        if (nexus != nullptr)
        {
            jam::MemoryBlock savedSessions;

            {
                jam::MemoryOutputStream stream { savedSessions, false };
                nexus->getSessionsState().writeToStream (stream);
            }

            settings.setValue (Id::sessions.toString().toJuceString(), juce::MemoryBlock { savedSessions.getData(), savedSessions.getSize() }.toBase64Encoding());
            settings.saveIfNeeded();
        }
#if JAM_USING_PROFILER
    }
#endif

#if JAM_USING_PROFILER
    profiler.drain();
    profiler.writeSamples (Nexus::getManifestFile(),
                           jam::Identifier::toType (jam::Identifier { ProjectInfo::projectName }));
#endif
}

void ENDApplication::systemRequestedQuit()
{
    if (isServer() and getCommandLineParameters().contains (serverArgument) and window != nullptr)
    {
        destroyWindow();
#if JUCE_MAC
        juce::Process::setDockIconVisible (false);
#endif
    }
    else
    {
        quit();
    }
}

const juce::String ENDApplication::getApplicationName()
{
    return ProjectInfo::projectName;
}

const juce::String ENDApplication::getApplicationVersion()
{
    return ProjectInfo::versionString;
}

bool ENDApplication::moreThanOneInstanceAllowed()
{
    return true;
}

bool ENDApplication::isServer() const noexcept
{
    return jam::PropertyConvert::toBool (config.getRowValue (jam::Identifier::toType (Id::display), Id::server));
}

//==============================================================================
void ENDApplication::initialise (const juce::String& commandLine)
{
#if JAM_USING_PROFILER
    applicationMembers.reset();
    const jam::Profiler::Zone zone { Id::applicationInitialise };
#endif

#if JUCE_WINDOWS
    {
        HANDLE job { CreateJobObject (nullptr, nullptr) };

        if (job != nullptr)
        {
            JOBOBJECT_EXTENDED_LIMIT_INFORMATION info {};
            info.BasicLimitInformation.LimitFlags =
                JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE | JOB_OBJECT_LIMIT_BREAKAWAY_OK;
            SetInformationJobObject (job, JobObjectExtendedLimitInformation, &info, sizeof (info));
            AssignProcessToJobObject (job, GetCurrentProcess());
        }
    }
#endif

    if (isServer() and not commandLine.contains (serverArgument))
        launch();
    else
        host();
}

void ENDApplication::host()
{
    const bool isHosting { not isServer() or serverLock.enter (0) };

    if (isHosting)
    {
        {
#if JAM_USING_PROFILER
            const jam::Profiler::Zone zone { Id::graphicsEngine };
#endif
            initialiseVulkan();
        }

        nexus = std::make_unique<Nexus>();
        model.getProperties().addListener (this);

        juce::MemoryBlock savedSessions;

        if (settings.containsKey (Id::sessions.toString().toJuceString())
            and savedSessions.fromBase64Encoding (settings.getValue (Id::sessions.toString().toJuceString())))
            nexus->setSessionsState (
                jam::Properties::readFromData (savedSessions.getData(), savedSessions.getSize()));

        registerEvents();

        if (isServer())
        {
            settings.setValue (Id::port.toString().toJuceString(), nexus->getServerPort());
            settings.saveIfNeeded();
        }

        getOrCreateWindow();
    }
    else
    {
        quit();
    }
}

void ENDApplication::launch()
{
    if (serverLock.enter (0))
    {
        serverLock.exit();

        jam::ChildProcess::startDetached (jam::Strings {
            jam::String { juce::File::getSpecialLocation (juce::File::currentExecutableFile)
                              .getFullPathName() },
            std::string_view { serverArgument } });
        quit();
    }
    else
    {
        launchConnection = std::make_unique<jam::PropertiesConnection> (model.getProperties());
        launchConnection->connectToSocket (jam::PropertiesConnection::loopbackAddress,
                                           settings.getIntValue (Id::port.toString().toJuceString()),
                                           jam::PropertiesConnection::connectTimeoutMs);

        jam::MessageManager::callAsync (
            []
            {
                quit();
            });
    }
}

jam::Window& ENDApplication::getOrCreateWindow()
{
    if (window == nullptr)
    {
        {
#if JAM_USING_PROFILER
            const jam::Profiler::Zone zone { Id::applicationWindow };
#endif
            window = std::make_unique<jam::Window> (
                std::make_unique<ENDView>(),
                ProjectInfo::projectName,
                jam::PropertyConvert::toBool (
                    config.getRowValue (jam::Identifier::toType (Id::display), Id::alwaysOnTop)),
                jam::PropertyConvert::toBool (
                    config.getRowValue (jam::Identifier::toType (Id::display), Id::titleBarButtons)));
            window->addKeyListener (static_cast<ENDView*> (window->getContentComponent()));

            window->restoreWindowStateFromString (jam::Strings::getView (settings.getValue (Id::window.toString().toJuceString())));

            window->setVisible (true);

#if JUCE_WINDOWS
            if (auto* peer { window->getPeer() }; peer != nullptr)
                jam::StyleWindow::setForeground (*peer);
#endif
        }

        {
#if JAM_USING_PROFILER
            const jam::Profiler::Zone zone { Id::applicationBackground };
#endif
            config.addListener (this);
            setBackground();
            setPostProcess();
        }
    }

    return *window;
}

void ENDApplication::destroyWindow()
{
    config.removeListener (this);
    settings.setValue (Id::window.toString().toJuceString(), window->getWindowStateAsString().toJuceString());
    window.reset();
}

void ENDApplication::initialiseVulkan()
{
    // Vulkan pipeline cache — resolved under END's own config directory
    // (ConfigDirectory::Config::path, ~/.config/end/), never decided by JAM. Explicit
    // per VulkanGraphicsEngine's contract.
    const auto cacheDir { jam::File::getOrCreateDirectory (
        ConfigDirectory::Config::path, jam::Strings::getView (Id::cache)) };
    const juce::File cacheFile { cacheDir.getChildFile (
        jam::String::toFileName (ProjectInfo::projectName, jam::Strings::getView (Id::cache))
            .toJuceString()) };
    const bool canUseGpu { jam::PropertyConvert::toBool (
        config.getRowValue (jam::Identifier::toType (Id::display), Id::useGpu)) };

    const auto maxImageExtent { jam::VulkanGraphicsEngine::getPrimaryDisplayExtent() };

    jam::VulkanGraphicsEngine::getOrCreate (maxImageExtent,
                                            ProjectInfo::projectName,
                                            jam::VulkanGraphicsEngine::getFrameBudget(),
                                            cacheFile,
                                            canUseGpu);

    style.initialiseStyle();
}

//==============================================================================
// This macro generates the main() routine that launches the app.
START_JUCE_APPLICATION (ENDApplication)
