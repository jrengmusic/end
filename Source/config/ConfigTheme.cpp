#include "ConfigTheme.h"

static jam::Strings addFileFlex (jam::Properties target, const jam::File& flexDir)
{
    jam::Strings errors {};

    target.appendChild (jam::Properties::fromFiles (
        jam::Identifier::toType (Id::flex),
        map::FileFlex::getInstance()->get(),
        [&flexDir, &errors] (int key) -> jam::String
        {
            const auto file { flexDir.getChildFile (ConfigDirectory::Flex::getName (key)) };
            const jam::String text { file.loadFileAsString() };

            if (jam::XmlDocument::parse (text) != nullptr)
                return text;

            jam::String message { jam::Strings::getView (file.getFullPathName()) };
            message.append (Id::diagnosticSeparator);
            message.append (jam::Strings::getView (jam::XmlDocument::isValid (text).getErrorMessage()));
            errors.add (jam::Strings::getView (message));

            return BinaryData::getString (ConfigDirectory::Flex::getName (key));
        }),
        nullptr);

    return errors;
}

static jam::Properties getStyleTree (const jam::ConfigDocument& document)
{
    return jam::CssDocument::parse (jam::CssWriter {}.getText (document))->getProperties (jam::Identifier::toType (Id::themes),
                                                                                         jam::CssDocument::getSheetType (files::styleSheet));
}

static const jam::String& getOrCreateDefaultText (std::string_view fileName)
{
    static jam::HashMap<jam::String, jam::String> defaultTexts;
    auto [entry, inserted] { defaultTexts.try_emplace (jam::String { fileName }) };
    auto& [fileKey, defaultText] { *entry };
    jam::ignoreUnused (fileKey);

    if (inserted)
    {
        const auto* styleSheet { jam::CssDocument::getOrCreate (files::styleSheet) };
        EXPECT (styleSheet != nullptr);
        defaultText = BinaryData::getString (jam::String { fileName })
                      + jam::String::charToString (Chars::newline)
                      + jam::MarkdownWriter {}.getText (jam::ConfigDocument::toDocument (*styleSheet));
    }

    return defaultText;
}

static const jam::ConfigDocument& getDefaultDocument (std::string_view fileName)
{
    const auto* defaultDocument { jam::ConfigDocument::getOrCreate (jam::Identifier { fileName }, getOrCreateDefaultText (fileName)) };
    EXPECT (defaultDocument != nullptr);
    return *defaultDocument;
}

static jam::Properties getDefaultStyleTree (std::string_view fileName)
{
    const auto* defaultStyle { jam::CssDocument::getOrCreate (jam::Identifier { jam::String::toFileName (fileName, Extensions::css) },
                                                              [fileName] { return jam::CssWriter {}.getText (getDefaultDocument (fileName)); }) };
    EXPECT (defaultStyle != nullptr);
    return defaultStyle->getProperties (jam::Identifier::toType (Id::themes),
                                        jam::CssDocument::getSheetType (files::styleSheet));
}

static jam::Properties getDefaultThemes()
{
    jam::Properties themes { jam::Identifier::toType (Id::themes) };

    ConfigDirectory::addDefaultTables (themes, *map::FileThemes::getInstance(), ConfigDirectory::Themes::getName, getDefaultStyleTree);

    themes.appendChild (jam::Properties::fromFiles (jam::Identifier::toType (Id::flex),
                                                    map::FileFlex::getInstance()->get(),
                                                    [] (int key)
                                                    {
                                                        return BinaryData::getString (ConfigDirectory::Flex::getName (key));
                                                    }),
                        nullptr);

    return themes;
}

ConfigTheme::ConfigTheme()
    : ConfigDirectory (getDefaultThemes())
{
}

void ConfigTheme::saveToPath (const jam::PropertyValue& path)
{
#if JAM_USING_PROFILER
    const jam::Profiler::Zone zone { Id::themeSave };
#endif
    const jam::File dir { ConfigDirectory::Themes::getPath (jam::Strings::getView (jam::PropertyConvert::toString (path))) };

    auto flexDir { jam::File::getOrCreateDirectory (dir, jam::Strings::getView (Id::flex)) };

    for (auto& [key, stem] : map::FileFlex::getInstance()->get())
    {
        const auto fileName { ConfigDirectory::Flex::getName (key) };
        const auto file { flexDir.getChildFile (fileName) };

        if (not file.existsAsFile())
        {
            [[maybe_unused]] const auto written { file.replaceWithText (BinaryData::getString (fileName)) };
            EXPECT (written.wasOk());
        }
    }
}

jam::Strings ConfigTheme::loadFromPath (const jam::PropertyValue& path)
{
#if JAM_USING_PROFILER
    const jam::Profiler::Zone zone { Id::themeLoad };
#endif
    const jam::File dir { ConfigDirectory::Themes::getPath (jam::Strings::getView (jam::PropertyConvert::toString (path))) };
    auto themes { getDefaultThemes() };
    jam::Strings errors {};

    if (dir.isDirectory())
    {
        jam::Properties disk { jam::Identifier::toType (Id::themes) };

        errors.addArray (ConfigDirectory::addFileTables (disk,
                                                         *map::FileThemes::getInstance(),
                                                         ConfigDirectory::Themes::getName,
                                                         [&dir] (std::string_view fileName) { return dir.getChildFile (fileName); },
                                                         getDefaultDocument,
                                                         getOrCreateDefaultText,
                                                         getStyleTree));

        errors.addArray (addFileFlex (disk, dir.getChildFile (Id::flex.toString())));

        jam::Properties::setValuesFrom (themes, disk);
        jam::Properties::addChildrenFrom (themes, disk);
    }
    else
    {
        jam::String message { jam::Strings::getView (dir.getFullPathName()) };
        message.append (Id::diagnosticSeparator);
        message.append (text::English::failMissingDirectory);
        message.append (jam::Strings::getView (jam::PropertyConvert::toString (path)));
        errors.add (jam::Strings::getView (message));
    }

    jam::Properties::setValuesFrom (*this, themes);
    sendPropertyChangeMessage (jam::Identifier::toType (Id::theme));

    return errors;
}
