// SPDX-License-Identifier: MPL-2.0
#pragma once

#include "Futurewalker.Component.Lamp.DropdownMenuButtonType.hpp"
#include "Futurewalker.Component.Lamp.DropdownMenuButtonEvent.hpp"
#include "Futurewalker.Component.Lamp.MenuButtonViewType.hpp"
#include "Futurewalker.Component.Lamp.MenuItemButtonType.hpp"
#include "Futurewalker.Component.Lamp.TextViewType.hpp"

#include "Futurewalker.Application.View.hpp"
#include "Futurewalker.Application.PopupType.hpp"
#include "Futurewalker.Application.FlexLayoutType.hpp"
#include "Futurewalker.Application.PaddingViewType.hpp"

#include "Futurewalker.Attribute.AttributeAccessor.hpp"

#include <any>

namespace FW_LAMP_DETAIL_NS
{
namespace FW_EXPORT
{
///
/// @brief Button that prompts a user to select an item upon activation.
///
class DropdownMenuButton : public View
{
public:
    struct ItemInfo
    {
        String name; ///< Display name of the item.
        std::any data = {}; ///< Optional data associated with the item.
    };

    static auto Make() -> Shared<DropdownMenuButton>;
    static auto MakeWithItems(std::span<const ItemInfo> items) -> Shared<DropdownMenuButton>;

    auto AddItem(ItemInfo const& item) -> void;
    auto AddItems(std::span<const ItemInfo> items) -> void;
    auto InsertItem(SInt64 const index, ItemInfo const& item) -> void;
    auto RemoveItem(SInt64 const index) -> void;

    auto GetItemCount() const -> SInt64;
    auto GetItem(SInt64 const index) const -> Optional<ItemInfo>;

    auto GetItems() const -> std::vector<ItemInfo>;
    auto SetItems(std::span<const ItemInfo> items) -> void;

    auto GetSelectedIndex() const -> SInt64;
    auto SetSelectedIndex(SInt64 const index) -> void;

    auto SetPlaceholderText(AttributeArg<String> const& text) -> void;

    DropdownMenuButton(PassKey<View> key);

protected:
    auto Initialize() -> void override;
    auto ReceiveEvent(Event<>& event) -> Bool;
    auto ReceivePopupEvent(Event<>& event) -> Bool;
    auto ReceiveAttributeEvent(Event<>& event) -> Bool;
    auto CreatePopup() -> void;
    auto DestroyPopup() -> void;
    auto UpdatePopup() -> void;
    auto ShowPopup() -> void;
    auto UpdateItems() -> void;
    auto UpdateButtonText() -> void;
    auto NotifySelectedIndexChanged(SInt64 const index) -> void;
    auto NotifyCurrentItemChanged(SInt64 const index) -> void;
    auto FindButtonIndex(Shared<View> const& button) const -> Optional<SInt64>;
    auto GetButton(SInt64 const index) -> Shared<MenuItemButton>;

private:
    SInt64 _selectedIndex = -1;
    SInt64 _currentIndex = -1;
    std::vector<ItemInfo> _items;
    Shared<TextView> _buttonText;
    Shared<FlexLayout> _buttonRow;
    Shared<MenuButtonView> _button;
    Shared<Popup> _popup;
    Shared<FlexLayout> _itemColumn;
    AttributeAccessor<String> _placeholderText;
};
}
}
