#pragma once
#include <jam.h>
#include "generated/Generated.h"
#include "config/ConfigModel.h"

/**
 * @class ENDStyle
 * @brief Applies the theme, the appearance and the painters of END to the default style of jam::StyleManager.
 *
 * It listens to the config and to the dark mode setting of the desktop, so a change of either one applies at once.
 */
class ENDStyle
    : public jam::Instance<ENDStyle>
    , private jam::Properties::Listener
    , private jam::Desktop::DarkModeSettingListener
{
public:
    /** @brief Creates the style manager from the theme config, registers the painters, applies the theme, and starts to listen. */
    ENDStyle();
    /** @brief Stops listening to the dark mode setting and the config. */
    ~ENDStyle() override;

    /** @brief Returns the font of the message overlay. @return The overlay font of the default style. */
    jam::Font getOverlayFont() const;
    /**
     * @brief Returns the depth of the tab bar.
     *
     * The bar is hidden when it has one tab or none, unless the alwaysVisible row of the tab config is true.
     *
     * @param tabs  Component that owns the bar.
     * @return Depth in logical pixels, or 0 when the bar is hidden.
     */
    int getTabBarDepth (const jam::TabbedComponent& tabs) const;
    /** @brief Returns the side of the tab bar that the tab config names. @return Value of `map::Position`. */
    int getTabPosition() const;

private:
    /** @brief Holds a `map::ButtonState` instance, constructed in place. */
    jam::SharedInstance<map::ButtonState> buttonState { std::in_place };
    /** @brief Holds a `map::Position` instance, constructed in place. */
    jam::SharedInstance<map::Position> position { std::in_place };
    /** @brief Style manager of the application. The constructor creates it. */
    jam::SharedInstance<jam::StyleManager> styleManager;

    /** @brief Config of the application. */
    ConfigModel& config { *ConfigModel::getInstance() };
    /** @brief Segments of each flex SVG of the theme, keyed by name. loadGraphics() replaces them. */
    jam::HashMap<jam::Identifier, jam::Svg::Flex::Segments> graphics;
    /** @brief Callbacks for the theme, appearance and tab changes. propertyChanged() runs them through ConfigModel::applyEvents(). */
    ConfigModel::Events events;

    /**
     * @brief Runs the callback of the changed config value.
     *
     * @param tree      Tree whose property changed.
     * @param property  Property that changed.
     */
    void propertyChanged (jam::Properties& tree, const jam::Identifier& property) override;
    /** @brief Applies the appearance again when the config selects the automatic appearance. */
    void darkModeSettingChanged() override;

    /** @brief Registers the callbacks of the theme, appearance and tab config. */
    void registerEvents();
    /** @brief Registers the painters of the tab bar, the tab buttons and the tab labels, and the text of the tab names. */
    void registerTabPainters();
    /** @brief Registers the painters of the panes and the pane edges. */
    void registerPanePainters();
    /** @brief Registers the font of the popup menus, and the painters of their items and headers. */
    void registerMenuPainters();
    /**
     * @brief Draws the flex SVG of the state of a tab button. Draws nothing when the theme has none for the state.
     *
     * @param g       Graphics context.
     * @param style   Style that gives the appearance colours.
     * @param button  Tab button to draw.
     */
    void drawTabButton (jam::Graphics& g, const jam::StyleSheet& style, const jam::ButtonSVG& button) const;
    /** @brief Builds the segments of each flex SVG of the theme config. */
    void loadGraphics();
    /** @brief Applies the appearance of the display config to the default style, and gives that style to the desktop. */
    void setAppearance();
    /** @brief Applies the font rasterization, the embolden setting, the graphics and the appearance of the current theme. */
    void setTheme();

    JAM_DECLARE_NON_COPYABLE (ENDStyle)
};
