#pragma once
#include <JuceHeader.h>
#include "generated/Generated.h"
#include "config/ConfigModel.h"

class ENDStyle
    : public jam::Instance<ENDStyle>
    , private juce::ValueTree::Listener
    , private juce::DarkModeSettingListener
{
public:
    ENDStyle();
    ~ENDStyle() override;

    void initialiseStyle();

    juce::FontOptions getOverlayFont() const;
    int getTabBarDepth (const jam::TabbedComponent& tabs) const;
    int getTabPosition() const;

private:
    jam::SharedInstance<map::ButtonState> buttonState { std::in_place };
    jam::SharedInstance<map::Position> position { std::in_place };
    jam::SharedInstance<jam::StyleManager> styleManager;

    ConfigModel& config { *ConfigModel::getInstance() };
    jam::HashMap<jam::Identifier, jam::Svg::Flex::Segments> graphics;
    ConfigModel::Events events;

    void valueTreePropertyChanged (juce::ValueTree& tree, const juce::Identifier& property) override;
    void darkModeSettingChanged() override;

    void registerEvents();
    void registerTabPainters();
    void registerPanePainters();
    void registerMenuPainters();
    void drawTabButton (jam::Graphics& g, const jam::StyleSheet& style, const jam::ButtonSVG& button) const;
    void loadGraphics();
    void setAppearance();
    void setTheme();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ENDStyle)
};
