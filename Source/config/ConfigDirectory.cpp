#include "config/ConfigDirectory.h"

ConfigDirectory::ConfigDirectory (jam::Properties initialState)
    : jam::Properties (std::move (initialState))
{
}

const jam::File ConfigDirectory::Config::path {
    jam::File::getUserHomeDirectory().getChildFile (configDirectoryName)
};

jam::String ConfigDirectory::Config::getName (int key) noexcept
{
    return jam::String::toFileName (map::FileConfig::getInstance()->get (key), Extensions::md);
}

jam::File ConfigDirectory::Config::getPath (std::string_view child) noexcept
{
    return path.getChildFile (child);
}

jam::String ConfigDirectory::Themes::getName (int key) noexcept
{
    return jam::String::toFileName (map::FileThemes::getInstance()->get (key), Extensions::md);
}

jam::File ConfigDirectory::Themes::getPath (std::string_view themeName) noexcept
{
    return Config::getPath (jam::Strings::getView (Id::themes.toString())).getChildFile (themeName);
}

jam::String ConfigDirectory::Flex::getName (int key) noexcept
{
    return jam::String::toFileName (map::FileFlex::getInstance()->get (key), Extensions::svg);
}

jam::File ConfigDirectory::Shaders::getPath (std::string_view shadersName) noexcept
{
    return Config::getPath (jam::Strings::getView (Id::shaders.toString())).getChildFile (shadersName);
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

jam::Strings ConfigDirectory::addFileTables (jam::Properties target,
                                             const jam::Bimap<int>& files,
                                             const jam::FixedSizeFunction<callbackCapacity, jam::String (int)>& getName,
                                             const jam::FixedSizeFunction<callbackCapacity, jam::File (std::string_view)>& getFile,
                                             const jam::FixedSizeFunction<callbackCapacity, const jam::ConfigDocument& (std::string_view)>& getDefaultDocument,
                                             const jam::FixedSizeFunction<callbackCapacity, jam::String (std::string_view)>& getDefaultText,
                                             const jam::FixedSizeFunction<callbackCapacity, jam::Properties (const jam::ConfigDocument&)>& getTree)
{
    jam::Strings errors {};

    for (auto& [key, stem] : files.get())
    {
        const auto fileName { getName (key) };
        const auto& document { getDefaultDocument (fileName) };
        const auto file { getFile (fileName) };
        const auto getFileDefaultText { [&getDefaultText, &fileName] { return getDefaultText (fileName); } };

        if (const auto readDocument { jam::ConfigDocument::getOrCreateFileDocument (file, document, std::cref (getFileDefaultText)) }; readDocument != nullptr)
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
                errors.add (jam::Strings::getView (defaultValidation.getErrorMessage()));
            }
        }
        else
        {
            errors.add (jam::Strings::getView (jam::ConfigDocument::isValid (file.loadFileAsString(), file.getFullPathName()).getErrorMessage()));
        }
    }

    return errors;
}

void ConfigDirectory::addDefaultTables (jam::Properties target,
                                        const jam::Bimap<int>& files,
                                        const jam::FixedSizeFunction<callbackCapacity, jam::String (int)>& getName,
                                        const jam::FixedSizeFunction<callbackCapacity, jam::Properties (std::string_view)>& getDefaultTree)
{
    for (auto& [key, stem] : files.get())
    {
        addTables (target, getDefaultTree (getName (key)));
    }
}
