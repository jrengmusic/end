#include "config/ConfigDirectory.h"

ConfigDirectory::ConfigDirectory (juce::ValueTree initialState)
    : jam::Model (std::move (initialState))
{
}

void ConfigDirectory::saveToPath (const juce::var&) {}

const juce::File ConfigDirectory::Config::path {
    juce::File::getSpecialLocation (juce::File::userHomeDirectory).getChildFile (configDirectoryName)
};

jam::String ConfigDirectory::Config::getName (int key) noexcept
{
    return jam::String::toFileName (map::FileConfig::getInstance()->get (key), Extensions::md);
}

juce::File ConfigDirectory::Config::getPath (std::string_view child) noexcept
{
    return path.getChildFile (jam::String { child }.toJuceString());
}

jam::String ConfigDirectory::Themes::getName (int key) noexcept
{
    return jam::String::toFileName (map::FileThemes::getInstance()->get (key), Extensions::md);
}

juce::File ConfigDirectory::Themes::getPath (std::string_view themeName) noexcept
{
    return Config::getPath (jam::Strings::getView (Id::themes.toString())).getChildFile (jam::String { themeName }.toJuceString());
}

jam::String ConfigDirectory::Flex::getName (int key) noexcept
{
    return jam::String::toFileName (map::FileFlex::getInstance()->get (key), Extensions::svg);
}

juce::File ConfigDirectory::Shaders::getPath (std::string_view shadersName) noexcept
{
    return Config::getPath (jam::Strings::getView (Id::shaders.toString())).getChildFile (jam::String { shadersName }.toJuceString());
}

static void addTables (juce::ValueTree target, juce::ValueTree tree)
{
    while (tree.getNumChildren() > 0)
    {
        const auto table { tree.getChild (0) };

        tree.removeChild (0, nullptr);
        target.appendChild (table, nullptr);
    }
}

jam::String ConfigDirectory::addFileTables (juce::ValueTree target,
                                            const jam::Bimap<int>& files,
                                            const std::function<jam::String (int)>& getName,
                                            const std::function<juce::File (std::string_view)>& getFile,
                                            const std::function<const jam::ConfigDocument& (std::string_view)>& getDefaultDocument,
                                            const std::function<jam::String (std::string_view)>& getDefaultText,
                                            const std::function<juce::ValueTree (const jam::ConfigDocument&)>& getTree)
{
    jam::String errors {};

    for (auto& [key, stem] : files.get())
    {
        const auto fileName { getName (key) };
        const auto& document { getDefaultDocument (fileName) };
        const auto file { getFile (fileName) };

        if (const auto readDocument { jam::ConfigDocument::getOrCreateFileDocument (file, document, [&getDefaultText, &fileName] { return getDefaultText (fileName); }) }; readDocument != nullptr)
        {
            jam::Document::Validator::Rules defaultRules {};
            jam::ConfigValidator::addRules (defaultRules, document);
            jam::ConfigValidator::addTableRules (defaultRules, document);

            const auto defaultValidation { jam::Document::Validator::isValid (defaultRules, *readDocument) };

            if (defaultValidation.wasOk())
            {
                addTables (target, getTree (*readDocument));
            }
            else
            {
                errors.append (jam::Strings::getView (defaultValidation.getErrorMessage()));
                jam::Codec::Utf8::appendEncoded (errors, Chars::newline);
            }
        }
        else
        {
            errors.append (jam::Strings::getView (jam::ConfigDocument::isValid (jam::String { file.loadFileAsString() }, jam::String { file.getFullPathName() }).getErrorMessage()));
            jam::Codec::Utf8::appendEncoded (errors, Chars::newline);
        }
    }

    return errors;
}

void ConfigDirectory::addDefaultTables (juce::ValueTree target,
                                        const jam::Bimap<int>& files,
                                        const std::function<jam::String (int)>& getName,
                                        const std::function<juce::ValueTree (std::string_view)>& getDefaultTree)
{
    for (auto& [key, stem] : files.get())
    {
        addTables (target, getDefaultTree (getName (key)));
    }
}
