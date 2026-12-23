#pragma once
#include <jam.h>
#include "config/ConfigModel.h"
#include "end/ENDModel.h"
#include "ui/ENDView.h"
#include "style/ENDStyle.h"
#include "generated/Generated.h"
#include "plugins/Nexus.h"

/**
 * @class ENDApplication
 * @brief The END application. It hosts the sessions and the window, or asks the running server to show its window.
 *
 * initialise() starts the application through launch() or host(). The application owns the model, the config, the style,
 * the settings, Nexus and the window.
 */
class ENDApplication
    : public jam::Application
    , private jam::Properties::Listener
{
public:
    ENDApplication() = default;
    ~ENDApplication() override = default;
    /** @brief Returns the project name. @return ProjectInfo::projectName. */
    const jam::String getApplicationName() override;
    /** @brief Returns the project version. @return ProjectInfo::versionString. */
    const jam::String getApplicationVersion() override;
    /** @brief Allows more than one instance, because serverLock limits the server process only. @return Always true. */
    bool moreThanOneInstanceAllowed() override;
    /** @brief Destroys the window, then writes the sessions of Nexus to the settings when the application hosts. */
    void shutdown() override;
    /** @brief Destroys only the window when a server process has one, so the sessions stay alive. Otherwise it quits. */
    void systemRequestedQuit() override;

private:
    //==============================================================================
    // Owned global registry aggregate — jam::Bimap<T> owner. Declared before any consumer so the
    // single-global-pointer Instance<T> slot is populated before first use.
    Generated generated;
    //==============================================================================
#if JAM_DEBUG
    static inline const char* const debugLogFileExtension { ".ode" };

    /**
     * @brief Diagnostic log file in the config directory, ConfigDirectory::Config::path. jam::String::toFileName gives its name.
     *
     * The path does not depend on the working directory of the launch, so the diagnostics are always in one known file.
     */
    jam::Logger logger { ConfigDirectory::Config::path.getChildFile (
        jam::String::toFileName (ProjectInfo::projectName, debugLogFileExtension)) };
#endif

#if JAM_USING_PROFILER
    jam::Profiler profiler { jam::Profiler::defaultCapacity };
    std::optional<jam::Profiler::Zone> applicationMembers { std::in_place, Id::applicationMembers };
#endif

    jam::SharedInstance<jam::VulkanShaderFormat> shaderFormat { std::in_place };
    jam::SharedInstance<jam::SharedDocuments> documents { std::in_place };
    ENDModel model;
    ConfigModel config;
    std::unique_ptr<ENDStyle> style;

    //==============================================================================
    /**
     * @brief Settings of END, which hold the window, sessions, and port keys.
     *
     * In server mode the file is toFileName (ProjectInfo::projectName, Id::settings) in the config directory. Otherwise the file is jam::File {}, which
     * names no file: jam::PropertiesFile reads no file and writes none, and the keys live only in memory.
     *
     * getOrCreateWindow() restores the window from the window key of these settings, and destroyWindow() writes the window state to them.
     * host() reads the sessions key, and writes the port key in server mode. shutdown() writes the sessions key.
     */
    jam::PropertiesFile settings { isServer() ? ConfigDirectory::Config::getPath (jam::String::toFileName (ProjectInfo::projectName, jam::Strings::getView (Id::settings))) : jam::File {},
                                   jam::PropertiesFile::Options {} };

    /** @brief Command-line argument that makes the process start as the server. launch() passes it to the process that it starts. */
    static constexpr const char* serverArgument { "--server" };
    /** @brief Suffix that the project name takes to name the lock of the server. */
    static constexpr const char* serverLockSuffix { ".server" };

    /** @brief Inter-process lock that names the one server process. host() takes it in server mode, before the engine and Nexus are built. launch() tests it. */
    jam::InterProcessLock serverLock { jam::String { ProjectInfo::projectName } + serverLockSuffix };
    /** @brief Nexus of the application. host() builds it when the application hosts. */
    std::unique_ptr<Nexus> nexus;
    /** @brief Client connection that launch() opens to the running server. The application owns it, and it is destroyed with the application. */
    std::unique_ptr<jam::PropertiesConnection> launchConnection;
    /** @brief Window of the application, created by getOrCreateWindow() and destroyed by destroyWindow(). */
    std::unique_ptr<jam::Window> window;

    /** @brief Callbacks for the config properties and tables this application applies, keyed by property, tree type or parent tree type. propertyChanged() runs them through ConfigModel::applyEvents(). */
    ConfigModel::Events events;

    //==============================================================================
    /**
     * @brief Runs launch() when the config selects server mode and the command line has no serverArgument. Otherwise it runs host().
     *
     * On Windows, the call first adds the process to a job that ends each child process when END ends.
     *
     * @param commandLine  Arguments of the process.
     */
    void initialise (const jam::String& commandLine) override;

    /**
     * @brief Starts the server process when no server holds the lock. Otherwise it sends a launch request to the running server, then quits.
     *
     * Without a server, the call releases the lock, starts this executable as a detached process with the server argument,
     * and quits. With a server, the call connects launchConnection to the port that the settings hold, then quits asynchronously.
     */
    void launch();

    /**
     * @brief Answers whether the application runs as the server.
     *
     * initialise(), host(), systemRequestedQuit(), and the settings member all decide the run mode through this call.
     * It reads the server row of the display table of the config on each call, so the answer follows a change of that row.
     *
     * @return True when the server row of the display table is true.
     */
    bool isServer() const noexcept;

    /**
     * @brief Hosts the application as the server or as a client.
     *
     * In server mode, which is the state where isServer() is true, the call takes serverLock before it builds the engine and Nexus.
     * When another process holds the lock, the call quits. Otherwise the call builds the engine and Nexus, then restores the sessions
     * from the settings. It registers the events, writes the port to the settings in server mode, and creates the window.
     */
    void host();

    /**
     * @brief Returns the window, which the call creates when it does not exist.
     *
     * Creating the window makes the ENDView, restores the window state from the settings and shows the window. The application
     * then listens to the config, and applies the background and the post-process chain.
     *
     * @return The window.
     */
    jam::Window& getOrCreateWindow();

    /**
     * @brief Saves the window state to the settings, then destroys the window. The application keeps running.
     *
     * The application stops listening to the config before the window is destroyed.
     */
    void destroyWindow();

    /**
     * @brief Creates the engine through jam::VulkanGraphicsEngine::getOrCreate, with the pipeline cache under the config directory
     *        and the GPU setting of the display table, then creates the ENDStyle.
     *
     * host() calls it one time, before it builds Nexus. getOrCreateWindow() applies the background shader and the post-process
     * chain later, because both need the window.
     */
    void initialiseVulkan();

    /**
     * @brief Runs the callback of the changed config value through ConfigModel::applyEvents().
     *
     * @param tree      Tree whose property changed.
     * @param property  Property that changed.
     */
    void propertyChanged (jam::Properties& tree, const jam::Identifier& property) override;

    /**
     * @brief Shows the window when a launch request adds an END child to the root of the model.
     *
     * The call creates the window when none exists. On macOS, it also shows the Dock icon and makes END the foreground process.
     *
     * @param parentTree  Tree that received the child.
     * @param child       Tree that was added.
     */
    void childAdded (jam::Properties& parentTree, jam::Properties& child) override;

    /** @brief Fills `events` with the callbacks for the config values this application applies: the always-on-top
     *  and title-bar button settings of the window, GPU use, background, filter, post-process, and the two
     *  post-process render parameters. ENDStyle applies the theme. */
    void registerEvents();

    /** @brief Compiles the configured background shader and installs it on the view, or clears the background when the GPU is unavailable or no project is named. */
    void setBackground();

    /** @brief Compiles the configured post-process chain and installs it on the engine with the current opacity and resolution scale, or installs no chain when the GPU is unavailable or no project is named. */
    void setPostProcess();

    /** @brief Applies the post-process opacity and resolution scale from config to the chain the engine already holds. */
    void setPostProcessParams();

    //==============================================================================
    JAM_DECLARE_NON_COPYABLE (ENDApplication)
};
