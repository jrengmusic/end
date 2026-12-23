#pragma once
#include <jam.h>
#include "generated/Generated.h"

/**
    @brief Abstract base of the config sub-models that load one directory of the config tree.

    ConfigDirectory is a jam::Properties. Each subclass gives its tree to the constructor.
    ConfigTheme gives the THEMES-rooted tree that getDefaultThemes() builds. ConfigShader gives an empty
    tree of its own type and fills it in loadFromPath(). The owner (@c ConfigModel)
    composes the trees after member construction.

    @c loadFromPath() is the one contract method, and it is pure virtual. Subclasses overlay the disk files there.

    @c ConfigModel derives from @c jam::FileWatcher::Listener and owns the watcher.
    ConfigDirectory declares no watcher.

    @par Names
    The nested structs name the on-disk categories of END's config tree. @c Config covers the root
    directory, named by @c Config::configDirectoryName under the user home directory. @c Themes and
    @c Shaders give child directories under it. @c Flex gives the FLEX SVG filenames of the
    @c flex/ directory of each theme. Each bimap key of a registry becomes a filename through
    @c jam::String::toFileName.

    @see jam::Properties
    @see ConfigModel
*/
class ConfigDirectory : public jam::Properties
{
public:
    /** @brief Inline capacity of the callbacks that addFileTables() and addDefaultTables() take. */
    static constexpr size_t callbackCapacity { jam::Function::pointerCapacity * 4 };

    /** @brief Takes the tree of the sub-model.
     *  @param initialState  Root tree that this object becomes.
     */
    explicit ConfigDirectory (jam::Properties initialState);
    /** @brief Defaulted — lifetime is bound to the owning @c ConfigModel. */
    virtual ~ConfigDirectory() = default;

    //==========================================================================
    /** @brief Root config directory and its root markdown files. */
    struct Config
    {
        /** @brief Filename for the root markdown file named by @p key.
         *  @param key  @c map::FileConfig bimap key.
         *  @return     @p key's stem, extensioned via @c jam::String::toFileName
         *              with @c Extensions::md.
         */
        static jam::String getName (int key) noexcept;

        /** @brief Returns the file of @p child under @c Config::path.
         *  @param child  Child file or directory name.
         *  @return       @c path with @p child appended.
         */
        static jam::File getPath (std::string_view child) noexcept;

        /** @brief Config directory name, relative to the user home directory. */
        static constexpr std::string_view configDirectoryName { JAM_STRINGIFY (CAST_CONFIG_DIRECTORY) };

        /** @brief The root config directory: user home directory + @c configDirectoryName. */
        static const jam::File path;
    };

    /** @brief The @c themes/ subdirectory and its per-theme markdown files. */
    struct Themes
    {
        /** @brief Filename for the theme markdown file named by @p key.
         *  @param key  @c map::FileThemes bimap key.
         *  @return     @p key's stem, extensioned via @c jam::String::toFileName
         *              with @c Extensions::md.
         */
        static jam::String getName (int key) noexcept;

        /** @brief Returns the directory of @p themeName under @c themes/.
         *  @param themeName  Theme directory name.
         *  @return           @c themes/@p themeName under @c Config::path.
         */
        static jam::File getPath (std::string_view themeName) noexcept;
    };

    /** @brief FLEX SVG asset filenames, written per theme under @c themes/\<name\>/flex/. */
    struct Flex
    {
        /** @brief Filename for the FLEX SVG asset named by @p key.
         *  @param key  @c map::FileFlex bimap key.
         *  @return     @p key's stem, extensioned via @c jam::String::toFileName
         *              with @c Extensions::svg.
         */
        static jam::String getName (int key) noexcept;
    };

    /** @brief The @c shaders/ subdirectory holding per-project shader trees. */
    struct Shaders
    {
        /** @brief Returns the directory of @p shadersName under @c shaders/.
         *  @param shadersName  Shader project directory name.
         *  @return             @c shaders/@p shadersName under @c Config::path.
         */
        static jam::File getPath (std::string_view shadersName) noexcept;
    };

    /** @brief Appends the children of the tree of each valid file of @p files to @p target.
     *
     *  Each file is read through @p getFile and parsed by jam::ConfigDocument::getOrCreateFileDocument. When the version of
     *  the parsed file is older than the version of its default document, that function writes @p getDefaultText of the file
     *  name to the file, and parses the written text. The document must pass the row rules and the table rule of
     *  jam::ConfigValidator, built against the default document of the same file name, which @p getDefaultDocument returns.
     *  A document that passes appends the children of the tree that @p getTree builds to @p target. A document that fails
     *  the rules is not appended, and its validation message is added to the result. When the file yields no document, the
     *  message of jam::ConfigDocument::isValid for its text is added to the result.
     *
     *  @param target              Tree that receives the children.
     *  @param files               Registry of bimap keys to file stems.
     *  @param getName             Returns the extensioned filename of a key.
     *  @param getFile             Returns the file of an extensioned filename.
     *  @param getDefaultDocument  Returns the default config document of a filename.
     *  @param getDefaultText      Returns the default text of a filename, written to its file when the file's version is older.
     *  @param getTree             Builds the tree of a parsed config document. Its children are appended to @p target.
     *  @return                    The validation messages, one entry for each rejected file.
     *                             Empty when every file passes.
     */
    static jam::Strings addFileTables (jam::Properties target,
                                       const jam::Bimap<int>& files,
                                       const jam::FixedSizeFunction<callbackCapacity, jam::String (int)>& getName,
                                       const jam::FixedSizeFunction<callbackCapacity, jam::File (std::string_view)>& getFile,
                                       const jam::FixedSizeFunction<callbackCapacity, const jam::ConfigDocument& (std::string_view)>& getDefaultDocument,
                                       const jam::FixedSizeFunction<callbackCapacity, jam::String (std::string_view)>& getDefaultText,
                                       const jam::FixedSizeFunction<callbackCapacity, jam::Properties (const jam::ConfigDocument&)>& getTree);

    /**
     * @brief Appends the tables of the default tree of each file to the target tree.
     * @param target Tree that receives the children.
     * @param files Registry of bimap keys to file stems.
     * @param getName Returns the extensioned filename of a key.
     * @param getDefaultTree Returns the default tree of a filename.
     */
    static void addDefaultTables (jam::Properties target,
                                  const jam::Bimap<int>& files,
                                  const jam::FixedSizeFunction<callbackCapacity, jam::String (int)>& getName,
                                  const jam::FixedSizeFunction<callbackCapacity, jam::Properties (std::string_view)>& getDefaultTree);

    //==========================================================================
    /** @brief Reads the files of the sub-model from disk and overlays them on this tree.
     *  @param path  Active config value (e.g. theme name, shader project name)
     *               passed by the owning ConfigModel.
     *  @return      Accumulated parse/IO error text; empty when successful.
     */
    virtual jam::Strings loadFromPath (const jam::PropertyValue& path) = 0;

private:
    //==========================================================================
    JAM_DECLARE_NON_COPYABLE (ConfigDirectory)
};
