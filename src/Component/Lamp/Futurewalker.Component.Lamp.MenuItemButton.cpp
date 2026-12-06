// SPDX-License-Identifier: MPL-2.0

#include "Futurewalker.Component.Lamp.MenuItemButton.hpp"
#include "Futurewalker.Component.Lamp.MenuButtonView.hpp"
#include "Futurewalker.Component.Lamp.MenuViewStyle.hpp"
#include "Futurewalker.Component.Lamp.IconViewStyle.hpp"
#include "Futurewalker.Component.Lamp.TextViewStyle.hpp"

#include "Futurewalker.Application.ContainerView.hpp"
#include "Futurewalker.Application.FlexLayout.hpp"
#include "Futurewalker.Application.PointerEvent.hpp"
#include "Futurewalker.Application.FocusEvent.hpp"
#include "Futurewalker.Application.KeyEvent.hpp"
#include "Futurewalker.Application.Key.hpp"

namespace FW_LAMP_DETAIL_NS
{
auto MenuItemButton::Make() -> Shared<MenuItemButton>
{
    return View::MakeDerived<MenuItemButton>();
}

auto MenuItemButton::MakeWithContent(Shared<View> const& content) -> Shared<MenuItemButton>
{
    auto button = Make();
    button->SetContent(content);
    return button;
}

MenuItemButton::MenuItemButton(PassKey<View> key)
  : View(key)
{
}

auto MenuItemButton::Initialize() -> void
{
    _container = ContainerView::Make();

    _buttonView = MenuButtonView::MakeWithContent(_container);
    _buttonView->SetBackgroundColor(MenuItemButtonStyle::BackgroundColor);
    _buttonView->SetBackgroundAlpha(MenuItemButtonStyle::BackgroundAlpha);
    _buttonView->SetDisabledBackgroundColor(MenuItemButtonStyle::DisabledBackgroundColor);
    _buttonView->SetDisabledBackgroundAlpha(MenuItemButtonStyle::DisabledBackgroundAlpha);
    _buttonView->SetBorderColor(MenuItemButtonStyle::BorderColor);
    _buttonView->SetBorderAlpha(MenuItemButtonStyle::BorderAlpha);
    _buttonView->SetBorderWidth(MenuItemButtonStyle::BorderWidth);
    _buttonView->SetDisabledBorderColor(MenuItemButtonStyle::DisabledBorderColor);
    _buttonView->SetDisabledBorderAlpha(MenuItemButtonStyle::DisabledBorderAlpha);
    _buttonView->SetDisabledBorderWidth(MenuItemButtonStyle::DisabledBorderWidth);
    _buttonView->SetFocusedBorderColor(MenuItemButtonStyle::FocusedBorderColor);
    _buttonView->SetFocusedBorderAlpha(MenuItemButtonStyle::FocusedBorderAlpha);
    _buttonView->SetFocusedBorderWidth(MenuItemButtonStyle::FocusedBorderWidth);
    _buttonView->SetHighlightColor(MenuItemButtonStyle::HighlightColor);
    _buttonView->SetHoverHighlightAlpha(MenuItemButtonStyle::HoverHighlightAlpha);
    _buttonView->SetPressHighlightAlpha(MenuItemButtonStyle::PressHighlightAlpha);
    _buttonView->SetCornerRadius(MenuItemButtonStyle::CornerRadius);
    AddChildBack(_buttonView);

    FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_VALUE(RGBAColor, AttributeTextColorCache, {});
    FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_VALUE(Channel, AttributeTextAlphaCache, {});
    FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_VALUE(RGBAColor, AttributeTextDisabledColorCache, {});
    FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_VALUE(Channel, AttributeTextDisabledAlphaCache, {});
    FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_VALUE(RGBAColor, AttributeIconColorCache, {});
    FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_VALUE(Channel, AttributeIconAlphaCache, {});
    FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_VALUE(RGBAColor, AttributeIconDisabledColorCache, {});
    FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_VALUE(Channel, AttributeIconDisabledAlphaCache, {});

    AttributeNode::SetCache<AttributeTextColorCache>(*this, MenuItemButtonStyle::TextColor);
    AttributeNode::SetCache<AttributeTextAlphaCache>(*this, MenuItemButtonStyle::TextAlpha);
    AttributeNode::SetCache<AttributeTextDisabledColorCache>(*this, MenuItemButtonStyle::DisabledTextColor);
    AttributeNode::SetCache<AttributeTextDisabledAlphaCache>(*this, MenuItemButtonStyle::DisabledTextAlpha);
    AttributeNode::SetCache<AttributeIconColorCache>(*this, MenuItemButtonStyle::IconColor);
    AttributeNode::SetCache<AttributeIconAlphaCache>(*this, MenuItemButtonStyle::IconAlpha);
    AttributeNode::SetCache<AttributeIconDisabledColorCache>(*this, MenuItemButtonStyle::DisabledIconColor);
    AttributeNode::SetCache<AttributeIconDisabledAlphaCache>(*this, MenuItemButtonStyle::DisabledIconAlpha);

    AttributeNode::SetReference<TextViewStyle::Color>(*_buttonView, AttributeTextColorCache);
    AttributeNode::SetReference<TextViewStyle::Alpha>(*_buttonView, AttributeTextAlphaCache);
    AttributeNode::SetReference<TextViewStyle::DisabledColor>(*_buttonView, AttributeTextDisabledColorCache);
    AttributeNode::SetReference<TextViewStyle::DisabledAlpha>(*_buttonView, AttributeTextDisabledAlphaCache);
    AttributeNode::SetReference<IconViewStyle::Color>(*_buttonView, AttributeIconColorCache);
    AttributeNode::SetReference<IconViewStyle::Alpha>(*_buttonView, AttributeIconAlphaCache);
    AttributeNode::SetReference<IconViewStyle::DisabledColor>(*_buttonView, AttributeIconDisabledColorCache);
    AttributeNode::SetReference<IconViewStyle::DisabledAlpha>(*_buttonView, AttributeIconDisabledAlphaCache);

    EventReceiver::Connect(*this, *this, &MenuItemButton::ReceiveEvent);
}

auto MenuItemButton::ReceiveEvent(Event<>& event) -> Bool
{
    if (event.Is<MenuButtonViewEvent>())
    {
        auto const sender = event.As<MenuButtonViewEvent>()->GetSender();
        if (sender == _buttonView)
        {
            if (event.Is<MenuButtonViewEvent::Down>())
            {
                auto buttonEvent = Event<>(Event<MenuItemButtonEvent::Down>());
                SendEvent(buttonEvent);
            }
            else if (event.Is<MenuButtonViewEvent::Up>())
            {
                auto buttonEvent = Event<>(Event<MenuItemButtonEvent::Up>());
                SendEvent(buttonEvent);
            }
            else if (event.Is<MenuButtonViewEvent::Enter>())
            {
                auto buttonEvent = Event<>(Event<MenuItemButtonEvent::Enter>());
                SendEvent(buttonEvent);
            }
            else if (event.Is<MenuButtonViewEvent::Leave>())
            {
                auto buttonEvent = Event<>(Event<MenuItemButtonEvent::Leave>());
                SendEvent(buttonEvent);
            }
            else if (event.Is<MenuButtonViewEvent::Cancel>())
            {
                auto buttonEvent = Event<>(Event<MenuItemButtonEvent::Cancel>());
                SendEvent(buttonEvent);
            }
            return true;
        }
    }
    return false;
}

auto MenuItemButton::GetContent() -> Shared<View>
{
    if (_container)
    {
        return _container->GetContent();
    }
    return {};
}

auto MenuItemButton::SetContent(Shared<View> const& content) -> void
{
    if (_container)
    {
        _container->SetContent(content);
    }
}

auto MenuItemButton::SetFocusable(Bool const focusable) -> void
{
    _buttonView->SetFocusable(focusable);
}

auto MenuItemButton::SetEnter(Bool const enter) -> void
{
    _buttonView->SetEnter(enter);
}
}
