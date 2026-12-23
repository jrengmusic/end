#include "ConfigShader.h"

ConfigShader::ConfigShader (jam::Identifier treeType)
    : ConfigDirectory (jam::Properties (treeType))
{
}

jam::Strings ConfigShader::loadFromPath (const jam::PropertyValue& path)
{
    const jam::File dir { ConfigDirectory::Shaders::getPath (jam::Strings::getView (jam::PropertyConvert::toString (path))) };
    const auto presetFile { jam::VulkanShaderFormat::findPresetFile (dir) };
    const auto preset { jam::VulkanShaderPreset::parse (jam::Strings::getView (presetFile.loadFileAsString())) };
    const auto format { preset.passes.isEmpty() ? jam::VulkanShaderFormat::Format::shadertoy
                                                : jam::VulkanShaderFormat::Format::slang };

    jam::Properties::setValuesFrom (*this, jam::VulkanShaderFormat::load (format, getType(), dir));
    setProperty (Id::shaderFormat, jam::PropertyValue { static_cast<int> (format) }, nullptr);
    setProperty (Id::path, jam::PropertyValue { dir.getFullPathName() }, nullptr);

    sendPropertyChangeMessage (jam::Identifier::toType (Id::graphics));

    return {};
}
