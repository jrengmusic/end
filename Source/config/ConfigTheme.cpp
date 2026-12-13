#include "ConfigTheme.h"

static jam::String addFileFlex (jam::Properties target, const juce::File& flexDir)
{
    jam::String errors {};

    target.appendChild (jam::Properties::fromFiles (
        jam::Identifier::toType (Id::flex),
        map::FileFlex::getInstance()->get(),
        [flexDir, &errors] (int key) -> jam::String
        {
            const auto file { flexDir.getChildFile (ConfigDirectory::Flex::getName (key).toJuceString()) };
            const jam::String text { file.loadFileAsString() };

            if (jam::XmlDocument::parse (text) != nullptr)
                return text;

            errors.append (jam::Strings::getView (file.getFullPathName()));
            errors.append (Id::diagnosticSeparator);
            errors.append (jam::Strings::getView (jam::XmlDocument::isValid (text).getErrorMessage()));
            jam::Codec::Utf8::appendEncoded (errors, Chars::newline);

            return BinaryData::getString (ConfigDirectory::Flex::getName (key));
        }),
        nullptr);

    return errors;
}

static jam::Properties getStyleTree (const jam::ConfigDocument& document)
{
    return jam::CssDocument::parse (jam::CssWriter {}.getText (document))->getProperties (jam::Identifier::toType (Id::themes),
                                                                                         jam::CssDocument::getSheetType (files::themeStyleSheet));
}

static const jam::String& getOrCreateDefaultText (std::string_view fileName)
{
    static jam::HashMap<jam::String, jam::String> defaultTexts;
    auto [entry, inserted] { defaultTexts.try_emplace (jam::String { fileName }) };
    auto& [fileKey, defaultText] { *entry };
    jam::ignoreUnused (fileKey);

    if (inserted)
        defaultText = BinaryData::getString (jam::String { fileName })
                      + jam::String::charToString (Chars::newline)
                      + jam::MarkdownWriter {}.getText (jam::ConfigDocument::toDocument (*jam::CssDocument::getOrCreate (files::themeStyleSheet)));

    return defaultText;
}

static const jam::ConfigDocument& getDefaultDocument (std::string_view fileName)
{
    return *jam::ConfigDocument::getOrCreate (jam::Identifier { fileName }, getOrCreateDefaultText (fileName));
}

static jam::Properties getDefaultStyleTree (std::string_view fileName)
{
    return jam::CssDocument::getOrCreate (jam::Identifier { jam::String::toFileName (fileName, Extensions::css) },
                                          [fileName] { return jam::CssWriter {}.getText (getDefaultDocument (fileName)); })
        ->getProperties (jam::Identifier::toType (Id::themes),
                         jam::CssDocument::getSheetType (files::themeStyleSheet));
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
    const juce::File dir { ConfigDirectory::Themes::getPath (jam::Strings::getView (jam::PropertyConvert::toString (path))) };

    jam::File::getOrCreateDirectory (dir.getParentDirectory(), jam::Strings::getView (dir.getFileName()));

    auto flexDir { jam::File::getOrCreateDirectory (dir, jam::Strings::getView (Id::flex)) };

    for (auto& [key, stem] : map::FileFlex::getInstance()->get())
    {
        const auto fileName { ConfigDirectory::Flex::getName (key) };
        const auto file { flexDir.getChildFile (fileName.toJuceString()) };

        if (not file.existsAsFile())
            file.replaceWithText (BinaryData::getString (fileName).toJuceString());
    }
}

jam::String ConfigTheme::loadFromPath (const jam::PropertyValue& path)
{
#if JAM_USING_PROFILER
    const jam::Profiler::Zone zone { Id::themeLoad };
#endif
    const juce::File dir { ConfigDirectory::Themes::getPath (jam::Strings::getView (jam::PropertyConvert::toString (path))) };
    auto themes { getDefaultThemes() };
    jam::String errors {};

    if (dir.isDirectory())
    {
        jam::Properties disk { jam::Identifier::toType (Id::themes) };

        errors.append (ConfigDirectory::addFileTables (disk,
            *map::FileThemes::getInstance(),
            ConfigDirectory::Themes::getName,
            [dir] (std::string_view fileName) { return dir.getChildFile (jam::String { fileName }.toJuceString()); },
            getDefaultDocument,
            getOrCreateDefaultText,
            getStyleTree));

        errors.append (addFileFlex (disk, dir.getChildFile (Id::flex.toString().toJuceString())));

        jam::Properties::setValuesFrom (themes, disk);
        jam::Properties::addChildrenFrom (themes, disk);
    }
    else
    {
        errors.append (jam::Strings::getView (dir.getFullPathName()));
        errors.append (Id::diagnosticSeparator);
        errors.append (text::English::failMissingDirectory);
        errors.append (jam::Strings::getView (jam::PropertyConvert::toString (path)));
        jam::Codec::Utf8::appendEncoded (errors, Chars::newline);
    }

    jam::Properties::setValuesFrom (*this, themes);
    sendPropertyChangeMessage (jam::Identifier::toType (Id::theme));

    return errors;
}
