#pragma once
#include <jam.h>
#include "generated/Generated.h"
#include "end/ENDModel.h"
#include "ConfigDirectory.h"
#include "ConfigTheme.h"
#include "ConfigShader.h"

//==============================================================================
/**
    @brief END's root configuration model — owns the live CONFIG tree and
           drives the ConfigTheme and ConfigShader sub-models.

    @par Build-in-ctor composition
    getDefaultConfig() builds a fresh tree on each call, through ConfigDirectory::addDefaultTables.
    The callback of getDefaultConfig reads each default document from @c jam::ConfigDocument::getOrCreate, which stores
    each valid document by name. A document that fails to parse is not stored, so the next call parses it again.
    @c theme is a member object whose constructor takes the THEMES tree of getDefaultThemes().
    @c background (BACKGROUND) and @c postProcessing (POST_PROCESSING) are member objects whose
    constructors take an empty tree of their own type; their content is read by @c loadFromPath().
    The init-list of @c ConfigModel gives the CONFIG tree of getDefaultConfig() to the @c jam::Properties base.
    The constructor body then appends the @c theme (THEMES) tree to the CONFIG tree,
    and the @c background and @c postProcessing trees to the GRAPHICS child.

    @par Construction order
    The @c jam::Properties base runs first (with the CONFIG tree). The @c theme,
    @c background, and @c postProcessing members are constructed before the body
    executes. The body attaches @c theme under CONFIG and both
    @c background and @c postProcessing under GRAPHICS, each with a single
    @c appendChild — all are single-rooted trees, so no unwrapping is needed.

    @par Init (in constructor body)
    1. @c loadFromPath()   — calls @c saveToPath() first, which creates @c ConfigDirectory::Config::path. Then reads the
       root markdown files through @c ConfigDirectory::addFileTables and overlays via @c setValuesFrom.
    2. @c startWatcher()   — installs @c jam::FileWatcher on @c ConfigDirectory::Config::path.

    @par Composition via jam::ConfigDocument and jam::Properties::fromFiles
    @c jam::ConfigDocument::getOrCreate builds the default documents, memoized one per BinaryData name.
    @c jam::ConfigDocument::parse builds the documents of the disk files. @c jam::Properties::fromFiles builds
    the FLEX child from SVG files. These are the SSOT builders.
    Each bimap key of a markdown registry gives one markdown file. ConfigDirectory::addFileTables parses it through
    @c jam::ConfigDocument::getOrCreateFileDocument, which writes the default text when the file's version is older than
    the default's. The document must pass the row rules and the table rule of @c jam::ConfigValidator against its default
    document. When it passes, its tables are appended to the target tree. When it fails, its error is added to the errors.
    @c jam::Properties::fromFiles sets one raw-string property per map entry on a fresh tree,
    key = stem, value = @c read(key). It does no parsing.

    @see ConfigDirectory
    @see ConfigTheme
    @see ConfigShader
    @see jam::Properties
    @see jam::ConfigValidator
    @see ENDApplication
*/
class ConfigModel
    : public jam::Properties
    , public jam::Instance<ConfigModel>
    , public jam::FileWatcher::Listener
    , private jam::AsyncUpdater
{
public:
    /** @brief Callbacks for config changes, keyed by property, tree type, or parent tree type. Each callback receives the changed tree. */
    using Events = jam::Function::Map<jam::Identifier, jam::Function::pointerCapacity, void (jam::Properties&)>;
    //==========================================================================
    /**
        @brief Construct the model — adopts the CONFIG tree that getDefaultConfig() builds in the init-list,
               attaches the theme and shader subtrees, then calls loadFromPath
               and startWatcher in that order.
    */
    ConfigModel();

    /** @brief Defaulted — ConfigModel is owned by ENDApplication for the process lifetime. */
    ~ConfigModel() override = default;

    /**
        @brief Reads each root markdown config file from disk and overlays this tree.

        Calls saveToPath() first. Builds a CONFIG-rooted disk tree from the config files through addFileTables, and
        overlays it on the binary defaults of getDefaultConfig(). Calls loadResources() with the merged config. It loads
        the theme, the background shader and the post-processing shader, and collects their errors. Then overlays the
        merged config on this tree with @c setValuesFrom.
        Sets the message of ENDModel to the successMessage row of the display table when no error exists. Otherwise sets
        it to the collected errors.
    */
    void loadFromPath();

    /**
        @brief Returns the value of one config row.

        Reads the row child @c jam::Identifier::toType (name) of the table child @p type of this tree directly.
        The display appearance is read from the appearance row of the display table. When the row has a dark
        cell and jam::StyleSheet::isDark reports that appearance as dark, returns the dark cell. Otherwise
        returns the value cell. No assertion checks the table or the row.

        @param type  The table type of the config file, as @c jam::Identifier::toType gives it.
        @param name  The key of the row. This function applies @c jam::Identifier::toType to it to get the row child name.
        @return The value of the row.
    */
    jam::PropertyValue getRowValue (const jam::Identifier& type, const jam::Identifier& name) const noexcept;

    /**
        @brief Runs the callback whose key getEventKey() returns for the change. Does nothing when @p events has no such key.

        @param events    Callbacks keyed by property name, tree type, or parent tree type.
        @param tree      Tree whose property changed.
        @param property  Property that changed.
    */
    static void applyEvents (const Events& events, jam::Properties& tree, const jam::Identifier& property);

private:
    /**
        @brief Returns the key of the handler for a property change.

        The property is the key when @p events registers it. Otherwise the key is the type of @p tree.
        When that key has no handler, the key is the type of the parent of @p tree.

        @param events    Handlers keyed by property name, tree type, or parent tree type.
        @param tree      Tree whose property changed.
        @param property  Property that changed.
        @return The key to look up in @p events.
    */
    static jam::Identifier getEventKey (const Events& events,
                                         const jam::Properties& tree,
                                         const jam::Identifier& property);

    /** @brief Singleton application model. loadFromPath() sets its message. */
    ENDModel& appModel { *ENDModel::getInstance() };

    /** @brief Appearance registry instance held by the model. */
    jam::SharedInstance<map::Appearance> appearance { std::in_place };

    /**
        @brief Creates the config directory at @c ConfigDirectory::Config::path.

        It writes no config file. The config files are written by ConfigDirectory::addFileTables, through
        @c jam::ConfigDocument::getOrCreateFileDocument, when a file's version is older than its default's. The theme is
        saved by loadResources() through ConfigTheme::saveToPath().
    */
    void saveToPath();

    /**
        @brief Loads the theme, the background shader and the post-processing shader that the config names.

        Reads the theme name from the display table, and the background and post-processing names from the graphics table
        of @p config. Calls ConfigTheme::saveToPath() with the theme name, then ConfigTheme::loadFromPath() with the same name.
        Then calls ConfigShader::loadFromPath() for the background and for the post-processing shader.

        @param config  Config tree that holds the display and graphics tables.
        @return        The errors of the three loads, joined in that order. Empty when no load fails.
    */
    jam::Strings loadResources (const jam::Properties& config);

    /**
        @brief Installs @c watcher on @c ConfigDirectory::Config::path with @c coalesceMs
               event coalescing and registers this ConfigModel as a listener.
    */
    void startWatcher();

    /**
        @brief Queues a reload of the config when one of END's own config files changes.

        END's own files are the @c Extensions::md and @c Extensions::svg files directly in @c ConfigDirectory::Config::path,
        and those under @c ConfigDirectory::Themes::getPath. A hosted plugin keeps its files in a folder of its own in the same directory
        and reloads them itself. Thus a change there does not reload END and does not show END's message.

        @param file   The file that changed.
        @param event  The change event type. Not read: every event type reloads.
    */
    void fileChanged (const jam::File& file, jam::FileWatcher::Event event) override;

    /**
        @brief Reloads the config with loadFromPath().

        The watcher calls fileChanged() one time for each file. The async update joins the calls of one batch into one reload.
    */
    void handleAsyncUpdate() override;

    /**
        @brief Watches @c ConfigDirectory::Config::path. fileChanged() selects the files that reload the config.
    */
    jam::FileWatcher watcher;

    /** @brief Coalescing window in milliseconds for the filesystem watcher. */
    static constexpr int coalesceMs { 300 };

    /** @brief Theme sub-model. It is the THEMES child of the CONFIG tree. */
    ConfigTheme theme;

public:
    /** @brief BACKGROUND shader sub-model. It is a child of the GRAPHICS table. */
    ConfigShader background { jam::Identifier::toType (Id::background) };

    /** @brief POST_PROCESSING shader sub-model. It is a child of the GRAPHICS table. */
    ConfigShader postProcessing { jam::Identifier::toType (Id::postProcessing) };

private:
    //==========================================================================
    JAM_DECLARE_NON_COPYABLE (ConfigModel)
};
