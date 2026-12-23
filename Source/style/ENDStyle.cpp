#include "ENDStyle.h"

static bool isPaneFocused (const jam::PaneComponent& pane)
{
    return jam::PropertyConvert::toBool (pane.getPropertyValue (Id::focus));
}

static jam::Rectangle<float> getPaneArea (const jam::StyleSheet& style, const jam::PaneComponent& pane)
{
    return pane.getLocalBounds().toFloat().reduced (style.getMetric<float> (Id::paneComponentPadding) + style.getMetric<float> (Id::paneComponentLineThickness));
}

static jam::AffineTransform getVerticalTransform (int position, jam::Rectangle<float> bounds)
{
    const auto transform { position == map::Position::left
                               ? jam::AffineTransform::rotation (-jam::Utilities::halfPi<float>).translated (0.0f, bounds.getHeight())
                               : jam::AffineTransform::rotation (jam::Utilities::halfPi<float>).translated (bounds.getWidth(), 0.0f) };

    return transform.translated (bounds.getX(), bounds.getY());
}

static jam::Rectangle<float> setRotation (jam::Graphics& g, int position, jam::Rectangle<float> bounds)
{
    g.addTransform (getVerticalTransform (position, bounds));

    return { 0.0f, 0.0f, bounds.getHeight(), bounds.getWidth() };
}

static jam::Rectangle<float> setBarRotation (jam::Graphics& g, const jam::ButtonBar& bar, jam::Rectangle<int> area)
{
    if (bar.isVertical()) return setRotation (g, bar.getPosition(), area.toFloat());

    return area.toFloat();
}

ENDStyle::ENDStyle()
{
    registerEvents();
    styleManager.create (jam::ResourceFetchers { BinaryData::fetcher },
                         config.getChildWithName (jam::Identifier::toType (Id::themes)));

    registerTabPainters();
    registerPanePainters();
    registerMenuPainters();
    setTheme();

    config.addListener (this);
    jam::Desktop::getInstance().addDarkModeSettingListener (this);
}

ENDStyle::~ENDStyle()
{
    jam::Desktop::getInstance().removeDarkModeSettingListener (this);
    config.removeListener (this);
}

void ENDStyle::darkModeSettingChanged()
{
    const jam::String appearanceName { jam::PropertyConvert::toString (config.getRowValue (jam::Identifier::toType (Id::display), Id::appearance)) };

    if (map::Appearance::getInstance()->get (appearanceName) == map::Appearance::automatic)
        setAppearance();
}

void ENDStyle::propertyChanged (jam::Properties& tree, const jam::Identifier& property)
{
    ConfigModel::applyEvents (events, tree, property);
}

void ENDStyle::registerEvents()
{
    events.add (jam::Identifier::toType (Id::theme),
                [this] (const jam::Identifier&, jam::Properties&)
                {
                    styleManager->registerStyle (config.getChildWithName (jam::Identifier::toType (Id::themes)));
                    setTheme();
                });

    events.add (jam::Identifier::toType (Id::appearance),
                [this] (const jam::Identifier&, jam::Properties&)
                {
                    setAppearance();
                });

    events.add (jam::Identifier::toType (Id::tab),
                [this] (const jam::Identifier&, jam::Properties&)
                {
                    setAppearance();
                });
}

void ENDStyle::setTheme()
{
    auto& style { styleManager->getDefaultStyle() };

    style.setFontRasterization();
    style.setEmbolden();
    loadGraphics();
    setAppearance();
}

void ENDStyle::setAppearance()
{
    auto& style { styleManager->getDefaultStyle() };
    const jam::String appearanceName { jam::PropertyConvert::toString (config.getRowValue (jam::Identifier::toType (Id::display), Id::appearance)) };

    jam::StyleManager::setAppearance (style, appearanceName);
    jam::Desktop::getInstance().setDefaultStyle (&style);
}

void ENDStyle::loadGraphics()
{
    jam::HashMap<jam::Identifier, jam::Svg::Flex::Segments> newGraphics;

    jam::Properties::forEachProperty (jam::Properties::getChildWithName (config, jam::Identifier::toType (Id::flex)),
        [&newGraphics] (const jam::Identifier& propertyName, const jam::PropertyValue& value)
        {
            newGraphics.set (propertyName, jam::Svg::Flex::getSegments (jam::Strings::getView (jam::PropertyConvert::toString (value)), {}));
        });

    graphics = std::move (newGraphics);
}

