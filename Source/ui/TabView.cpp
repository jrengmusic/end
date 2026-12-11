#include "ui/TabView.h"
#include "plugins/Nexus.h"

TabView::TabView (jam::Model& newModel, jam::Model existingState)
    : jam::MatrixComponent (newModel, existingState)
{
    model.createAndAddParameter<jam::ParameterText> (state, Id::name, jam::PropertyConvert::toString (state.getProperty (Id::name)));
    addChildrenFromState();
}

//==============================================================================
void TabView::add()
{
    jam::UUID uuid {};

    MatrixComponent::add (uuid, createChild (uuid));
    focusPane (get (uuid));
}

void TabView::addPane (const jam::Identifier& edge)
{
    if (edge.isValid())
        split (edge);
    else
        add();

    loadPlugin();
}

void TabView::loadPlugin()
{
    getFocusedPane().getValueTree().setProperty (Id::plugin, jam::PropertyValue { jam::String { Nexus::getInstance()->getOrCreatePlugin().getFullPathName() } }, nullptr);
}

//==============================================================================
std::unique_ptr<jam::OwnedComponent> TabView::createChild (jam::UUID uuid)
{
    auto child { std::make_unique<EditorView> (model, state, uuid) };

    setCornerMenus (*child);

    return child;
}

std::unique_ptr<jam::OwnedComponent> TabView::createChild (const jam::Model& row)
{
    auto child { std::make_unique<EditorView> (model, row) };

    setCornerMenus (*child);

    return child;
}

void TabView::setCornerMenus (EditorView& child)
{
    child.setCornerMenuFactory ([this] { return buildAreaOptionsMenu(); });
    child.setCornerMenuAction ([this] (int result) { handleAreaOptionsResult (result); });
}

//==============================================================================
void TabView::childRemoved (jam::UUID uuid, const jam::Model& row)
{
    MatrixComponent::childRemoved (uuid, row);
    Nexus::getInstance()->getSession (jam::UUID { jam::PropertyConvert::toInt64 (state.getParent().getProperty (Id::uuid)) }).removePlugin (uuid);

    if (getNumChildren() == 0)
        state.getParent().removeChild (state, nullptr);
}

//==============================================================================
jam::UUID TabView::join (const jam::Identifier& direction)
{
    return MatrixComponent::join (getFocusedChild(), direction);
}

void TabView::swap (const jam::Identifier& direction)
{
    const auto target { getNeighbour (getFocusedChild(), direction) };

    if (target != jam::UUID::none())
        MatrixComponent::swap (getFocusedChild(), target);
}

//==============================================================================
EditorView& TabView::get (jam::UUID uuid)
{
    return static_cast<EditorView&> (MatrixComponent::get (uuid));
}

EditorView& TabView::getFocusedPane()
{
    return get (getFocusedChild());
}

jam::Identifier TabView::getEdge (const jam::PaneComponent& pane, juce::Point<int> mouseDownPosition, juce::Point<int> offset) const
{
    const auto corner { pane.getCorner (mouseDownPosition) };
    const bool horizontal { std::abs (offset.getX()) > std::abs (offset.getY()) };

    if (not corner.isEmpty()
        and (std::abs (offset.getX()) >= splitDragThreshold or std::abs (offset.getY()) >= splitDragThreshold))
        return horizontal ? (corner.getX() == 0 ? Id::left : Id::right)
                          : (corner.getY() == 0 ? Id::top : Id::bottom);

    return {};
}

bool TabView::isHorizontal (const jam::Identifier& edge) noexcept
{
    return edge == Id::left or edge == Id::right;
}

bool TabView::isInward (const jam::Identifier& edge, juce::Point<int> offset) const
{
    const bool horizontal { isHorizontal (edge) };

    return isLow (map::Position::getInstance()->get (jam::Strings::getView (edge))) == ((horizontal ? offset.getX() : offset.getY()) > 0);
}

const jam::HashMap<jam::Identifier, juce::CommandID>& TabView::getJoinCommands()
{
    static const jam::HashMap<jam::Identifier, juce::CommandID> joinDirections
    {
        { Id::left, map::CommandId::joinLeft },
        { Id::bottom, map::CommandId::joinDown },
        { Id::top, map::CommandId::joinUp },
        { Id::right, map::CommandId::joinRight }
    };

    return joinDirections;
}

