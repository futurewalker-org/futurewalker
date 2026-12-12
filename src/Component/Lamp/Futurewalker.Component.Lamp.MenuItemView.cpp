// SPDX-License-Identifier: MPL-2.0

#include "Futurewalker.Component.Lamp.MenuItemView.hpp"

#include "Futurewalker.Application.ContainerView.hpp"
#include "Futurewalker.Application.PaddingView.hpp"
#include "Futurewalker.Application.FlexLayout.hpp"
#include "Futurewalker.Application.ConstrainedView.hpp"

namespace FW_LAMP_DETAIL_NS
{
auto MenuItemView::Make() -> Shared<MenuItemView>
{
    return View::MakeDerived<MenuItemView>();
}

auto MenuItemView::MakeWithContents(Shared<View> const& leadingView, Shared<View> const& middleView, Shared<View> const& trailingView) -> Shared<MenuItemView>
{
    auto view = MenuItemView::Make();
    view->SetLeadingView(leadingView);
    view->SetMiddleView(middleView);
    view->SetTrailingView(trailingView);
    return view;
}

MenuItemView::MenuItemView(PassKey<View> key)
  : View(key)
{
}

auto MenuItemView::GetLeadingView() const -> Shared<View>
{
    return _leadingContainer->GetContent();
}

auto MenuItemView::SetLeadingView(Shared<View> const& leadingView) -> void
{
    _leadingContainer->SetContent(leadingView);
}

auto MenuItemView::GetMiddleView() const -> Shared<View>
{
    return _middleContainer->GetContent();
}

auto MenuItemView::SetMiddleView(Shared<View> const& middleView) -> void
{
    _middleContainer->SetContent(middleView);
}

auto MenuItemView::GetTrailingView() const -> Shared<View>
{
    return _trailingContainer->GetContent();
}

auto MenuItemView::SetTrailingView(Shared<View> const& trailingView) -> void
{
    _trailingContainer->SetContent(trailingView);
}

auto MenuItemView::Initialize() -> void
{
    _leadingContainer = ContainerView::Make();
    _middleContainer = ContainerView::Make();
    _trailingContainer = ContainerView::Make();

    auto flex = FlexLayout::Make();
    flex->SetDirection(FlexLayoutDirection::Row);
    flex->SetMainAxisSize(FlexLayoutMainAxisSize::Max);
    flex->SetCrossAxisSize(FlexLayoutCrossAxisSize::Min);
    flex->SetCrossAxisAlignment(FlexLayoutCrossAxisAlignment::Stretch);
    flex->AddChild(_leadingContainer);
    flex->AddChild(_middleContainer);
    flex->AddChild(_trailingContainer);
    FlexLayout::SetChildGrowFactor(_middleContainer, 1);
    FlexLayout::SetChildShrinkFactor(_middleContainer, 1);
    FlexLayout::SetChildMainAxisFlexibility(_middleContainer, FlexLayoutMainAxisFlexibility::Expand);

    _paddingView = PaddingView::MakeWithPaddingAndContent(EdgeInsets(), flex);

    FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_FUNCTION(AxisConstraints, AttributeHeightConstraints, [](Dp const& s) { return AxisConstraints::MakeUnbounded(s); }, MenuItemViewStyle::MinimumHeight);
    auto constrainedView = ConstrainedView::MakeWithContent(_paddingView);
    constrainedView->SetHeightConstraints(AttributeHeightConstraints);

    AddChildBack(constrainedView);

    _itemPadding.BindAndConnectAttribute(*this, &MenuItemView::ReceiveAttributeEvent, MenuItemViewStyle::Padding);

    UpdatePadding();
}

auto MenuItemView::ReceiveAttributeEvent(Event<>& event) -> Bool
{
    if (event.Is<AttributeEvent::Invalidated>())
    {
        UpdatePadding();
    }
    return false;
}

auto MenuItemView::UpdatePadding() -> void
{
    auto const padding = _itemPadding.GetValueOrDefault();

    _paddingView->SetPadding(padding.GetVertical());

    if (GetLeadingView())
    {
        FlexLayout::SetChildMargin(_leadingContainer, EdgeInsets(padding.leading, 0, 0, 0));
    }

    FlexLayout::SetChildMargin(_middleContainer, padding.GetHorizontal());

    if (GetTrailingView())
    {
        FlexLayout::SetChildMargin(_trailingContainer, EdgeInsets(0, 0, padding.trailing, 0));
    }
}
}
