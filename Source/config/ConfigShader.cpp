#include "ConfigShader.h"

ConfigShader::ConfigShader (jam::Identifier treeType)
    : ConfigDirectory (juce::ValueTree (treeType.toJuceIdentifier()))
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

    setValuesFrom (jam::VulkanShaderFormat::load (format, jam::Identifier { state.getType() }, dir));
    state.setProperty (Id::shaderFormat.toJuceIdentifier(), format, nullptr);
    state.setProperty (Id::path.toJuceIdentifier(), dir.getFullPathName(), nullptr);

    state.sendPropertyChangeMessage (jam::Identifier::toType (Id::graphics).toJuceIdentifier());

    return {};
}