jam::Font ENDStyle::getOverlayFont() const
{
    return styleManager->getDefaultStyle().getFont (Id::overlay);
}

int ENDStyle::getTabBarDepth (const jam::TabbedComponent& tabs) const
{
    const auto& style { styleManager->getDefaultStyle() };
    const bool alwaysVisible { jam::PropertyConvert::toBool (config.getRowValue (jam::Identifier::toType (Id::tab), Id::alwaysVisible)) };
    const bool isHidden { tabs.getNumChildren() <= 1 and not alwaysVisible };

    return isHidden ? 0 : jam::toInt (jam::getFontMetrics (style.getFont (Id::tab)).cellHeight * style.getMetric<float> (Id::tabDepth));
}

int ENDStyle::getTabPosition() const
{
    const jam::String positionName { jam::PropertyConvert::toString (config.getRowValue (jam::Identifier::toType (Id::tab), Id::position)) };

    return map::Position::getInstance()->get (positionName);
}

void ENDStyle::drawTabButton (jam::Graphics& g, const jam::StyleSheet& style, const jam::ButtonSVG& button) const
{
    const jam::Identifier stateId { jam::Strings::getView (map::ButtonState::getInstance()->get (jam::ButtonSVG::getState (button, button.isOver(), button.isDown()))) };

    if (graphics.contains (stateId))
    {
        const auto* bar { button.findParentComponentOfClass<jam::ButtonBar>() };
        EXPECT (bar != nullptr);

        jam::Svg::Flex::paint (g, style.getAppearanceColours(), graphics.at (stateId), setBarRotation (g, *bar, button.getLocalBounds()));
    }
}

static void drawTabLabel (const jam::StyleSheet& style, jam::Graphics& g, const jam::Label& label)
{
    g.fillAll (label.findColour (map::ColourId::labelBackgroundColourId));

    if (not label.isBeingEdited())
    {
        g.setFont (style.getFont (Id::tab));
        g.setColour (label.findColour (map::ColourId::labelTextColourId));
        g.drawText (style.getTabText (label.getText()), label.getLocalBounds(), jam::Justification::centred);
    }
}

void ENDStyle::registerTabPainters()
{
    auto& style { styleManager->getDefaultStyle() };

    style.registerPainter (Id::buttonBar, [this] (const jam::Identifier&, const jam::StyleSheet& target, jam::Graphics& g, const jam::ButtonBar& bar, const jam::Rectangle<int>& area)
    {
        jam::Svg::Flex::paint (g, target.getAppearanceColours(), graphics.at (jam::Identifier { jam::Strings::getView (map::FileFlex::getInstance()->get (map::FileFlex::tabBar)) }), setBarRotation (g, bar, area));
    });
    style.registerPainter (Id::buttonBarHighlight, [this] (const jam::Identifier&, const jam::StyleSheet& target, jam::Graphics& g, const jam::ButtonBar& bar, const jam::Rectangle<int>& area)
    {
        jam::Svg::Flex::paint (g, target.getAppearanceColours(), graphics.at (jam::Identifier { jam::Strings::getView (map::FileFlex::getInstance()->get (map::FileFlex::tabHighlight)) }), setBarRotation (g, bar, area));
    });
    style.registerPainter (Id::tabButton, [this] (const jam::Identifier&, const jam::StyleSheet& target, jam::Graphics& g, const jam::ButtonSVG& button) { drawTabButton (g, target, button); });
    style.registerPainter (Id::tabLabel, [] (const jam::Identifier&, const jam::StyleSheet& target, jam::Graphics& g, const jam::Label& label) { drawTabLabel (target, g, label); });
    style.registerTabText ([this] (const jam::StyleSheet&, std::string_view tabName)
    {
        const bool isUppercase { jam::PropertyConvert::toBool (config.getRowValue (jam::Identifier::toType (Id::tab), Id::uppercase)) };

        return isUppercase ? jam::String { tabName }.toUpperCase() : jam::String { tabName };
    });
}

