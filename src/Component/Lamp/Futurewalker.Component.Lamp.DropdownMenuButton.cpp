// SPDX-License-Identifier: MPL-2.0

#include "Futurewalker.Component.Lamp.DropdownMenuButton.hpp"
#include "Futurewalker.Component.Lamp.MenuButtonView.hpp"
#include "Futurewalker.Component.Lamp.MenuItemView.hpp"
#include "Futurewalker.Component.Lamp.MenuItemButton.hpp"
#include "Futurewalker.Component.Lamp.TextView.hpp"
#include "Futurewalker.Component.Lamp.Style.hpp"
#include "Futurewalker.Component.Lamp.Color.hpp"
#include "Futurewalker.Component.Lamp.PopupFrameView.hpp"
#include "Futurewalker.Component.Lamp.PopupMenuButtonStyle.hpp" // FIXME
#include "Futurewalker.Component.Lamp.IconView.hpp"

#include "Futurewalker.Application.Popup.hpp"
#include "Futurewalker.Application.PaddingView.hpp"
#include "Futurewalker.Application.FlexLayout.hpp"
#include "Futurewalker.Application.BoxView.hpp"
#include "Futurewalker.Application.Screen.hpp"
#include "Futurewalker.Application.ViewLayoutFunction.hpp"
#include "Futurewalker.Application.Icon.hpp" 
#include "Futurewalker.Application.KeyEvent.hpp"
#include "Futurewalker.Application.Key.hpp"

#include "Futurewalker.Graphics.SvgDocument.hpp"

#include "Futurewalker.Resource.ResourceManager.hpp"
#include "Futurewalker.Resource.Resource.hpp"

#include "Resource/Futurewalker.Component.Lamp.hpp"
#include "Resource/Futurewalker.Component.Lamp.Icon.hpp"

