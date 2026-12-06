// SPDX-License-Identifier: MPL-2.0
#pragma once

#include "Futurewalker.Attribute.AttributeSlotMapType.hpp"
#include "Futurewalker.Attribute.AttributeSlotType.hpp"
#include "Futurewalker.Attribute.AttributeNodeType.hpp"
#include "Futurewalker.Attribute.StaticAttributeBaseType.hpp"
#include "Futurewalker.Attribute.AttributeNotifySlotArray.hpp"

#include "Futurewalker.Core.Memory.hpp"
#include "Futurewalker.Core.NonCopyable.hpp"

#include <mutex>
#include <utility>
#include <vector>
#include <boost/unordered/unordered_flat_map.hpp>

namespace FW_DETAIL_NS
{
///
/// @brief Central manager for attribute slots. 
///
class AttributeSlotMap : NonCopyable
{
public:
    static auto GetSharedInstance() -> Shared<AttributeSlotMap>;

    auto AllocateSlot(StaticAttributeBaseRef const& description) -> Shared<AttributeSlot>;
    auto RecycleSlot(Shared<AttributeSlot> slot) -> void;

    auto InsertSlot(AttributeNodeId const nodeId, AttributeId const attributeId, StaticAttributeBaseRef description) -> std::pair<Shared<AttributeSlot>, Bool>;
    auto RemoveSlot(AttributeNodeId const nodeId, AttributeId const attributeId) -> Shared<AttributeSlot>;
    auto FindSlot(AttributeNodeId const nodeId, AttributeId const attributeId) -> Shared<AttributeSlot>;
    auto GetAttributes(AttributeNodeId const nodeId) -> std::vector<AttributeId>;

private:
    auto InternalAllocateSlot(StaticAttributeBaseRef const& description) -> Shared<AttributeSlot>;

private:
    mutable std::mutex _mutex;
    std::vector<Shared<AttributeSlot>> _cache;
    boost::unordered_flat_map<std::pair<UInt64, UInt64>, Shared<AttributeSlot>> _slotMap; // map from fused key to attribute slot.
    std::vector<std::pair<UInt64, UInt64>> _slotKeyList; // fused keys sorted by node id.
};
}
