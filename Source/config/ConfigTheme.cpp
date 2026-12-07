#include "ConfigTheme.h"

static jam::String addFileFlex (juce::ValueTree target, const juce::File& flexDir)
{
    jam::String errors {};

    target.appendChild (jam::Model::fromFiles (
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

static juce::ValueTree getStyleTree (const jam::ConfigDocument& document)
{
    return jam::CssDocument::parse (jam::CssWriter {}.getText (document))->getValueTree (jam::Identifier::toType (Id::themes),
                                                                                         jam::CssDocument::getSheetType (files::themeStyleSheet));
}

static const jam::String& getOrCreateDefaultText (std::string_view fileName)
{
    static jam::HashMap<jam::String, jam::String> defaultTexts;
    auto [entry, inserted] { defaultTexts.try_emplace (jam::String { fileName }) };
    auto& [fileKey, defaultText] = *entry;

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

static juce::ValueTree getDefaultStyleTree (std::string_view fileName)
{
    return jam::CssDocument::getOrCreate (jam::Identifier { jam::String::toFileName (fileName, Extensions::css) },
                                          [fileName] { return jam::CssWriter {}.getText (getDefaultDocument (fileName)); })
        ->getValueTree (jam::Identifier::toType (Id::themes),
                        jam::CssDocument::getSheetType (files::themeStyleSheet));
}

static juce::ValueTree getDefaultThemes()
{
    juce::ValueTree themes { jam::Identifier::toType (Id::themes).toJuceIdentifier() };

    ConfigDirectory::addDefaultTables (themes, *map::FileThemes::getInstance(), ConfigDirectory::Themes::getName, getDefaultStyleTree);

    themes.appendChild (jam::Model::fromFiles (jam::Identifier::toType (Id::flex),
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

void ConfigTheme::saveToPath (const juce::var& path)
{
#if JAM_USING_PROFILER
    const jam::Profiler::Zone zone { Id::themeSave };
#endif
    const juce::File dir { ConfigDirectory::Themes::getPath (jam::Strings::getView (path.toString())) };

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

jam::String ConfigTheme::loadFromPath (const juce::var& path)
{
#if JAM_USING_PROFILER
    const jam::Profiler::Zone zone { Id::themeLoad };
#endif
    const juce::File dir { ConfigDirectory::Themes::getPath (jam::Strings::getView (path.toString())) };
    auto themes { getDefaultThemes() };
    jam::String errors {};

    if (dir.isDirectory())
    {
        juce::ValueTree disk { jam::Identifier::toType (Id::themes).toJuceIdentifier() };

        errors.append (ConfigDirectory::addFileTables (disk,
            *map::FileThemes::getInstance(),
            ConfigDirectory::Themes::getName,
            [dir] (std::string_view fileName) { return dir.getChildFile (jam::String { fileName }.toJuceString()); },
            getDefaultDocument,
            getOrCreateDefaultText,
            getStyleTree));

        errors.append (addFileFlex (disk, dir.getChildFile (Id::flex.toString().toJuceString())));

        setValuesFrom (themes, disk);
        addChildrenFrom (themes, disk);
    }
    else
    {
        errors.append (jam::Strings::getView (dir.getFullPathName()));
        errors.append (Id::diagnosticSeparator);
        errors.append (text::English::failMissingDirectory);
        errors.append (jam::Strings::getView (path.toString()));
        jam::Codec::Utf8::appendEncoded (errors, Chars::newline);
    }

    setValuesFrom (themes);
    state.sendPropertyChangeMessage (jam::Identifier::toType (Id::theme).toJuceIdentifier());

    return errors;
}
