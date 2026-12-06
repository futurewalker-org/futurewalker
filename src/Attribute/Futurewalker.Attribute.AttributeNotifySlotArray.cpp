// SPDX-License-Identifier: MPL-2.0
#include "Futurewalker.Attribute.AttributeNotifySlotArray.hpp"
#include "Futurewalker.Attribute.AttributeSlotMap.hpp"

namespace FW_DETAIL_NS
{
auto AttributeNotifySlotArray::GetSlots() -> std::vector<Weak<AttributeSlot>>&
{
    return m_slots;
}

auto AttributeNotifySlotArray::GetSlots() const -> std::vector<Weak<AttributeSlot>> const&
{
    return m_slots;
}

auto AttributeNotifySlotArray::Clear() -> void
{
    m_slots.clear();
}

auto AttributeNotifySlotArray::PushBack(Weak<AttributeSlot> slot) -> void
{
    m_slots.push_back(std::move(slot));
}
}