namespace FW_LAMP_DETAIL_NS
{
auto DropdownMenuButton::Make() -> Shared<DropdownMenuButton>
{
    return View::MakeDerived<DropdownMenuButton>();
}

auto DropdownMenuButton::MakeWithItems(std::span<const ItemInfo> items) -> Shared<DropdownMenuButton>
{
    auto button = Make();
    button->SetItems(items);
    return button;
}

auto DropdownMenuButton::AddItem(ItemInfo const& item) -> void
{
    _items.push_back(item);
    UpdateItems();
}

auto DropdownMenuButton::AddItems(std::span<const ItemInfo> items) -> void
{
    _items.insert(_items.end(), items.begin(), items.end());
    UpdateItems();
}

auto DropdownMenuButton::InsertItem(SInt64 const index, ItemInfo const& item) -> void
{
    _items.insert(_items.begin() + static_cast<std::size_t>(index), item);
    UpdateItems();
}

auto DropdownMenuButton::RemoveItem(SInt64 const index) -> void
{
    _items.erase(_items.begin() + static_cast<std::size_t>(index));
    UpdateItems();
}

auto DropdownMenuButton::GetItemCount() const -> SInt64
{
    return static_cast<SInt64>(_items.size());
}

auto DropdownMenuButton::GetItem(SInt64 const index) const -> Optional<ItemInfo>
{
    if (index < 0 || index >= static_cast<SInt64>(_items.size()))
    {
        return {};
    }
    return _items[static_cast<std::size_t>(index)];
}

auto DropdownMenuButton::GetItems() const -> std::vector<ItemInfo>
{
    return _items;
}

auto DropdownMenuButton::SetItems(std::span<const ItemInfo> items) -> void
{
    _items.assign(items.begin(), items.end());
    UpdateItems();
}

auto DropdownMenuButton::GetSelectedIndex() const -> SInt64
{
    return _selectedIndex;
}

///
/// @brief Set selected item by index.
///
/// @param[in] index Index of the item to select. If -1, the current selection will be cleared.
///
/// @note This function will not trigger any events.
///
auto DropdownMenuButton::SetSelectedIndex(SInt64 const index) -> void
{
    if (index < -1 || index >= static_cast<SInt64>(_items.size()))
    {
        FW_DEBUG_LOG_ERROR("DropdownMenuButton::SetSelectedIndex: Index out of bounds");
        return;
    }
    _selectedIndex = index;
    UpdateButtonText();
}

auto DropdownMenuButton::Initialize() -> void
{
    FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_VALUE(String, AttributePlaceholderText, {});

    _placeholderText.BindAndConnectAttributeWithDefaultValue(*this, &DropdownMenuButton::ReceiveAttributeEvent, AttributePlaceholderText, {});

    _itemColumn = FlexLayout::Make();

    _buttonRow = FlexLayout::Make();
    _buttonRow->SetDirection(FlexLayoutDirection::Row);
    _buttonRow->SetMainAxisSize(FlexLayoutMainAxisSize::Min);
    _buttonRow->SetMainAxisAlignment(FlexLayoutMainAxisAlignment::Start);
    _buttonRow->SetCrossAxisSize(FlexLayoutCrossAxisSize::Min);
    _buttonRow->SetCrossAxisAlignment(FlexLayoutCrossAxisAlignment::Center);

    _buttonText = Lamp::TextView::Make();
    AttributeNode::SetValue<Lamp::TextViewStyle::VerticalTrim>(*_buttonText, TextViewVerticalTrim::CapHeight);
    FlexLayout::SetChildGrowFactor(_buttonText, 1.0);
    FlexLayout::SetChildShrinkFactor(_buttonText, 1.0);
    FlexLayout::SetChildMainAxisFlexibility(_buttonText, FlexLayoutMainAxisFlexibility::Expand);
    _buttonRow->AddChild(_buttonText);

    auto resource = ResourceManager::GetResource(M::Futurewalker::Component::Lamp);
    auto file = resource->LoadFile(R::Futurewalker::Component::Lamp::Icon::ChevronDown);
    auto svg = Graphics::SvgDocument::LoadFromStream(file);
    auto icon = Icon::MakeFromSvgDocument(std::move(svg));
    auto iconView = Lamp::IconView::MakeWithIcon(icon);
    AttributeNode::SetReference<IconViewStyle::Size>(*iconView, Style::Size160);
    _buttonRow->AddChild(iconView);

    auto buttonContentPadding = PaddingView::MakeWithContent(_buttonRow);
    buttonContentPadding->SetPadding(PopupMenuButtonStyle::Padding);

    _button = MenuButtonView::MakeWithContent(buttonContentPadding);
    _button->SetBackgroundColor(PopupMenuButtonStyle::BackgroundColor);
    _button->SetBackgroundAlpha(PopupMenuButtonStyle::BackgroundAlpha);
    _button->SetDisabledBackgroundColor(PopupMenuButtonStyle::DisabledBackgroundColor);
    _button->SetDisabledBackgroundAlpha(PopupMenuButtonStyle::DisabledBackgroundAlpha);
    _button->SetBorderColor(PopupMenuButtonStyle::BorderColor);
    _button->SetBorderAlpha(PopupMenuButtonStyle::BorderAlpha);
    _button->SetBorderWidth(PopupMenuButtonStyle::BorderWidth);
    _button->SetDisabledBorderColor(PopupMenuButtonStyle::DisabledBorderColor);
    _button->SetDisabledBorderAlpha(PopupMenuButtonStyle::DisabledBorderAlpha);
    _button->SetDisabledBorderWidth(PopupMenuButtonStyle::DisabledBorderWidth);
    _button->SetFocusedBorderColor(PopupMenuButtonStyle::FocusedBorderColor);
    _button->SetFocusedBorderAlpha(PopupMenuButtonStyle::FocusedBorderAlpha);
    _button->SetFocusedBorderWidth(PopupMenuButtonStyle::FocusedBorderWidth);
    _button->SetHighlightColor(PopupMenuButtonStyle::HighlightColor);
    _button->SetHoverHighlightAlpha(PopupMenuButtonStyle::HoverHighlightAlpha);
    _button->SetPressHighlightAlpha(PopupMenuButtonStyle::PressHighlightAlpha);
    _button->SetCornerRadius(PopupMenuButtonStyle::CornerRadius);

    AddChildBack(_button);

    EventReceiver::Connect(*this, *this, &DropdownMenuButton::ReceiveEvent);
    EventReceiver::Connect(*_itemColumn, *this, &DropdownMenuButton::ReceiveEvent);
}

auto DropdownMenuButton::ReceiveEvent(Event<>& event) -> Bool
{
    if (event.Is<MenuButtonViewEvent::Down>())
    {
        if (!_items.empty())
        {
            CreatePopup();
            UpdatePopup();
            ShowPopup();
        }
        return true;
    }
    else if (event.Is<MenuItemButtonEvent>())
    {
        if (event.Is<MenuItemButtonEvent::Up>())
        {
            auto const sender = event.As<MenuItemButtonEvent>()->GetSender();

            auto notifyChange = False;
            if (auto const buttonIndex = FindButtonIndex(sender))
            {
                if (_selectedIndex != *buttonIndex)
                {
                    _selectedIndex = *buttonIndex;
                    UpdateButtonText();
                    notifyChange = True;
                }
            }

            // will send NotifyCurrentItemChanged with _selectedIndex
            DestroyPopup();

            if (notifyChange)
            {
                NotifySelectedIndexChanged(_selectedIndex);
            }
            return true;
        }
        else if (event.Is<MenuItemButtonEvent::Enter>())
        {
            auto const sender = event.As<MenuItemButtonEvent>()->GetSender();

            if (auto const buttonIndex = FindButtonIndex(sender))
            {
                if (_currentIndex != *buttonIndex)
                {
                    if (auto const button = GetButton(_currentIndex))
                    {
                        button->SetEnter(false);
                    }
                    _currentIndex = *buttonIndex;
                    NotifyCurrentItemChanged(_currentIndex);
                }
            }
        }
        else if (event.Is<MenuItemButtonEvent::Leave>())
        {
            if (auto const button = GetButton(_currentIndex))
            {
                // Leave the button highlighted.
                button->SetEnter(true);
            }
        }
        else if (event.Is<MenuItemButtonEvent::Cancel>())
        {
            if (_currentIndex != -1)
            {
                if (auto const button = GetButton(_currentIndex))
                {
                    button->SetEnter(false);
                }
                _currentIndex = -1;
            }
        }
        return true;
    }
    return false;
}

auto DropdownMenuButton::ReceivePopupEvent(Event<>& event) -> Bool
{
    if (event.Is<PopupEvent::Closed>())
    {
        _popup = nullptr;
        _currentIndex = -1;
        NotifyCurrentItemChanged(_selectedIndex);
        return true;
    }
    else if (event.Is<KeyEvent::Down>())
    {
        auto const& parameter = event.As<KeyEvent::Down>();
        auto const& key = parameter->GetKey();
        if (key == Key::ArrowDown)
        {
            auto const nextIndex = SInt64::Min(_currentIndex + 1, _itemColumn->GetAddedChildCount() - 1);
            if (_currentIndex != nextIndex)
            {
                if (auto const button = GetButton(_currentIndex))
                {
                    button->SetEnter(false);
                }

                _currentIndex = nextIndex;

                if (auto const button = GetButton(_currentIndex))
                {
                    button->SetEnter(true);
                }
                NotifyCurrentItemChanged(_currentIndex);
            }
            return true;
        }
        else if (key == Key::ArrowUp)
        {
            auto nextIndex = _currentIndex - 1;
            if (_currentIndex == -1)
            {
                nextIndex = _itemColumn->GetAddedChildCount() - 1;
            }
            else if (_currentIndex == 0)
            {
                nextIndex = 0;
            }

            if (_currentIndex != nextIndex)
            {
                if (auto const button = GetButton(_currentIndex))
                {
                    button->SetEnter(false);
                }

                _currentIndex = nextIndex;

                if (auto const button = GetButton(_currentIndex))
                {
                    button->SetEnter(true);
                }
                NotifyCurrentItemChanged(_currentIndex);
            }
            return true;
        }
        else if (key == Key::Enter || key == Key::Space)
        {
            auto notifyChange = False;
            if (_currentIndex != -1)
            {
                if (_selectedIndex != _currentIndex)
                {
                    _selectedIndex = _currentIndex;
                    UpdateButtonText();
                    notifyChange = True;
                }
            }

            // will send NotifyCurrentItemChanged with _selectedIndex
            DestroyPopup();

            if (notifyChange)
            {
                NotifySelectedIndexChanged(_selectedIndex);
            }
            return true;
        }
    }
    return false;
}

auto DropdownMenuButton::ReceiveAttributeEvent(Event<>& event) -> Bool
{
    if (event.Is<AttributeEvent::Invalidated>())
    {
        UpdateButtonText();
        return true;
    }
    return false;
}

auto DropdownMenuButton::SetPlaceholderText(AttributeArg<String> const& text) -> void
{
    _placeholderText.SetAttributeArg(text);
    UpdateButtonText();
}

DropdownMenuButton::DropdownMenuButton(PassKey<View> key)
  : View(key)
{
}

auto DropdownMenuButton::CreatePopup() -> void
{
    if (!_popup)
    {
        _popup = Popup::Make({}, GetSelf());
        auto padding = PaddingView::MakeWithContent(_itemColumn);
        padding->SetPadding(Style::Padding40);
        auto box = BoxView::MakeWithContent(padding);
        box->SetBackgroundColor(Style::ColorSurfaceContainerLow);
        auto frame = PopupFrameView::MakeWithContent(box);
        frame->SetBlurRadius(Style::Size60);
        frame->SetCornerRadius(Style::CornerRadius80);
        frame->SetShadowColor(Color::Neutral0);
        frame->SetShadowAlpha(0.5);
        _popup->SetContent(frame);
        _popup->SetBackgroundColor(RGBAColor());
        EventReceiver::Connect(*_popup, *this, &DropdownMenuButton::ReceivePopupEvent);
    }
}

auto DropdownMenuButton::UpdatePopup() -> void
{
    if (!_popup)
    {
        return;
    }

    auto const sourceRect = LocalToGlobalRect(GetContentRect());

    if (auto const sourceScreen = Screen::GetScreenFromRect(sourceRect))
    {
        if (auto const screenInfo = sourceScreen->GetInfo())
        {
            auto const buttonWidth = sourceRect.GetWidth();
            auto const blurRadius = UnitFunction::ConvertDpToVp(AttributeNode::GetValue<Style::Size60>(*_itemColumn).GetValueOr(0), screenInfo->displayScale);
            auto const popupSizeWithShadow = UnitFunction::ConvertDpToVp(_popup->Measure(BoxConstraints::MakeUnconstrained()), screenInfo->displayScale);
            auto const popupSize = Size<Vp>(Vp::Max(popupSizeWithShadow.width - blurRadius * 2, buttonWidth), popupSizeWithShadow.height - blurRadius * 2);
            auto const screenRect = screenInfo->workArea;
            auto const isRtl = GetLayoutDirection() == LayoutDirection::RightToLeft;
            auto const popupPos = ViewLayoutFunction::CalcPopupPosition(sourceRect, popupSize, screenRect, PopupAnchorEdge::Bottom, PopupAnchorAlignment::Start, blurRadius, isRtl);
            auto const popupRect = Rect<Vp>::Offset(Rect<Vp>::Make(popupPos, Size<Vp>(popupSize.width + blurRadius * 2, popupSize.height + blurRadius * 2)), Vector2<Vp>(-blurRadius, -blurRadius));
            _popup->SetFrameRect(popupRect);
        }
    }
}

auto DropdownMenuButton::DestroyPopup() -> void
{
    if (_popup)
    {
        _popup->Close();
    }
}

auto DropdownMenuButton::ShowPopup() -> void
{
    if (_popup)
    {
        for (auto i = SInt64(0); i < _itemColumn->GetAddedChildCount(); ++i)
        {
            if (auto const button = GetButton(i))
            {
                button->SetEnter(i == _selectedIndex);
            }
        }
        _currentIndex = _selectedIndex;
        _popup->SetVisible(true);
    }
}

auto DropdownMenuButton::UpdateItems() -> void
{
    _itemColumn->RemoveChildren();

    for (auto const& item : _items)
    {
        auto menuItem = MenuItemView::Make();
        menuItem->SetMiddleView(Lamp::TextView::MakeWithText(item.name));
        auto menuItemButton = MenuItemButton::MakeWithContent(menuItem);
        menuItemButton->SetFocusable(false);
        _itemColumn->AddChild(menuItemButton);
    }

    if (_selectedIndex < 0 || static_cast<SInt64>(_items.size()) <= _selectedIndex)
    {
        _selectedIndex = -1;
    }
    UpdateButtonText();
    UpdatePopup();
}

auto DropdownMenuButton::UpdateButtonText() -> void
{
    if (0 <= _selectedIndex && _selectedIndex < static_cast<SInt64>(_items.size()))
    {
        _buttonText->SetText(_items[static_cast<std::size_t>(_selectedIndex)].name);
    }
    else
    {
        _buttonText->SetText(_placeholderText.GetValueOrDefault());
    }
}

auto DropdownMenuButton::NotifySelectedIndexChanged(SInt64 const index) -> void
{
    auto notifyEventParameter = Event<DropdownMenuButtonEvent::SelectedItemChanged>();
    notifyEventParameter->SetSelectedIndex(index);
    auto notifyEvent = Event<>(std::move(notifyEventParameter));
    SendEvent(notifyEvent);
}

auto DropdownMenuButton::NotifyCurrentItemChanged(SInt64 const index) -> void
{
    auto notifyEventParameter = Event<DropdownMenuButtonEvent::CurrentItemChanged>();
    notifyEventParameter->SetCurrentIndex(index);
    auto notifyEvent = Event<>(std::move(notifyEventParameter));
    SendEvent(notifyEvent);
}

auto DropdownMenuButton::FindButtonIndex(Shared<View> const& button) const -> Optional<SInt64>
{
    return _itemColumn->GetAddedChildIndex(button);
}

auto DropdownMenuButton::GetButton(SInt64 const index) -> Shared<MenuItemButton>
{
    return _itemColumn->GetAddedChildAt(index).TryAs<MenuItemButton>();
}
}