//==============================================================================
static jam::PaneComponent* getPane (const jam::MouseEvent& event)
{
    const auto* original { jam::Component::findByUUID (event.originalComponent) };

    return original != nullptr ? original->findParentComponentOfClass<jam::PaneComponent>() : nullptr;
}

void TabView::mouseDrag (const jam::MouseEvent& event)
{
    if (auto* pane { getPane (event) }; pane != nullptr)
    {
        if (getEdge (*pane, pane->getLocalPoint (nullptr, event.getMouseDownScreenPosition()), event.getOffsetFromDragStart()).isValid())
            showPreview();
        else
            preview.setVisible (false);
    }
}

void TabView::mouseUp (const jam::MouseEvent& event)
{
    preview.setVisible (false);

    if (auto* pane { getPane (event) }; pane != nullptr)
    {
        const auto offset { event.getOffsetFromDragStart() };
        const auto edge { getEdge (*pane, pane->getLocalPoint (nullptr, event.getMouseDownScreenPosition()), offset) };

        if (edge.isValid())
        {
            if (isInward (edge, offset))
            {
                commandManager->invokeDirectly (isHorizontal (edge) ? map::CommandId::splitVertical : map::CommandId::splitHorizontal, false);
            }
            else
            {
                commandManager->invokeDirectly (getJoinCommands().at (edge), false);
            }
        }
    }
}

//==============================================================================
TabView::Preview::Preview (TabView& newOwner)
    : owner (newOwner)
{
    setOpaque (false);
    setInterceptsMouseClicks (false, false);
}

void TabView::Preview::paint (jam::Graphics& g)
{
    owner.paintPreview (g);
}

void TabView::showPreview()
{
    if (auto* peer { getPeer() })
    {
        if (not preview.isOnDesktop())
            preview.addToDesktop (jam::ComponentPeer::windowIgnoresMouseClicks | jam::ComponentPeer::windowIgnoresKeyPresses, peer->getNativeHandle());

        preview.setBounds (peer->getAreaCoveredBy (getUUID()));
        preview.setVisible (true);
        preview.toFront (false);
        preview.repaint();
    }
}

void TabView::paintPreview (jam::Graphics& g)
{
    const auto& source { jam::Desktop::getInstance().getMouseInputSource() };
    const auto* componentUnderMouse { jam::Component::findByUUID (source.getComponentUnderMouse()) };

    if (source.isDragging() and componentUnderMouse != nullptr)
    {
        if (auto* pane { componentUnderMouse->findParentComponentOfClass<jam::PaneComponent>() })
        {
            const auto mouseDownPosition { pane->getLocalPoint (nullptr, source.getLastMouseDownPosition()).toInt() };
            const auto cursor { pane->getLocalPoint (nullptr, source.getScreenPosition()).toInt() };
            const auto edge { getEdge (*pane, mouseDownPosition, cursor - mouseDownPosition) };

            if (edge.isValid())
            {
                const bool horizontal { isHorizontal (edge) };

                if (isInward (edge, cursor - mouseDownPosition))
                    paintSplitPreview (g, edge, horizontal ? static_cast<float> (cursor.x) / static_cast<float> (pane->getWidth())
                                                                      : static_cast<float> (cursor.y) / static_cast<float> (pane->getHeight()));
                else
                    paintJoinPreview (g, edge);
            }
        }
    }
}

static constexpr std::string_view sizeSeparator { " x " };

void TabView::paintSplitPreview (jam::Graphics& g, const jam::Identifier& edge, float position)
{
    const auto focusedBounds { get (getFocusedChild()).getBounds() };
    const bool splitVertical { isHorizontal (edge) };
    const int splitLine { splitVertical
                              ? focusedBounds.getX() + static_cast<int> (position * static_cast<float> (focusedBounds.getWidth()))
                              : focusedBounds.getY() + static_cast<int> (position * static_cast<float> (focusedBounds.getHeight())) };
    const auto head { splitVertical ? focusedBounds.withRight (splitLine) : focusedBounds.withBottom (splitLine) };
    const auto tail { splitVertical ? focusedBounds.withLeft (splitLine) : focusedBounds.withTop (splitLine) };

    const jam::String message { jam::String { head.getWidth() } + sizeSeparator + jam::String { head.getHeight() }
                                 + jam::regionSeparator
                                 + jam::String { tail.getWidth() } + sizeSeparator + jam::String { tail.getHeight() } };

    jam::drawMessageOverlay (g, *this, focusedBounds, message, ENDStyle::getInstance()->getOverlayFont(), splitLine, splitVertical,
                             jam::Strings::getView (ConfigModel::getInstance()->getRowValue (jam::Identifier::toType (Id::pane), Id::splitLine).toString()));
}

