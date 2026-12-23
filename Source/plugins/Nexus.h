#pragma once
#include <jam.h>
#if JAM_MAC
#include <CoreFoundation/CoreFoundation.h>
#endif
#include "plugins/Session.h"
#include "config/ConfigDirectory.h"

/**
 * @class Nexus
 * @brief Application root of END: the audio graph, the plugin formats, the
 *        model of the sessions, the server that the hosted plugins connect to,
 *        and the host extensions that the hosted plugins read.
 *
 * One graph and one format manager serve every session. Each session holds the
 * hosted plugin of each of its panes, inside this graph.
 */
class Nexus : public jam::Instance<Nexus>,
              private jam::Thread,
              private jam::AsyncUpdater
{
public:
    /**
     * @brief Registers the host extensions, starts the server, builds the window row, the sessions row, the plugin formats and
     *        the audio graph, then holds the module of the EVE bundle.
     *
     * The constructor calls registerEVE(). That call gets the plugin bundle from getOrCreatePlugin(), which unpacks
     * the embedded archive when the plugins stamp is stale or the bundle is absent. On macOS, registerEVE() registers
     * the bundle as an Audio Unit component when the bundle file has the Audio Unit extension. The constructor then starts
     * the thread that opens the audio devices.
     */
    Nexus();

    /** @brief Stops the thread, removes the audio callback and clears the processor of the player. */
    ~Nexus();

    /**
     * @brief Creates a session with a new identity, adds its row to the sessions tree,
     *        and makes it the focused session when none is focused.
     * @return The new session.
     */
    Session& createSession();

    /**
     * @brief Returns the session with an identity.
     *
     * The call uses the `at` lookup of the session map, so it fails when no session has the identity.
     *
     * @param sessionUuid  Identity of the session.
     * @return The session.
     */
    Session& getSession (jam::UUID sessionUuid) const;

    /**
     * @brief Returns the focused session, which the `focusedSession` property of the sessions row names.
     *
     * The call asserts that the property is not UUID::none(). It is UUID::none() until the first session is created.
     *
     * @return The focused session.
     */
    Session& getActiveSession() const;

    /**
     * @brief Returns a copy of the sessions row, with the state of each hosted plugin written onto its pane row.
     *
     * The sessions row of the model is not changed. Each session writes its plugin states onto the copy through setPluginStates().
     *
     * @return The copy of the sessions row.
     */
    jam::Properties getSessionsState() const;

    /**
     * @brief Restores the sessions of a saved sessions row.
     *
     * The call moves each saved session row under the sessions row of the model and adds its Session through addSession().
     * It then writes the cwd and the focused session of the saved row.
     *
     * @param saved  Sessions row that getSessionsState() returned in an earlier run.
     */
    void setSessionsState (jam::Properties saved);

    /**
     * @brief Returns the host extension with an identifier.
     * @param id  Identifier of the extension.
     * @return The extension, or nullptr when the host has no extension with that identifier.
     */
    const void* getExtension (const char* id) const;

    /**
     * @brief Returns the port that the server listens on. The port is known after the server binds in the constructor.
     *
     * The server port extension returns this value to the hosted plugins. In server mode, the application writes it to the settings.
     *
     * @return The bound port.
     */
    int getServerPort() const noexcept;

    /**
     * @brief Holds the bundle or the library of an ENAX plugin module for the lifetime of Nexus, once per file.
     *
     * A file that pluginModules already lists is ignored. On macOS, the bundle is created and held in bundles.
     * On Windows, the library is opened and held in libraries. A debug build asserts when the module does not load.
     * registerEVE() calls this for the EVE bundle, and EditorView calls it before it creates the editor of a pane.
     *
     * @param file  Plugin module file.
     */
    void addPluginModule (const jam::File& file);

    /**
     * @brief Unpacks the embedded plugin archive when needed, then returns the plugin bundle that the archive carries.
     *
     * The binary data embeds exactly one plugin archive, of the host platform, because the configure step fails otherwise.
     * The first entry of the archive is the bundle, so the bundle name comes from the archive. The archive is unpacked
     * into the plugins folder of the config when the plugins stamp differs from the plugin hash, which the build derives
     * from the archive files, or when the bundle is absent. The stamp is replaced with the plugin hash only when it
     * differed and the bundle exists.
     *
     * @return The plugin bundle in the plugins folder of the config, or an empty file when the unpack fails or the
     *         binary data embeds no archive.
     */
    jam::File getOrCreatePlugin();

#if JAM_USING_PROFILER
    /**
     * @brief Returns the command-line file of the process, resolved against the working folder.
     * @return The file that the first command-line argument names.
     */
    static jam::File getManifestFile();

    /** @brief Callback that the prompt-painted extension invokes when the profiler prompt is painted. ENDView sets it. */
    jam::FixedSizeFunction<jam::Function::pointerCapacity * 4, void()> onPromptPainted;
#endif

private:
    /**
     * @brief Opens the default audio devices with two inputs and two outputs, then triggers the async update.
     *
     * The call runs on the thread that the constructor starts. On Windows, it initialises COM for that thread before it opens the devices.
     * When the devices do not open, the call writes the error to the overlay message of the model.
     */
    void run() override;

    /**
     * @brief Adds the player as the audio callback of the device manager.
     *
     * The message thread runs the call, after run() triggers the update.
     */
    void handleAsyncUpdate() override;

    /**
     * @brief Makes the bundle of one embedded plugin archive available in the plugins folder, unpacking the archive only when needed.
     *
     * The archive carries its bundle as the first entry, so the bundle path is known before any unpack. When the archive
     * is offloaded and its bundle exists, the bundle is returned without unpacking. Otherwise every file of the archive is
     * unpacked into the plugins folder, and existing files are overwritten. A debug build asserts when the unpack fails.
     *
     * @param resourceName       Name of the archive resource in the binary data.
     * @param pluginsDirectory   Plugins folder of the config that receives the unpacked files.
     * @param isOffloaded        True when the plugins stamp matches the plugin hash.
     * @return The bundle in pluginsDirectory, or an empty file when the unpack fails.
     */
    static jam::File getOrCreatePlugin (const char* resourceName, const jam::File& pluginsDirectory, bool isOffloaded);

#if JAM_MAC
    /**
     * @brief Registers each audio component that the bundle of an Audio Unit component declares.
     * @param bundle  Bundle of the component. The bundle is owned by `bundles`.
     */
    void registerAudioUnit (CFBundleRef bundle);

    /**
     * @brief Creates the bundle of a plugin file and holds it for the lifetime of Nexus.
     *
     * The bundle is owned by bundles. The call asserts when the bundle cannot be created.
     *
     * @param pluginFile  Plugin bundle file.
     * @return The bundle, owned by bundles.
     */
    CFBundleRef addBundle (const jam::File& pluginFile);
#endif

    /**
     * @brief Registers the host callbacks and getters that the hosted plugins read through the host extensions.
     *
     * The registry holds the context factory, the peer deleted callback, the key press callback, the mouse event callback
     * and the server port getter. With the profiler, it also holds the prompt-painted callback and the manifest file getter.
     */
    void registerExtensions();

    /**
     * @brief Gives the extensions to the format manager as host services, then adds the CLAP, VST2 and VST3 formats and,
     *        on macOS, the Audio Unit format.
     *
     * The CLAP format receives the product name, the company name, the product website and the version of END as its host identity.
     */
    void addFormats();

    /**
     * @brief Holds the module of the EVE bundle that getOrCreatePlugin() returns, when that bundle exists.
     *
     * On macOS, an EVE bundle with the Audio Unit extension is also registered as an audio component.
     */
    void registerEVE();

    /**
     * @brief Creates the Session of a session row and holds it by the Id::uuid of the row.
     *
     * @param row  Session row. No Session holds its Id::uuid yet.
     * @return The new session.
     */
    Session& addSession (jam::Properties row);

#if JAM_MAC
    /**
     * @brief Bundles of the registered Audio Unit components and of the ENAX plugin modules.
     *
     * The bundles stay alive as long as Nexus exists. Each is released with CFRelease.
     */
    jam::Array<jam::CfPtr<CFBundleRef>> bundles;
#endif

#if JAM_WINDOWS
    /** @brief Libraries of the ENAX plugin modules, opened by addPluginModule() and held for the lifetime of Nexus. */
    jam::Owner<jam::DynamicLibrary> libraries;
#endif

    /** @brief Paths of the ENAX plugin modules that addPluginModule() has taken. Each path is held once. */
    jam::Strings pluginModules;

    /** @brief Model that holds the window row and the sessions row. The sessions row holds the focusedSession property. */
    ENDModel& model { *ENDModel::getInstance() };

    /** @brief Host extensions keyed by identifier. Each value points to the callback or getter that the host reads. */
    jam::AudioPluginInstance::HostServiceTable extensions;

    /** @brief Plugin formats that addFormats() adds. */
    jam::AudioPluginFormatManager formatManager;
    /** @brief Known plugin list. Session::loadPlugin() scans each plugin file into it. */
    jam::KnownPluginList knownPluginList;
    /** @brief Audio graph that holds the input and output processors and every hosted plugin. */
    jam::AudioProcessorGraph graph;
    /** @brief Identity of the audio input processor in the graph. */
    jam::AudioProcessorGraph::NodeID audioInputId;
    /** @brief Identity of the audio output processor in the graph. */
    jam::AudioProcessorGraph::NodeID audioOutputId;
    /** @brief Identity of the MIDI input processor in the graph. */
    jam::AudioProcessorGraph::NodeID midiInputId;
    /** @brief Audio callback that plays the graph on the device. */
    jam::AudioProcessorPlayer player;
    /** @brief Audio device manager. It opens the default devices with two inputs and two outputs. */
    jam::AudioDeviceManager deviceManager;

    /**
     * @brief Sessions keyed by identity. Each session is owned here.
     *
     * The member is declared after `graph`. Each session holds the plugin instances of its panes, which the graph owns.
     * Members are destroyed in the reverse order of their declaration, so the sessions are released before the graph
     * releases the instances.
     */
    jam::HashMap<jam::UUID, std::unique_ptr<Session>> sessions;

    /**
     * @brief Server that the hosted plugins connect to. It attaches the tree of each plugin under the root of the model.
     *
     * The member is declared after `sessions`, so it is destroyed before the sessions. Its destructor stops the server.
     */
    jam::PropertiesServer server;

    //==============================================================================
    JAM_DECLARE_NON_COPYABLE (Nexus)
};
