// SPDX-License-Identifier: MPL-2.0

#include "Futurewalker.Component.Lamp.IconButton.hpp"
#include "Futurewalker.Component.Lamp.IconView.hpp"
#include "Futurewalker.Component.Lamp.ButtonView.hpp"

#include "Futurewalker.Application.PaddingView.hpp"

namespace FW_LAMP_DETAIL_NS
{
auto IconButton::Make() -> Shared<IconButton>
{
    return View::MakeDerived<IconButton>();
}

auto IconButton::MakeWithContent(Shared<View> content) -> Shared<IconButton>
{
    auto button = Make();
    button->SetContent(content);
    return button;
}

auto IconButton::MakeWithIcon(AttributeArg<Icon> const& icon) -> Shared<IconButton>
{
    auto iconView = IconView::MakeWithIcon(icon);
    return MakeWithContent(iconView);
}

auto IconButton::SetContent(Shared<View> content) -> void
{
    if (_paddingView)
    {
        _paddingView->SetContent(content);
    }
}

auto IconButton::GetContent() -> Shared<View>
{
    if (_paddingView)
    {
        return _paddingView->GetContent();
    }
    return {};
}

auto IconButton::SetAllowedButtons(Flags<PointerButtonFlag> const buttons) -> void
{
    if (_buttonView)
    {
        _buttonView->SetAllowedButtons(buttons);
    }
}

auto IconButton::SetAllowedActions(Flags<ButtonViewActionFlag> const actions) -> void
{
    if (_buttonView)
    {
        _buttonView->SetAllowedActions(actions);
    }
}

IconButton::IconButton(PassKey<View> key)
  : View(key)
{
}

auto IconButton::Initialize() -> void
{
    _paddingView = PaddingView::MakeWithPaddingAndContent(IconButtonStyle::Padding, _buttonView);
    _paddingView->SetPadding(IconButtonStyle::Padding);

    _buttonView = ButtonView::MakeWithContent(_paddingView);
    _buttonView->SetBackgroundColor(IconButtonStyle::BackgroundColor);
    _buttonView->SetBackgroundAlpha(IconButtonStyle::BackgroundAlpha);
    _buttonView->SetDisabledBackgroundColor(IconButtonStyle::DisabledBackgroundColor);
    _buttonView->SetDisabledBackgroundAlpha(IconButtonStyle::DisabledBackgroundAlpha);
    _buttonView->SetBorderColor(IconButtonStyle::BorderColor);
    _buttonView->SetBorderAlpha(IconButtonStyle::BorderAlpha);
    _buttonView->SetBorderWidth(IconButtonStyle::BorderWidth);
    _buttonView->SetDisabledBorderColor(IconButtonStyle::DisabledBorderColor);
    _buttonView->SetDisabledBorderAlpha(IconButtonStyle::DisabledBorderAlpha);
    _buttonView->SetDisabledBorderWidth(IconButtonStyle::DisabledBorderWidth);
    _buttonView->SetFocusedBorderColor(IconButtonStyle::FocusedBorderColor);
    _buttonView->SetFocusedBorderAlpha(IconButtonStyle::FocusedBorderAlpha);
    _buttonView->SetFocusedBorderWidth(IconButtonStyle::FocusedBorderWidth);
    _buttonView->SetHighlightColor(IconButtonStyle::HighlightColor);
    _buttonView->SetHoverHighlightAlpha(IconButtonStyle::HoverHighlightAlpha);
    _buttonView->SetPressHighlightAlpha(IconButtonStyle::PressHighlightAlpha);
    _buttonView->SetCornerRadius(IconButtonStyle::CornerRadius);

    FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_VALUE(Dp, AttributeIconSizeCache, {0});
    FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_VALUE(RGBAColor, AttributeIconColorCache, {});
    FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_VALUE(Channel, AttributeIconAlphaCache, {});
    FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_VALUE(RGBAColor, AttributeIconDisabledColorCache, {});
    FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_VALUE(Channel, AttributeIconDisabledAlphaCache, {});

    AttributeNode::SetCache<AttributeIconSizeCache>(*this, IconButtonStyle::IconSize);
    AttributeNode::SetCache<AttributeIconColorCache>(*this, IconButtonStyle::IconColor);
    AttributeNode::SetCache<AttributeIconAlphaCache>(*this, IconButtonStyle::IconAlpha);
    AttributeNode::SetCache<AttributeIconDisabledColorCache>(*this, IconButtonStyle::IconDisabledColor);
    AttributeNode::SetCache<AttributeIconDisabledAlphaCache>(*this, IconButtonStyle::IconDisabledAlpha);

    AttributeNode::SetReference<IconViewStyle::Size>(*_buttonView, AttributeIconSizeCache);
    AttributeNode::SetReference<IconViewStyle::Color>(*_buttonView, AttributeIconColorCache);
    AttributeNode::SetReference<IconViewStyle::Alpha>(*_buttonView, AttributeIconAlphaCache);
    AttributeNode::SetReference<IconViewStyle::DisabledColor>(*_buttonView, AttributeIconDisabledColorCache);
    AttributeNode::SetReference<IconViewStyle::DisabledAlpha>(*_buttonView, AttributeIconDisabledAlphaCache);

    AddChildBack(_buttonView);

    EventReceiver::Connect(*this, *this, &IconButton::ReceiveEvent);
}

auto IconButton::ReceiveEvent(Event<>& event) -> Bool
{
    if (event.Is<ButtonViewEvent>())
    {
        if (event.Is<ButtonViewEvent::Press>())
        {
            auto pressEvent = Event<>(Event<IconButtonEvent::Press>());
            SendEvent(pressEvent);
        }
        return true;
    }
    return false;
}
}
