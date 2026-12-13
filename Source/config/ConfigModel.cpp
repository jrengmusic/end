#include "ConfigModel.h"

static jam::Properties getConfigTree (const jam::ConfigDocument& document)
{
    return document.getProperties (jam::Identifier::toType (Id::config));
}

static const jam::ConfigDocument& getDefaultDocument (std::string_view fileName)
{
    return *jam::ConfigDocument::getOrCreate (jam::Identifier { fileName });
}

static jam::Properties getDefaultConfig()
{
    jam::Properties config { jam::Identifier::toType (Id::config) };
    ConfigDirectory::addDefaultTables (config, *map::FileConfig::getInstance(), ConfigDirectory::Config::getName,
                                      [] (std::string_view fileName) { return getConfigTree (getDefaultDocument (fileName)); });

    return config;
}

ConfigModel::ConfigModel()
    : jam::Properties (getDefaultConfig())
{
    appendChild (theme, nullptr);

    auto graphics { jam::Properties::getChildWithName (*this, jam::Identifier::toType (Id::graphics)) };
    graphics.appendChild (background, nullptr);
    graphics.appendChild (postProcessing, nullptr);

    loadFromPath();
    startWatcher();
}

jam::PropertyValue ConfigModel::getRowValue (const jam::Identifier& type, const jam::Identifier& name) const noexcept
{
    const auto row { getChildWithName (type).getChildWithName (jam::Identifier::toType (name)) };
    const auto appearanceText { jam::PropertyConvert::toString (
        getChildWithName (jam::Identifier::toType (Id::display))
            .getChildWithName (jam::Identifier::toType (Id::appearance))
            .getProperty (Id::value)) };

    return row.hasProperty (Id::dark) and jam::StyleSheet::isDark (jam::Strings::getView (appearanceText))
               ? row.getProperty (Id::dark)
               : row.getProperty (Id::value);
}

void ConfigModel::saveToPath()
{
    jam::File::getOrCreateDirectory (
        ConfigDirectory::Config::path.getParentDirectory(), jam::Strings::getView (ConfigDirectory::Config::path.getFileName()));
}

jam::String ConfigModel::loadResources (const jam::Properties& config)
{
    const auto getConfigValue { [&config] (const jam::Identifier& tableType, const jam::Identifier& rowType)
    {
        return jam::Properties::getChildWithName (config, tableType).getChildWithName (rowType).getProperty (Id::value);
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

    jam::Properties disk { jam::Identifier::toType (Id::config) };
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

    jam::Properties::setValuesFrom (config, disk);

    {
#if JAM_USING_PROFILER
        const jam::Profiler::Zone zone { Id::configResources };
#endif
        errors.append (loadResources (config));
    }

    jam::Properties::setValuesFrom (*this, config);

    const jam::String message { errors.isEmpty()
                                    ? jam::PropertyConvert::toString (getRowValue (jam::Identifier::toType (Id::display), Id::successMessage))
                                    : errors };
    appModel.setMessage (message);
}

jam::Identifier ConfigModel::getEventKey (const Events& events,
                                           const jam::Properties& tree,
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
