#include "ConfigModel.h"

static juce::ValueTree getConfigTree (const jam::ConfigDocument& document)
{
    return document.getValueTree (jam::Identifier::toType (Id::config));
}

static const jam::ConfigDocument& getDefaultDocument (std::string_view fileName)
{
    return *jam::ConfigDocument::getOrCreate (jam::Identifier { fileName });
}

static juce::ValueTree getDefaultConfig()
{
    juce::ValueTree config { jam::Identifier::toType (Id::config).toJuceIdentifier() };
    ConfigDirectory::addDefaultTables (config, *map::FileConfig::getInstance(), ConfigDirectory::Config::getName,
                                      [] (std::string_view fileName) { return getConfigTree (getDefaultDocument (fileName)); });

    return config;
}

ConfigModel::ConfigModel()
    : jam::Model (getDefaultConfig())
{
    state.appendChild (theme.state, nullptr);

    auto graphics { jam::Model::getChildWithName (state, jam::Identifier::toType (Id::graphics)) };
    graphics.appendChild (background.state, nullptr);
    graphics.appendChild (postProcessing.state, nullptr);

    loadFromPath();
    startWatcher();
}

juce::var ConfigModel::getRowValue (const jam::Identifier& type, const jam::Identifier& name) const noexcept
{
    const auto row { getChildWithName (type).getChildWithName (jam::Identifier::toType (name).toJuceIdentifier()) };
    const auto appearanceText { jam::Model::getValue<juce::var> (getChildWithName (jam::Identifier::toType (Id::display)),
                                                                  jam::Identifier::toType (Id::appearance)).toString() };

    return row.hasProperty (Id::dark.toJuceIdentifier()) and jam::StyleManager::isDark (jam::Strings::getView (appearanceText))
               ? row.getProperty (Id::dark.toJuceIdentifier())
               : row.getProperty (Id::value.toJuceIdentifier());
}

void ConfigModel::saveToPath()
{
    jam::File::getOrCreateDirectory (
        ConfigDirectory::Config::path.getParentDirectory(), jam::Strings::getView (ConfigDirectory::Config::path.getFileName()));
}

jam::String ConfigModel::loadResources (const juce::ValueTree& config)
{
    const auto getConfigValue { [&config] (const jam::Identifier& tableType, const jam::Identifier& rowType)
    {
        return jam::Model::getValue<juce::var> (jam::Model::getChildWithName (config, tableType), rowType);
    } };

    const auto themeName { getConfigValue (jam::Identifier::toType (Id::display), jam::Identifier::toType (Id::theme)) };

    theme.saveToPath (themeName);

    jam::String errors { theme.loadFromPath (themeName) };
    errors.append (background.loadFromPath (getConfigValue (jam::Identifier::toType (Id::graphics), jam::Identifier::toType (Id::background))));
    errors.append (postProcessing.loadFromPath (getConfigValue (jam::Identifier::toType (Id::graphics), jam::Identifier::toType (Id::postProcessing))));

    return errors;
}

void ConfigModel::loadFromPath()
{
    {
#if JAM_USING_PROFILER
        const jam::Profiler::Zone zone { Id::configSave };
#endif
        saveToPath();
    }

    juce::ValueTree disk { jam::Identifier::toType (Id::config).toJuceIdentifier() };
    jam::String errors {};
    {
#if JAM_USING_PROFILER
        const jam::Profiler::Zone zone { Id::configTables };
#endif
        errors.append (ConfigDirectory::addFileTables (disk,
            *map::FileConfig::getInstance(),
            ConfigDirectory::Config::getName,
            [] (std::string_view fileName) { return ConfigDirectory::Config::getPath (fileName); },
            getDefaultDocument,
            [] (std::string_view fileName) { return BinaryData::getString (jam::String { fileName }); },
            getConfigTree));
    }

    auto config { getDefaultConfig() };

    setValuesFrom (config, disk);

    // Load dependent resources BEFORE overlay — setValuesFrom fires parameter
    // notifications and consumers must read fresh source at that point.
    {
#if JAM_USING_PROFILER
        const jam::Profiler::Zone zone { Id::configResources };
#endif
        errors.append (loadResources (config));
    }

    setValuesFrom (config);

    const jam::String message { errors.isEmpty()
                                    ? jam::String { getRowValue (jam::Identifier::toType (Id::display), Id::successMessage).toString() }
                                    : errors };
    appModel.setMessage (message);
}

jam::Identifier ConfigModel::getEventKey (const Events& events,
                                           const juce::ValueTree& tree,
                                           const jam::Identifier& property)
{
    const jam::Identifier typeKey { events.contains (property) ? property : jam::Identifier { tree.getType() } };

    if (events.contains (typeKey)) return typeKey;
    return jam::Identifier { tree.getParent().getType() };
}

void ConfigModel::startWatcher()
{
    watcher.addFolder (ConfigDirectory::Config::path);
    watcher.coalesceEvents (coalesceMs);
    watcher.addListener (this);
}

void ConfigModel::fileChanged (const juce::File& file, jam::File::Watcher::Event)
{
    if (file.hasFileExtension (Extensions::md) or file.hasFileExtension (Extensions::svg))
        loadFromPath();
}
