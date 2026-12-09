// SPDX-License-Identifier: MPL-2.0
#pragma once

#include "Futurewalker.Component.Lamp.Prelude.hpp"

#include "Futurewalker.Application.ViewEvent.hpp"

namespace FW_LAMP_DETAIL_NS
{
namespace FW_EXPORT
{
class DropdownMenuButtonEvent : public ViewEvent::Notify
{
public:
    class SelectedItemChanged;
    class CurrentItemChanged;
};

///
/// @brief Sent when the user confirms a new selection in the dropdown menu.
///
class DropdownMenuButtonEvent::SelectedItemChanged final : public DropdownMenuButtonEvent
{
public:
    auto GetSelectedIndex() const -> SInt64;
    auto SetSelectedIndex(SInt64 const index) -> void;

private:
    SInt64 _selectedIndex = -1;
};

///
/// @brief Sent when the current item in the dropdown menu changes.
///
class DropdownMenuButtonEvent::CurrentItemChanged final : public DropdownMenuButtonEvent
{
public:
    auto GetCurrentIndex() const -> SInt64;
    auto SetCurrentIndex(SInt64 const index) -> void;

private:
    SInt64 _currentIndex = -1;
};
}
}