static void drawPane (const jam::StyleSheet& style, jam::Graphics& g, const jam::PaneComponent& pane)
{
    const bool isFocused { isPaneFocused (pane) };
    const auto area { getPaneArea (style, pane) };
    const auto cornerSize { style.getMetric<float> (Id::paneComponentCornerSize) };

    g.setColour (style.findColour (isFocused ? map::ColourId::paneComponentFocusedBackgroundColourId : map::ColourId::paneComponentBackgroundColourId));
    g.fillRoundedRectangle (area, cornerSize);
    g.setColour (style.findColour (isFocused ? map::ColourId::paneComponentFocusedOutlineColourId : map::ColourId::paneComponentOutlineColourId));
    g.drawRoundedRectangle (area, cornerSize, style.getMetric<float> (Id::paneComponentLineThickness));
}

void ENDStyle::registerPanePainters()
{
    auto& style { styleManager->getDefaultStyle() };

    style.registerPainter (Id::pane, [] (const jam::Identifier&, const jam::StyleSheet& target, jam::Graphics& g, const jam::PaneComponent& pane) { drawPane (target, g, pane); });
    style.registerPainter (Id::paneEdge, [this] (const jam::Identifier&, const jam::StyleSheet& target, jam::Graphics& g, const jam::PaneEdge& edge)
    {
        const auto seam { edge.getSeam().toFloat() };

        jam::Svg::Flex::paint (g, target.getAppearanceColours(), graphics.at (Id::resizerBar), seam.getWidth() < seam.getHeight() ? setRotation (g, map::Position::left, seam) : seam);
    });
}

static const jam::String& getMenuItemIcon (int itemID)
{
    static const jam::String noIcon;
    static const jam::HashMap<int, jam::String> menuItemIcons {
        { map::CommandId::splitVertical, BinaryData::getString (files::splitVerticalNormal) },
        { map::CommandId::splitHorizontal, BinaryData::getString (files::splitHorizontalNormal) },
        { map::CommandId::joinLeft, BinaryData::getString (files::joinCellsVerticalNormal) },
        { map::CommandId::joinRight, BinaryData::getString (files::joinCellsVerticalNormal) },
        { map::CommandId::joinUp, BinaryData::getString (files::joinCellsHorizontalNormal) },
        { map::CommandId::joinDown, BinaryData::getString (files::joinCellsHorizontalNormal) }
    };

    if (menuItemIcons.contains (itemID)) return menuItemIcons.at (itemID);

    return noIcon;
}

static jam::Colour getMenuItemColour (const jam::StyleSheet& style, bool isHighlighted, const jam::PopupMenu::Item& item)
{
    if (isHighlighted and item.isEnabled)
    {
        return style.findColour (map::ColourId::popupMenuHighlightedTextColourId);
    }

    if (item.isTicked)
    {
        return style.findColour (map::ColourId::popupMenuHeaderTextColourId);
    }

    const auto textColour { item.colour != jam::Colour() ? item.colour : style.findColour (map::ColourId::popupMenuTextColourId) };

    return textColour.withMultipliedAlpha (item.isEnabled ? 1.0f : style.getMetric<float> (Id::popupMenuDisabledAlpha));
}

static void drawMenuItemTick (const jam::StyleSheet& style, jam::Graphics& g, jam::Rectangle<float> area)
{
    static const jam::Path tick { jam::Path::parseSvg ("M43 11L16.875 37L5 25.1818") };

    const auto inset { area.getWidth() / static_cast<float> (style.getMetric<int> (Id::popupMenuTickInsetDivisor)) };

    g.strokePath (tick, jam::PathStrokeType (style.getMetric<float> (Id::popupMenuTickThickness)), tick.getTransformToScaleToFit (area.reduced (inset), true));
}

static void drawMenuItemArrow (const jam::StyleSheet& style, jam::Graphics& g, jam::Point<float> start, float height)
{
    static constexpr float half { 0.5f };

    jam::Path arrow;
    arrow.startNewSubPath (start.x, start.y - height * half);
    arrow.lineTo (start.x + height * style.getMetric<float> (Id::popupMenuArrowScale), start.y);
    arrow.lineTo (start.x, start.y + height * half);

    g.strokePath (arrow, jam::PathStrokeType (style.getMetric<float> (Id::popupMenuArrowThickness)));
}

