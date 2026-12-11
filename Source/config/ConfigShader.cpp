#include "ConfigShader.h"

ConfigShader::ConfigShader (jam::Identifier treeType)
    : ConfigDirectory (jam::Model (treeType))
{
}

jam::String ConfigShader::loadFromPath (const juce::var& path)
{
    const juce::File dir { ConfigDirectory::Shaders::getPath (jam::Strings::getView (path.toString())) };
    const auto presetFiles (dir.findChildFiles (
        juce::File::findFiles,
        false,
        jam::VulkanShaderFormat::getExtension().at (jam::VulkanShaderFormat::slang).toJuceString()));
    const auto presetFile { not presetFiles.isEmpty() ? presetFiles.getReference (0)
                                                      : juce::File() };
    const auto preset { jam::VulkanShaderPreset::parse (jam::Strings::getView (presetFile.loadFileAsString())) };
    const int format { preset.passes.isEmpty() ? jam::VulkanShaderFormat::shadertoy
                                               : jam::VulkanShaderFormat::slang };

    setValuesFrom (jam::VulkanShaderFormat::load (format, jam::Identifier { getType() }, dir));
    setProperty (Id::shaderFormat, format, nullptr);
    setProperty (Id::path, jam::PropertyValue { jam::String { dir.getFullPathName() } }, nullptr);

    sendPropertyChangeMessage (jam::Identifier::toType (Id::graphics));

    return {};
}
