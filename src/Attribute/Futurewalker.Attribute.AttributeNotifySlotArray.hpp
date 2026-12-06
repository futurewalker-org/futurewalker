// SPDX-License-Identifier: MPL-2.0
#pragma once

#include "Futurewalker.Attribute.AttributeNotifySlotArrayType.hpp"
#include "Futurewalker.Attribute.AttributeSlotMapType.hpp"
#include "Futurewalker.Attribute.AttributeSlotType.hpp"

#include "Futurewalker.Core.NonCopyable.hpp"

namespace FW_DETAIL_NS
{
class AttributeNotifySlotArray : NonCopyable
{
public:
    AttributeNotifySlotArray() = default;

    auto GetSlots() -> std::vector<Weak<AttributeSlot>>&;
    auto GetSlots() const -> std::vector<Weak<AttributeSlot>> const&;

    auto Clear() -> void;
    auto PushBack(Weak<AttributeSlot> slot) -> void;

private:
    std::vector<Weak<AttributeSlot>> m_slots;
};
}