void TabView::paintJoinPreview (jam::Graphics& g, const jam::Identifier& edge)
{
    const auto focusedBounds { get (getFocusedChild()).getBounds() };
    const auto target { getNeighbour (getFocusedChild(), edge) };

    if (target != jam::UUID::none())
    {
        const auto targetBounds { get (target).getBounds() };
        const auto merged { focusedBounds.getUnion (targetBounds) };

        const jam::String message { jam::String { merged.getWidth() } + sizeSeparator + jam::String { merged.getHeight() } };

        jam::drawMessageOverlay (g, *this, targetBounds, message, ENDStyle::getInstance()->getOverlayFont());
    }
}

//==============================================================================
juce::PopupMenu TabView::buildAreaOptionsMenu()
{
    const auto focused { getFocusedChild() };

    juce::PopupMenu menu;

    menu.addSectionHeader ("Area Options");
    menu.addItem (static_cast<int> (AreaOption::splitVertical), "Vertical Split");
    menu.addItem (static_cast<int> (AreaOption::splitHorizontal), "Horizontal Split");
    menu.addSeparator();
    menu.addItem (static_cast<int> (AreaOption::joinLeft), "Join Left", getNeighbour (focused, Id::left) != jam::UUID::none());
    menu.addItem (static_cast<int> (AreaOption::joinRight), "Join Right", getNeighbour (focused, Id::right) != jam::UUID::none());
    menu.addItem (static_cast<int> (AreaOption::joinUp), "Join Up", getNeighbour (focused, Id::top) != jam::UUID::none());
    menu.addItem (static_cast<int> (AreaOption::joinDown), "Join Down", getNeighbour (focused, Id::bottom) != jam::UUID::none());
    menu.addSeparator();
    menu.addItem (static_cast<int> (AreaOption::swapLeft), "Swap Left", getNeighbour (focused, Id::left) != jam::UUID::none());
    menu.addItem (static_cast<int> (AreaOption::swapRight), "Swap Right", getNeighbour (focused, Id::right) != jam::UUID::none());
    menu.addItem (static_cast<int> (AreaOption::swapUp), "Swap Up", getNeighbour (focused, Id::top) != jam::UUID::none());
    menu.addItem (static_cast<int> (AreaOption::swapDown), "Swap Down", getNeighbour (focused, Id::bottom) != jam::UUID::none());

    return menu;
}

void TabView::handleAreaOptionsResult (int result)
{
    static const jam::HashMap<int, juce::CommandID> areaOptions
    {
        { static_cast<int> (AreaOption::splitVertical), map::CommandId::splitVertical },
        { static_cast<int> (AreaOption::splitHorizontal), map::CommandId::splitHorizontal },
        { static_cast<int> (AreaOption::joinLeft), map::CommandId::joinLeft },
        { static_cast<int> (AreaOption::joinRight), map::CommandId::joinRight },
        { static_cast<int> (AreaOption::joinUp), map::CommandId::joinUp },
        { static_cast<int> (AreaOption::joinDown), map::CommandId::joinDown },
        { static_cast<int> (AreaOption::swapLeft), map::CommandId::swapLeft },
        { static_cast<int> (AreaOption::swapRight), map::CommandId::swapRight },
        { static_cast<int> (AreaOption::swapUp), map::CommandId::swapUp },
        { static_cast<int> (AreaOption::swapDown), map::CommandId::swapDown }
    };

    const auto found { areaOptions.find (result) };

    if (found != areaOptions.end())
    {
        const auto& [option, action] { *found };
        commandManager->invokeDirectly (action, false);
    }
}