static void drawMenuItem (const jam::StyleSheet& style, jam::Graphics& g, const jam::Rectangle<int>& area, bool isHighlighted, const jam::PopupMenu::Item& item)
{
    const auto itemArea { area.reduced (style.getMetric<int> (Id::popupMenuItemInset)) };
    const auto font { style.getPopupMenuFont() };
    const auto metrics { jam::getFontMetrics (font) };
    const auto& icon { getMenuItemIcon (item.itemID) };
    const bool hasSubMenu { item.hasActiveSubMenu() };
    auto content { itemArea.reduced (jam::Utilities::findMinimum (style.getMetric<int> (Id::popupMenuItemTextInset), area.getWidth() / style.getMetric<int> (Id::popupMenuItemTextInsetDivisor)), 0) };

    if (isHighlighted and item.isEnabled)
    {
        g.setColour (style.findColour (map::ColourId::popupMenuHighlightedBackgroundColourId));
        g.fillRect (itemArea);
    }

    g.setFont (font);
    g.setColour (getMenuItemColour (style, isHighlighted, item));

    const auto iconArea { content.removeFromLeft (content.getHeight()).toFloat() };

    if (icon.isNotEmpty())
    {
        g.fillPath (jam::Svg::getPath (icon, iconArea));
        content.removeFromLeft (jam::toInt (iconArea.getHeight() * style.getMetric<float> (Id::popupMenuIconGapRatio)));
    }
    else if (item.isTicked)
    {
        drawMenuItemTick (style, g, iconArea);
    }

    if (hasSubMenu)
    {
        const auto arrowHeight { style.getMetric<float> (Id::popupMenuArrowScale) * metrics.baseline };
        const auto arrowArea { content.removeFromRight (static_cast<int> (arrowHeight)) };

        drawMenuItemArrow (style, g, jam::Point<int> { arrowArea.getX(), arrowArea.getCentreY() }.toFloat(), arrowHeight);
    }

    content.removeFromRight (style.getMetric<int> (Id::popupMenuArrowTextGap));
    g.drawFittedText (jam::Strings::getView (item.text), content, jam::Justification::centredLeft, 1);

    if (item.shortcutKeyDescription.isNotEmpty())
    {
        g.setFont (font.withHeight (metrics.cellHeight * style.getMetric<float> (Id::popupMenuShortcutFontScale)).withHorizontalScale (style.getMetric<float> (Id::popupMenuShortcutHorizontalScale)));
        g.drawText (jam::Strings::getView (item.shortcutKeyDescription), content, jam::Justification::centredRight, true);
    }
}

static void drawMenuHeader (const jam::StyleSheet& style, jam::Graphics& g, const jam::Rectangle<int>& area, const jam::PopupMenu::Item& item)
{
    const auto height { static_cast<int> (static_cast<float> (area.getHeight()) * style.getMetric<float> (Id::popupMenuHeaderHeightRatio)) };
    const auto textArea { area.withHeight (height).withTrimmedLeft (style.getMetric<int> (Id::popupMenuHeaderLeft)).withTrimmedRight (style.getMetric<int> (Id::popupMenuHeaderRight)) };

    g.setFont (style.getFont (Id::bold).withHeight (jam::getFontMetrics (style.getPopupMenuFont()).cellHeight));
    g.setColour (style.findColour (map::ColourId::popupMenuHeaderTextColourId));
    g.drawFittedText (jam::Strings::getView (item.text), textArea, jam::Justification::bottomLeft, 1);
}

void ENDStyle::registerMenuPainters()
{
    auto& style { styleManager->getDefaultStyle() };

    style.registerPopupMenuFont ([] (const jam::StyleSheet& target) { return target.getFont (Id::tab); });
    style.registerPainter (Id::popupMenuItem, [] (const jam::Identifier&, const jam::StyleSheet& target, jam::Graphics& g, const jam::Rectangle<int>& area, bool isHighlighted, const jam::PopupMenu::Item& item) { drawMenuItem (target, g, area, isHighlighted, item); });
    style.registerPainter (Id::popupMenuHeader, [] (const jam::Identifier&, const jam::StyleSheet& target, jam::Graphics& g, const jam::Rectangle<int>& area, bool, const jam::PopupMenu::Item& item) { drawMenuHeader (target, g, area, item); });
}
