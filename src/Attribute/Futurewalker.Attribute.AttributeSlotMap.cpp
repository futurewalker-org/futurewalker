// SPDX-License-Identifier: MPL-2.0

#include "Futurewalker.Attribute.AttributeSlotMap.hpp"
#include "Futurewalker.Attribute.AttributeSlot.hpp"

#include "Futurewalker.Base.Debug.hpp"

#include <algorithm>

namespace FW_DETAIL_NS
{
auto AttributeSlotMap::GetSharedInstance() -> Shared<AttributeSlotMap>
{
    static Weak<AttributeSlotMap> _cache;
    static std::mutex _mutex;
    auto lock = std::unique_lock(_mutex);
    if (auto cache = _cache.Lock())
    {
        return cache;
    }
    auto newCache = Shared<AttributeSlotMap>::Make();
    _cache = newCache;
    return newCache;
}

auto AttributeSlotMap::AllocateSlot(StaticAttributeBaseRef const& description) -> Shared<AttributeSlot>
{
    auto lock = std::unique_lock(_mutex);
    if (_cache.empty())
    {
        lock.unlock();
        return AttributeSlot::Make(description);
    }
    auto slot = std::move(_cache.back());
    _cache.pop_back();
    slot->SetDescription(description);
    return slot;
}

auto AttributeSlotMap::RecycleSlot(Shared<AttributeSlot> slot) -> void
{
    if (slot.GetUseCount() == 1)
    {
        slot->Reset();
        auto lock = std::unique_lock(_mutex);
        _cache.push_back(std::move(slot));
    }
}

///
/// @brief Insert a new attribute slot into the map.
///
/// @param nodeId The ID of the attribute node.
/// @param attributeId The ID of the attribute.
/// @param description The description of the attribute.
///
auto AttributeSlotMap::InsertSlot(AttributeNodeId const nodeId, AttributeId const attributeId, StaticAttributeBaseRef description) -> std::pair<Shared<AttributeSlot>, Bool>
{
    // fuse nodeId and attributeId.
    auto const n = static_cast<UInt64>(nodeId);
    auto const a = static_cast<UInt64>(attributeId);
    auto const fusedKey = std::make_pair(n, a);

    auto lock = std::unique_lock(_mutex);

    auto const [it, inserted] = _slotMap.try_emplace(fusedKey, nullptr);
    if (inserted)
    {
        it->second = InternalAllocateSlot(description);
        auto const listIt = std::lower_bound(_slotKeyList.begin(), _slotKeyList.end(), fusedKey);
        _slotKeyList.insert(listIt, fusedKey);
    }
    return {it->second, inserted};
}

///
/// @brief Remove an attribute slot from the map and return it.
///
/// @param nodeId The ID of the attribute node.
/// @param attributeId The ID of the attribute.
///
/// @return The removed attribute slot, or nullptr if it was not found.
///
auto AttributeSlotMap::RemoveSlot(AttributeNodeId const nodeId, AttributeId const attributeId) -> Shared<AttributeSlot>
{
    auto const n = static_cast<UInt64>(nodeId);
    auto const a = static_cast<UInt64>(attributeId);
    auto const fusedKey = std::make_pair(n, a);

    auto lock = std::unique_lock(_mutex);

    Shared<AttributeSlot> removedSlot = nullptr;
    if (auto const it = _slotMap.find(fusedKey); it != _slotMap.end())
    {
        removedSlot = std::move(it->second);
        _slotMap.erase(it);
    }

    auto it = std::lower_bound(_slotKeyList.begin(), _slotKeyList.end(), fusedKey);
    if (it != _slotKeyList.end() && *it == fusedKey)
    {
        _slotKeyList.erase(it);
    }
    return removedSlot;
}

auto AttributeSlotMap::FindSlot(AttributeNodeId const nodeId, AttributeId const attributeId) -> Shared<AttributeSlot>
{
    auto const n = static_cast<UInt64>(nodeId);
    auto const a = static_cast<UInt64>(attributeId);
    auto const fusedKey = std::make_pair(n, a);

    auto lock = std::unique_lock(_mutex);

    auto it = _slotMap.find(fusedKey);
    if (it != _slotMap.end())
    {
        return it->second;
    }
    return nullptr;
}

auto AttributeSlotMap::GetAttributes(AttributeNodeId const nodeId) -> std::vector<AttributeId>
{
    auto lock = std::unique_lock(_mutex);

    auto const n = static_cast<UInt64>(nodeId);
    auto const fusedKeyPrefix = std::make_pair(n, 0);

    auto it = std::lower_bound(_slotKeyList.begin(), _slotKeyList.end(), fusedKeyPrefix, [](auto const& lhs, auto const& rhs) {
        return lhs.first < rhs.first;
    });

    // count and reserve buffer first
    auto countIt = it;
    size_t count = 0;
    while (countIt != _slotKeyList.end() && countIt->first == fusedKeyPrefix.first)
    {
        ++count;
        ++countIt;
    }
    std::vector<AttributeId> attributes;
    attributes.reserve(count);

    while (it != _slotKeyList.end() && it->first == fusedKeyPrefix.first)
    {
        auto slotIt = _slotMap.find(*it);
        if (slotIt != _slotMap.end())
        {
            attributes.push_back(static_cast<AttributeId>(it->second));
        }
        ++it;
    }
    return attributes;
}

auto AttributeSlotMap::InternalAllocateSlot(StaticAttributeBaseRef const& description) -> Shared<AttributeSlot>
{
    if (_cache.empty())
    {
        return AttributeSlot::Make(description);
    }
    auto slot = std::move(_cache.back());
    _cache.pop_back();
    slot->SetDescription(description);
    return slot;
}
}
