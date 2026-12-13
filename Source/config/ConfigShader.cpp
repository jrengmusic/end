#include "ConfigShader.h"

ConfigShader::ConfigShader (jam::Identifier treeType)
    : ConfigDirectory (jam::Properties (treeType))
{
}

jam::String ConfigShader::loadFromPath (const jam::PropertyValue& path)
{
    const juce::File dir { ConfigDirectory::Shaders::getPath (jam::Strings::getView (jam::PropertyConvert::toString (path))) };
    const auto presetFiles (dir.findChildFiles (
        juce::File::findFiles,
        false,
        jam::VulkanShaderFormat::getExtension().at (jam::VulkanShaderFormat::slang).toJuceString()));
    const auto presetFile { not presetFiles.isEmpty() ? presetFiles.getReference (0)
                                                      : juce::File() };
    const auto preset { jam::VulkanShaderPreset::parse (jam::Strings::getView (presetFile.loadFileAsString())) };
    const int format { preset.passes.isEmpty() ? jam::VulkanShaderFormat::shadertoy
                                               : jam::VulkanShaderFormat::slang };

    jam::Properties::setValuesFrom (*this, jam::VulkanShaderFormat::load (format, jam::Identifier { getType() }, dir));
    setProperty (Id::shaderFormat, jam::PropertyValue { format }, nullptr);
    setProperty (Id::path, jam::PropertyValue { jam::String { dir.getFullPathName() } }, nullptr);

    sendPropertyChangeMessage (jam::Identifier::toType (Id::graphics));

    return {};
}
