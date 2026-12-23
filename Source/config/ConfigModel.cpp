#include "ConfigModel.h"

static jam::Properties getConfigTree (const jam::ConfigDocument& document)
{
    return document.getProperties (jam::Identifier::toType (Id::config));
}

static const jam::ConfigDocument& getDefaultDocument (std::string_view fileName)
{
    const auto* defaultDocument { jam::ConfigDocument::getOrCreate (jam::Identifier { fileName }) };
    EXPECT (defaultDocument != nullptr);
    return *defaultDocument;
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
    [[maybe_unused]] const auto dirResult { ConfigDirectory::Config::path.createDirectory() };
    EXPECT (dirResult.wasOk());
}

jam::Strings ConfigModel::loadResources (const jam::Properties& config)
{
    const auto getConfigValue { [&config] (const jam::Identifier& tableType, const jam::Identifier& rowType)
    {
        return jam::Properties::getChildWithName (config, tableType).getChildWithName (rowType).getProperty (Id::value);
    } };
    const auto themeName { getConfigValue (jam::Identifier::toType (Id::display), jam::Identifier::toType (Id::theme)) };

    theme.saveToPath (themeName);

    jam::Strings errors (theme.loadFromPath (themeName));
    errors.addArray (background.loadFromPath (getConfigValue (jam::Identifier::toType (Id::graphics), jam::Identifier::toType (Id::background))));
    errors.addArray (postProcessing.loadFromPath (getConfigValue (jam::Identifier::toType (Id::graphics), jam::Identifier::toType (Id::postProcessing))));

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
    jam::Strings errors {};
    {
#if JAM_USING_PROFILER
        const jam::Profiler::Zone zone { Id::configTables };
#endif
        errors.addArray (ConfigDirectory::addFileTables (disk,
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
        errors.addArray (loadResources (config));
    }

    jam::Properties::setValuesFrom (*this, config);

    const jam::String message { errors.isEmpty()
                                    ? jam::PropertyConvert::toString (getRowValue (jam::Identifier::toType (Id::display), Id::successMessage))
                                    : errors.joinIntoString (jam::String::charToString (Chars::newline)) };
    appModel.setMessage (message);
}

jam::Identifier ConfigModel::getEventKey (const Events& events,
                                           const jam::Properties& tree,
                                           const jam::Identifier& property)
{
    const jam::Identifier typeKey { events.contains (property) ? property : tree.getType() };

    if (events.contains (typeKey)) return typeKey;
    return tree.getParent().getType();
}

void ConfigModel::applyEvents (const Events& events, jam::Properties& tree, const jam::Identifier& property)
{
    const auto key { getEventKey (events, tree, property) };

    if (events.contains (key))
        events.get (key, tree);
}

void ConfigModel::startWatcher()
{
    watcher.addFolder (ConfigDirectory::Config::path);
    watcher.coalesceEvents (coalesceMs);
    watcher.addListener (this);
}

void ConfigModel::fileChanged (const jam::File& file, jam::FileWatcher::Event)
{
    const auto themesDirectory { ConfigDirectory::Themes::getPath ({}) };
    const bool isConfigFile { file.getParentDirectory() == ConfigDirectory::Config::path or file.isAChildOf (themesDirectory) };

    if (isConfigFile and (file.hasFileExtension (Extensions::md) or file.hasFileExtension (Extensions::svg)))
        triggerAsyncUpdate();
}

void ConfigModel::handleAsyncUpdate()
{
    loadFromPath();
}
