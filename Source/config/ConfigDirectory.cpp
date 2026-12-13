#include "config/ConfigDirectory.h"

ConfigDirectory::ConfigDirectory (jam::Properties initialState)
    : jam::Properties (std::move (initialState))
{
}

void ConfigDirectory::saveToPath (const jam::PropertyValue&)
{
}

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

static void addTables (jam::Properties target, jam::Properties tree)
{
    while (tree.getNumChildren() > 0)
    {
        const auto table { tree.getChild (0) };

        tree.removeChild (0, nullptr);
        target.appendChild (table, nullptr);
    }
}

jam::String ConfigDirectory::addFileTables (jam::Properties target,
                                            const jam::Bimap<int>& files,
                                            const jam::FixedSizeFunction<jam::Function::pointerCapacity * 4, jam::String (int)>& getName,
                                            const jam::FixedSizeFunction<jam::Function::pointerCapacity * 4, juce::File (std::string_view)>& getFile,
                                            const jam::FixedSizeFunction<jam::Function::pointerCapacity * 4, const jam::ConfigDocument& (std::string_view)>& getDefaultDocument,
                                            const jam::FixedSizeFunction<jam::Function::pointerCapacity * 4, jam::String (std::string_view)>& getDefaultText,
                                            const jam::FixedSizeFunction<jam::Function::pointerCapacity * 4, jam::Properties (const jam::ConfigDocument&)>& getTree)
{
    jam::String errors {};

    for (auto& [key, stem] : files.get())
    {
        const auto fileName { getName (key) };
        const auto& document { getDefaultDocument (fileName) };
        const auto file { getFile (fileName) };

        if (const auto readDocument { jam::ConfigDocument::getOrCreateFileDocument (jam::File { jam::String { file.getFullPathName() } }, document, [&getDefaultText, &fileName] { return getDefaultText (fileName); }) }; readDocument != nullptr)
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

void ConfigDirectory::addDefaultTables (jam::Properties target,
                                        const jam::Bimap<int>& files,
                                        const jam::FixedSizeFunction<jam::Function::pointerCapacity * 4, jam::String (int)>& getName,
                                        const jam::FixedSizeFunction<jam::Function::pointerCapacity * 4, jam::Properties (std::string_view)>& getDefaultTree)
{
    for (auto& [key, stem] : files.get())
    {
        addTables (target, getDefaultTree (getName (key)));
    }
}
