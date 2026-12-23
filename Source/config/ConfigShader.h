#pragma once
#include "ConfigDirectory.h"

/**
    @brief Shader source model — @c ConfigDirectory subclass that is a
           single shader tree (BACKGROUND or POST_PROCESSING).

    The constructor gives an empty tree of the given type to the
    @c ConfigDirectory base. The tree stays empty until @c loadFromPath
    reads the active shader project directory. An empty project is a valid
    initial state, not an error.

    After construction, @c ConfigModel appends each instance directly
    under the GRAPHICS child. The two instances are siblings under GRAPHICS.

    @c loadFromPath reads GLSL from disk into this tree. No shader source comes from
    BinaryData.

    @see ConfigDirectory
    @see ConfigModel
*/
class ConfigShader : public ConfigDirectory
{
public:
    /** @brief Constructs with an empty shader tree of the given type.
     *  @param treeType  Tree type identifier (jam::Identifier::toType (Id::background) or jam::Identifier::toType (Id::postProcessing)).
     */
    explicit ConfigShader (jam::Identifier treeType);

    /** @brief Defaulted. The owning ConfigModel destroys this object. */
    ~ConfigShader() override = default;

    /** @brief Reads the GLSL source of the active shader project into this tree.
     *
     *  Finds the shader directory through @c ConfigDirectory::Shaders::getPath.
     *  Reads the preset file that @c jam::VulkanShaderFormat::findPresetFile() returns for that directory,
     *  and parses it with @c jam::VulkanShaderPreset::parse(). The format is
     *  @c jam::VulkanShaderFormat::Format::slang when the parsed preset has passes. An
     *  absent preset file, or one without passes, gives
     *  @c jam::VulkanShaderFormat::Format::shadertoy. @c jam::VulkanShaderFormat::load()
     *  reads the directory in that format. This method does not parse
     *  the sources itself.
     *
     *  Overlays the loaded tree on this tree with @c setValuesFrom. Writes
     *  the format to @c Id::shaderFormat, and the full path of the directory
     *  to @c Id::path, on this tree. Sends a property change for
     *  @c jam::Identifier::toType (Id::graphics).
     *
     *  @param path  Active shader project name from ConfigModel.
     *  @return      Always empty. This method reports no error.
     */
    jam::Strings loadFromPath (const jam::PropertyValue& path) override;

private:
    //==========================================================================
    JAM_DECLARE_NON_COPYABLE (ConfigShader)
};
