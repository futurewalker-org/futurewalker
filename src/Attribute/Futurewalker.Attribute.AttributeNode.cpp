// SPDX-License-Identifier: MPL-2.0

#include "Futurewalker.Attribute.AttributeNode.hpp"
#include "Futurewalker.Attribute.AttributeEvent.hpp"
#include "Futurewalker.Attribute.AttributeSlotMap.hpp"

#include "Futurewalker.Event.EventReceiver.hpp"

#include "Futurewalker.Base.Debug.hpp"

#include <array>
#include <atomic>
#include <boost/container/small_vector.hpp>

namespace FW_DETAIL_NS
{
namespace
{
auto GetNextUpdateNumber() -> UInt64
{
    static std::atomic<uint64_t> s_nextUpdateNumber = 0U;
    return ++s_nextUpdateNumber;
}
}

///
/// @brief Make attribute node.
///
auto AttributeNode::Make() -> Shared<AttributeNode>
{
    auto node = Shared<AttributeNode>::Make(PassKey<AttributeNode>());
    node->_self = node;
    return node;
}

///
/// @brief Constructor.
///
AttributeNode::AttributeNode(PassKey<AttributeNode>)
{
    _slotMap = AttributeSlotMap::GetSharedInstance();
}

///
/// @brief Destructor.
///
AttributeNode::~AttributeNode()
{
    try
    {
        for (auto const& child : _children)
        {
            child->_parent = nullptr;
        }

        auto const updateNumber = GetNextUpdateNumber();
        auto notifySlots = GetTemporaryNotifySlotArray();
        auto slotIds = _slotMap->GetAttributes(_id);
        auto slots = std::vector<Shared<AttributeSlot>>();
        slots.reserve(slotIds.size());
        for (auto const& id : slotIds)
        {
            auto slot = _slotMap->RemoveSlot(_id, id);
            // Detach dependencies for later recycling.
            slot->DetachFromSourceDependentSlot();
            slot->DetachFromValueDependentSlots();
            {
                auto const sourceDependantSlots = slot->GetSourceDependantSlots();
                for (auto i = SInt64(0); i < sourceDependantSlots.GetSize(); ++i)
                {
                    if (auto const dependantSlot = sourceDependantSlots.GetValueAt(i).Lock())
                    {
                        // Since reference count of this node is already zero, slots owned by this node will be skipped.
                        if (auto const node = dependantSlot->GetOwner())
                        {
                            dependantSlot->DetachFromSourceDependentSlot();

                            if (auto const nodeParent = node->GetParent())
                            {
                                if (auto const sourceSlot = nodeParent->ResolveSource(dependantSlot->GetDescription(), updateNumber))
                                {
                                    dependantSlot->SetSourceDependentSlot(sourceSlot);
                                }
                            }
                            node->InvalidateSlot(dependantSlot, updateNumber, true, &notifySlots);
                        }
                    }
                }
            }
            {
                auto const valueDependantSlots = slot->GetValueDependantSlots();
                for (auto i = SInt64(0); i < valueDependantSlots.GetSize(); ++i)
                {
                    if (auto const valueDependantSlot = valueDependantSlots.GetValueAt(i).Lock())
                    {
                        if (auto const node = valueDependantSlot->GetOwner())
                        {
                            node->InvalidateSlot(valueDependantSlot, updateNumber, true, &notifySlots);
                        }
                    }
                }
            }
            slots.push_back(std::move(slot));
        }

        for (auto& slot : slots)
        {
            _slotMap->RecycleSlot(std::move(slot));
        }
        slots.clear();
        NotifyInvalidatedRecursiveAll(notifySlots, updateNumber);
        notifySlots.Clear();

        _children.clear();
    }
    catch (...)
    {
        FW_DEBUG_ASSERT(false);
    }
}

///
/// @brief Add child node.
///
/// @param[in] child Attribute node.
///
auto AttributeNode::AddChild(Shared<AttributeNode> const& child) -> void
{
    if (!child)
    {
        return;
    }

    if (auto oldParent = child->GetParent())
    {
        if (oldParent == GetSelf())
        {
            return;
        }
        oldParent->RemoveChild(child);
    }

    _children.push_back(child);
    child->_parent = _self;

    auto const updateNumber = GetNextUpdateNumber();
    auto notifySlots = GetTemporaryNotifySlotArray();

    // Walk through child slots and rewire each slot.
    // For each iteration, the slot itself and its value dependant slots may be erased.
    auto const slots = _slotMap->GetAttributes(child->_id);
    for (auto const& id : slots)
    {
        RewireSlotOnAddChildAtIterator(id, child, updateNumber, notifySlots);
    }

    NotifyInvalidatedRecursiveAll(notifySlots, updateNumber);
}

///
/// @brief Remove child node.
///
/// @param[in] child Attribute node to remove.
///
auto AttributeNode::RemoveChild(Shared<AttributeNode> const& child) -> void
{
    if (!child)
    {
        return;
    }

    auto it = std::find(_children.begin(), _children.end(), child);
    if (it != _children.end())
    {
        (*it)->_parent.Reset();
        _children.erase(it);

        auto parent = GetSelf();
        while (parent)
        {
            auto const updateNumber = GetNextUpdateNumber();
            auto const slots = _slotMap->GetAttributes(parent->_id);
            auto notifySlots = GetTemporaryNotifySlotArray();
            for (auto const& id : slots)
            {
                auto slot = _slotMap->FindSlot(parent->_id, id);
                {
                    auto const sourceDependantSlots = slot->GetSourceDependantSlots();
                    for (auto i = SInt64(0); i < sourceDependantSlots.GetSize(); ++i)
                    {
                        if (auto const dependantSlot = sourceDependantSlots.GetValueAt(i).Lock())
                        {
                            if (auto const node = dependantSlot->GetOwner())
                            {
                                if (node != parent && !parent->IsAncestorOf(node))
                                {
                                    dependantSlot->DetachFromSourceDependentSlot();

                                    if (auto const nodeParent = node->GetParent())
                                    {
                                        if (auto const sourceSlot = nodeParent->ResolveSource(dependantSlot->GetDescription(), updateNumber))
                                        {
                                            dependantSlot->SetSourceDependentSlot(sourceSlot);
                                        }
                                    }
                                    node->InvalidateSlot(dependantSlot, updateNumber, true, &notifySlots);
                                }
                            }
                        }
                    }
                }
                {
                    auto const valueDependantSlots = slot->GetValueDependantSlots();
                    for (auto i = SInt64(0); i < valueDependantSlots.GetSize(); ++i)
                    {
                        if (auto const valueDependantSlot = valueDependantSlots.GetValueAt(i).Lock())
                        {
                            if (auto const node = valueDependantSlot->GetOwner())
                            {
                                if (node != parent && !parent->IsAncestorOf(node))
                                {
                                    node->InvalidateSlot(valueDependantSlot, updateNumber, true, &notifySlots);
                                }
                            }
                        }
                    }
                }
            }

            NotifyInvalidatedRecursiveAll(notifySlots, updateNumber);

            parent = parent->GetParent();
        }
    }
}

///
/// @brief Get attribute node.
///
auto AttributeNode::GetAttributeNode() -> AttributeNode&
{
    return *this;
}

///
/// @brief Get attribute node.
///
auto AttributeNode::GetAttributeNode() const -> AttributeNode const&
{
    return *this;
}

///
/// @brief Get self node.
///
auto AttributeNode::GetSelf() -> Shared<AttributeNode>
{
    return _self.Lock();
}

///
/// @brief Get self node.
///
auto AttributeNode::GetSelf() const -> Shared<AttributeNode const>
{
    return _self.Lock();
}

///
/// @brief Get parent node.
///
auto AttributeNode::GetParent() -> Shared<AttributeNode>
{
    return _parent.Lock();
}

///
/// @brief Get parent node.
///
auto AttributeNode::GetParent() const -> Shared<AttributeNode const>
{
    return _parent.Lock();
}

///
/// @brief Get root node.
///
auto AttributeNode::GetRoot() -> Shared<AttributeNode>
{
    auto node = GetSelf();
    while (auto parent = node->GetParent())
    {
        node = parent;
    }
    return node;
}

///
/// @brief Get root node.
///
auto AttributeNode::GetRoot() const -> Shared<AttributeNode const>
{
    auto node = GetSelf();
    while (auto parent = node->GetParent())
    {
        node = parent;
    }
    return node;
}

///
/// @brief Check if this node is ancestor of another node.
///
/// @param[in] node Attribute node.
///
auto AttributeNode::IsAncestorOf(ReferenceArg<AttributeNode const> node) const -> Bool
{
    if (node)
    {
        auto parent = node->GetParent();
        while (parent)
        {
            if (this == parent.GetPointer())
            {
                return true;
            }
            parent = parent->GetParent();
        }
    }
    return false;
}

///
/// @brief Add attribute slot if not already exist.
///
/// @param description Reference to attribute description.
///
auto AttributeNode::AddAttributeSlot(StaticAttributeBaseRef description) -> Shared<AttributeSlot>
{
    auto const id = description.Get().GetId();
    if (auto slot = FindAttributeSlot(id))
    {
        return slot;
    }
    auto const updateNumber = GetNextUpdateNumber();
    return AddAttributeSlotCore(description, updateNumber);
}

///
/// @brief Add attribute slot.
///
/// @param description Reference to attribute description.
///
/// @note Assumes that the attribute slot for the given description does not already exist.
///
auto AttributeNode::AddAttributeSlotCore(StaticAttributeBaseRef description, UInt64 const updateNumber) -> Shared<AttributeSlot>
{
    FW_DEBUG_ASSERT(!FindAttributeSlot(description.Get().GetId()));

    if (auto const sourceSlot = ResolveSource(description, updateNumber))
    {
        if (auto newSlot = InsertAttributeSlot(description))
        {
            if (newSlot == sourceSlot)
            {
                FW_DEBUG_ASSERT(GetSelf() == GetRoot());
                return newSlot;
            }

            {
                auto const sourceDependantSlots = sourceSlot->GetSourceDependantSlots();
                for (auto i = SInt64(0); i < sourceDependantSlots.GetSize(); ++i)
                {
                    if (auto const slot = sourceDependantSlots.GetValueAt(i).Lock())
                    {
                        if (IsAncestorOf(slot->GetOwner()))
                        {
                            slot->SetSourceDependentSlot(newSlot);
                        }
                    }
                }
                newSlot->SetSourceDependentSlot(sourceSlot);
            }

            // No need to notify since this is a new slot.
            InvalidateSlot(newSlot, updateNumber, false, nullptr);

            {
                auto const valueDependantSlots = sourceSlot->GetValueDependantSlots();
                for (auto i = SInt64(0); i < valueDependantSlots.GetSize(); ++i)
                {
                    if (auto const dependantSlot = valueDependantSlots.GetValueAt(i).Lock())
                    {
                        if (auto const owner = dependantSlot->GetOwner())
                        {
                            if (owner.GetPointer() == this || IsAncestorOf(owner))
                            {
                                // Adding new slot should not change the value of existing dependant slots.
                                owner->InvalidateSlot(dependantSlot, updateNumber, false, nullptr);
                            }
                        }
                    }
                }
            }
            return newSlot;
        }
    }
    FW_DEBUG_ASSERT(false);
    return {};
}

///
/// @brief Add attribute slot with attribute compute function.
///
/// @param description Description of the attribute.
/// @param computeFunction Compute function of the attribute.
/// @param references References of the attribute.
///
/// @note Assumes that the attribute slot for the given description does not already exist.
///
auto AttributeNode::AddAttributeSlotWithFunctionCore(
  StaticAttributeBaseRef description,
  AttributeComputeFunction const& computeFunction,
  std::span<StaticAttributeBaseRef const> const references,
  StaticAttributeReferenceKind const referenceKind) -> Shared<AttributeSlot>
{
    FW_DEBUG_ASSERT(!FindAttributeSlot(description.Get().GetId()));

    auto const id = description.Get().GetId();
    if (auto newSlot = InsertAttributeSlot(description))
    {
        newSlot->SetFunction(computeFunction, references, referenceKind);

        auto const sourceSlot = FindAncestorAttributeSlot(id);

        if (sourceSlot)
        {
            auto const sourceDependantSlots = sourceSlot->GetSourceDependantSlots();
            for (auto i = SInt64(0); i < sourceDependantSlots.GetSize(); ++i)
            {
                if (auto const slot = sourceDependantSlots.GetValueAt(i).Lock())
                {
                    if (IsAncestorOf(slot->GetOwner()))
                    {
                        slot->SetSourceDependentSlot(newSlot);
                    }
                }
            }
        }

        auto const updateNumber = GetNextUpdateNumber();
        auto notifySlots = GetTemporaryNotifySlotArray();
        InvalidateSlot(newSlot, updateNumber, false, &notifySlots);

        if (sourceSlot)
        {
            auto const valueDependantSlots = sourceSlot->GetValueDependantSlots();
            for (auto i = SInt64(0); i < valueDependantSlots.GetSize(); ++i)
            {
                if (auto const dependantSlot = valueDependantSlots.GetValueAt(i).Lock())
                {
                    if (auto const owner = dependantSlot->GetOwner())
                    {
                        owner->InvalidateSlot(dependantSlot, updateNumber, true, &notifySlots);
                    }
                }
            }
        }
        NotifyInvalidatedRecursiveAll(notifySlots, updateNumber);
        return newSlot;
    }
    FW_DEBUG_ASSERT(false);
    return {};
}

///
/// @brief Reset attribute slot.
///
/// @param description
///
auto AttributeNode::ResetAttributeSlot(StaticAttributeBaseRef description) -> void
{
    auto const id = description.Get().GetId();
    if (auto const slot = FindAttributeSlot(id))
    {
        slot->ClearFunction();
        slot->DetachFromSourceDependentSlot();

        auto const updateNumber = GetNextUpdateNumber();
        auto notifySlots = GetTemporaryNotifySlotArray();
        if (auto const parent = GetParent())
        {
            if (auto const sourceSlot = parent->ResolveSource(description, updateNumber))
            {
                slot->SetSourceDependentSlot(sourceSlot);
            }
        }
        InvalidateSlot(slot, updateNumber, true, &notifySlots);
        NotifyInvalidatedRecursiveAll(notifySlots, updateNumber);
    }
}

///
/// @brief 
///
/// @param description 
/// @param value 
///
auto AttributeNode::SetAttributeSlotValue(StaticAttributeBaseRef description, AttributeValue const& value) -> void
{
    if (auto const slot = FindAttributeSlot(description.Get().GetId()))
    {
        if (slot->SetFunction(AttributeComputeFunction::MakeValue(value), {}, StaticAttributeReferenceKind::Direct))
        {
            slot->DetachFromSourceDependentSlot();
            auto const updateNumber = GetNextUpdateNumber();
            auto notifySlots = GetTemporaryNotifySlotArray();
            InvalidateSlot(slot, updateNumber, true, &notifySlots);
            NotifyInvalidatedRecursiveAll(notifySlots, updateNumber);
        }
    }
    else
    {
        AddAttributeSlotWithFunctionCore(description, AttributeComputeFunction::MakeValue(value), {}, {});
    }
}

///
/// @brief 
///
/// @param description 
/// @param reference 
///
auto AttributeNode::SetAttributeSlotReference(StaticAttributeBaseRef description, StaticAttributeBaseRef const reference) -> void
{
    auto constexpr computeFunction = [](std::span<AttributeValue const> const args) -> AttributeValue { return args[0]; };
    if (auto slot = FindAttributeSlot(description.Get().GetId()))
    {
        if (slot->SetFunction(AttributeComputeFunction::MakeFunction(computeFunction), {&reference, 1}, StaticAttributeReferenceKind::Direct))
        {
            slot->DetachFromSourceDependentSlot();
            auto const updateNumber = GetNextUpdateNumber();
            auto notifySlots = GetTemporaryNotifySlotArray();
            InvalidateSlot(slot, updateNumber, true, &notifySlots);
            NotifyInvalidatedRecursiveAll(notifySlots, updateNumber);
        }
    }
    else
    {
        AddAttributeSlotWithFunctionCore(description, AttributeComputeFunction::MakeFunction(computeFunction), {&reference, 1}, StaticAttributeReferenceKind::Direct);
    }
}

///
/// @brief 
///
/// @param description 
/// @param reference 
///
auto AttributeNode::SetAttributeSlotCache(StaticAttributeBaseRef description, StaticAttributeBaseRef const reference) -> void
{
    auto constexpr computeFunction = [](std::span<AttributeValue const> const args) -> AttributeValue { return args[0]; };
    if (auto slot = FindAttributeSlot(description.Get().GetId()))
    {
        if (slot->SetFunction(AttributeComputeFunction::MakeFunction(computeFunction), {&reference, 1}, StaticAttributeReferenceKind::Cache))
        {
            slot->DetachFromSourceDependentSlot();
            auto const updateNumber = GetNextUpdateNumber();
            auto notifySlots = GetTemporaryNotifySlotArray();
            InvalidateSlot(slot, updateNumber, true, &notifySlots);
            NotifyInvalidatedRecursiveAll(notifySlots, updateNumber);
        }
    }
    else
    {
        AddAttributeSlotWithFunctionCore(description, AttributeComputeFunction::MakeFunction(computeFunction), {&reference, 1}, StaticAttributeReferenceKind::Cache);
    }
}

///
/// @brief
///
/// @param description
/// @param computeFunction
/// @param references
///
auto AttributeNode::SetAttributeComputeFunction(StaticAttributeBaseRef description, AttributeComputeFunction const& computeFunction, std::span<StaticAttributeBaseRef const> const references) -> void
{
    if (auto const slot = FindAttributeSlot(description.Get().GetId()))
    {
        FW_DEBUG_ASSERT(computeFunction);
        if (slot->SetFunction(computeFunction, references, StaticAttributeReferenceKind::Direct))
        {
            slot->DetachFromSourceDependentSlot();
            auto const updateNumber = GetNextUpdateNumber();
            auto notifySlots = GetTemporaryNotifySlotArray();
            InvalidateSlot(slot, updateNumber, true, &notifySlots);
            NotifyInvalidatedRecursiveAll(notifySlots, updateNumber);
        }
    }
    else
    {
        AddAttributeSlotWithFunctionCore(description, computeFunction, references, StaticAttributeReferenceKind::Direct);
    }
}

///
/// @brief Insert new attribute slot.
///
/// @param[in] description Description of attribute.
///
/// @return Return new or existing attribute slot for description.
///
auto AttributeNode::InsertAttributeSlot(StaticAttributeBaseRef description) -> Shared<AttributeSlot>
{
    auto [slot, inserted] = _slotMap->InsertSlot(_id, description.Get().GetId(), description);
    if (inserted)
    {
        slot->SetOwner(GetSelf());
    }
    return slot;
}

///
/// @brief Erase attribute slot.
///
/// @param description Description of attribute.
///
auto AttributeNode::EraseAttributeSlot(StaticAttributeBaseRef description) -> void
{
    if (auto const slot = _slotMap->RemoveSlot(_id, description.Get().GetId()))
    {
        slot->SetOwner(nullptr);
    }
}

///
/// @brief Find attribute slot from this node.
///
auto AttributeNode::FindAttributeSlot(AttributeId const& id) -> Shared<AttributeSlot>
{
    return _slotMap->FindSlot(_id, id);
}

///
/// @brief Find attribute slot from this node.
///
auto AttributeNode::FindAttributeSlot(AttributeId const& id) const -> Shared<AttributeSlot const>
{
    return _slotMap->FindSlot(_id, id);
}

///
/// @brief Find attribute slot from ancestor nodes.
///
auto AttributeNode::FindAncestorAttributeSlot(AttributeId const& id) -> Shared<AttributeSlot>
{
    auto parent = GetParent();
    while (parent)
    {
        if (auto slot = parent->FindAttributeSlot(id))
        {
            return slot;
        }
        parent = parent->GetParent();
    }
    return nullptr;
}

///
/// @brief Measure minimum distance to referenced slots of an attribute.
///
/// @param[in] reference Target attribute to measure.
/// @param[in,out] minDistance Minimum distance from this node to closest node which have a slot in reference chain.
///
auto AttributeNode::MeasureMinDistanceToReferencedSlots(StaticAttributeBaseRef reference, SInt32& minDistance) const -> void
{
    if (minDistance > 0)
    {
        auto depth = SInt32(0);
        auto const& refs = ResolveReferences(reference, depth);
        minDistance = std::min(minDistance, depth);
        for (auto const& ref : refs)
        {
            MeasureMinDistanceToReferencedSlots(ref, minDistance);
        }
    }
}

///
/// @brief Resolve source of attribute.
///
/// @param[in] reference Reference to attribute description.
///
auto AttributeNode::ResolveSource(StaticAttributeBaseRef reference, UInt64 const updateNumber) -> Shared<AttributeSlot>
{
    if (auto slot = FindAttributeSlot(reference.Get().GetId()))
    {
        return slot;
    }

    if (auto const parent = GetParent())
    {
        return parent->ResolveSource(reference, updateNumber);
    }

    if (auto slot = InsertAttributeSlot(reference))
    {
        auto functionChanged = False;
        UpdateSlotByDefaultDescription(functionChanged, *slot, updateNumber, true);
        slot->AddUpdateNumber(updateNumber);
        return slot;
    }
    FW_DEBUG_ASSERT(false);
    return nullptr;
}

///
/// @brief Resolve value of attribute.
///
/// @param[in] reference Reference to attribute description.
///
/// @note Creates new slots for referenced attributes if necessary.
///
auto AttributeNode::ResolveValue(StaticAttributeBaseRef reference, UInt64 const updateNumber) -> Shared<AttributeSlot>
{
    auto depth = SInt32(std::numeric_limits<int32_t>::max());
    MeasureMinDistanceToReferencedSlots(reference, depth);
    auto node = GetSelf();
    for (auto i = SInt32(0); i < depth; ++i)
    {
        node = node->GetParent();
    }
    return node->ResolveValueCore(reference, updateNumber);
}

///
/// @brief Resolve value of attribute.
///
/// @param[in] reference Reference to attribute description.
///
/// @note Creates new slots for referenced attributes if necessary.
///
auto AttributeNode::ResolveValueCore(StaticAttributeBaseRef reference, UInt64 const updateNumber) -> Shared<AttributeSlot>
{
    if (auto slot = FindAttributeSlot(reference.Get().GetId()))
    {
        return slot;
    }

    if (auto const sourceSlot = ResolveSource(reference, updateNumber))
    {
        if (auto newSlot = InsertAttributeSlot(reference))
        {
            if (newSlot == sourceSlot)
            {
                FW_DEBUG_ASSERT(GetSelf() == GetRoot());
                return newSlot;
            }

            {
                auto const sourceDependantSlots = sourceSlot->GetSourceDependantSlots();
                for (auto i = SInt64(0); i < sourceDependantSlots.GetSize(); ++i)
                {
                    if (auto const slot = sourceDependantSlots.GetValueAt(i).Lock())
                    {
                        if (IsAncestorOf(slot->GetOwner()))
                        {
                            slot->SetSourceDependentSlot(newSlot);
                        }
                    }
                }
                newSlot->SetSourceDependentSlot(sourceSlot);
            }

            {
                auto functionChanged = False;
                UpdateSlotBySourceDependentSlot(functionChanged, *newSlot, updateNumber, true);
                newSlot->AddUpdateNumber(updateNumber);
            }

            {
                auto const valueDependantSlots = sourceSlot->GetValueDependantSlots();
                for (auto i = SInt64(0); i < valueDependantSlots.GetSize(); ++i)
                {
                    if (auto const dependantSlot = valueDependantSlots.GetValueAt(i).Lock())
                    {
                        if (auto const owner = dependantSlot->GetOwner())
                        {
                            if (owner.GetPointer() == this || IsAncestorOf(owner))
                            {
                                // Adding new slot should not change the value of existing dependant slots.
                                owner->InvalidateSlot(dependantSlot, updateNumber, false, nullptr);
                            }
                        }
                    }
                }
            }
            return newSlot;
        }
    }
    FW_DEBUG_ASSERT(false);
    return nullptr;
}

///
/// @brief Get list of referenced attributes.
///
/// @param reference Target attribute.
/// @param depth Distance to attribute slot.
///
auto AttributeNode::ResolveReferences(StaticAttributeBaseRef reference, SInt32& depth) const -> boost::container::small_vector<StaticAttributeBaseRef, 4> const&
{
    if (auto const slot = FindAttributeSlot(reference.Get().GetId()))
    {
        return slot->GetReferenceCache();
    }
    else
    {
        if (auto const parent = GetParent())
        {
            return parent->ResolveReferences(reference, ++depth);
        }
    }
    return reference.Get().GetReferences();
}

///
/// @brief Evaluate the value of the specified attribute.
///
/// @param reference
///
auto AttributeNode::EvaluateValue(StaticAttributeBaseRef reference) -> Shared<AttributeSlot>
{
    if (auto const slot = FindAttributeSlot(reference.Get().GetId()))
    {
        if (EvaluateValueCore(*slot))
        {
            return slot;
        }
    }
    return {};
}

///
/// @brief Evaluate the value of the specified attribute slot.
///
/// @param slot Attribute slot to evaluate.
///
/// @return True if the value was successfully evaluated, otherwise false.
///
auto AttributeNode::EvaluateValueCore(AttributeSlot& slot) -> Bool
{
    if (slot.HasValueCache())
    {
        return true;
    }

    if (auto const& function = slot.GetComputeFunctionCache())
    {
        auto const& valueDependentSlots = slot.GetValueDependentSlots();
        auto const& referenceKind = slot.GetReferenceKindCache();
        if (referenceKind == StaticAttributeReferenceKind::Direct)
        {
            FW_DEBUG_ASSERT(slot.GetReferenceCache().size() == valueDependentSlots.GetValues().size());
        }
        else if (referenceKind == StaticAttributeReferenceKind::Cache)
        {
            FW_DEBUG_ASSERT(valueDependentSlots.GetSize() == 1);
        }

        auto args = boost::container::small_vector<AttributeValue, 4>();
        args.reserve(valueDependentSlots.GetValues().size());
        for (auto const& valueDependentSlotWeak : valueDependentSlots.GetValues())
        {
            if (auto const valueDependentSlot = valueDependentSlotWeak.Lock())
            {
                if (auto owner = valueDependentSlot->GetOwner())
                {
                    if (owner->EvaluateValueCore(*valueDependentSlot))
                    {
                        if (auto const& value = valueDependentSlot->GetValueCache())
                        {
                            args.push_back(*value);
                        }
                        else
                        {
                            FW_DEBUG_ASSERT(false);
                            return false;
                        }
                    }
                }
            }
        }
        FW_DEBUG_ASSERT(args.size() == valueDependentSlots.GetValues().size());
        slot.SetValueCache(function(args));
        return true;
    }
    return false;
}

///
/// @brief Rewire slot at iterator.
///
/// @param[in, out] it Iterator of the slot.
/// @param[in] child Child node.
/// @param[in] updateNumber Update number.
/// @param[in, out] notifySlots Slots to notify.
///
/// @return true if `it` was advanced, otherwise false.
///
auto AttributeNode::RewireSlotOnAddChildAtIterator(AttributeId const& id, Shared<AttributeNode> const& child, UInt64 const updateNumber, AttributeNotifySlotArray& notifySlots) -> Bool
{
    auto slot = _slotMap->FindSlot(child->_id, id);
    if (!slot)
    {
        return false;
    }

    if (slot->GetRewireUpdateNumber() == updateNumber)
    {
        return false;
    }

    if (slot->HasSourceDependentSlot())
    {
        return false;
    }

    if (slot->GetComputeFunction())
    {
        return false;
    }

    RewireValueDependantSlotsOnAddChild(slot, slot, child, updateNumber, notifySlots);

    FW_DEBUG_ASSERT(!slot->HasSourceDependentSlot());
    FW_DEBUG_ASSERT(!slot->GetComputeFunction());

    RewireSlotOnAddChildCore(std::move(slot), child, updateNumber, notifySlots);
    return true;
}

///
/// @brief Rewire slot when adding child node.
///
/// @param slot Slot to rewire.
/// @param start Starting slot for traversal.
/// @param child Child node being added.
/// @param updateNumber Update number for tracking changes.
/// @param notifySlots List of slots to notify after rewiring.
///
/// @return Return true if rewiring is done.
///
auto AttributeNode::RewireSlotOnAddChild(
  Shared<AttributeSlot>& slot,
  Shared<AttributeSlot> const& start,
  Shared<AttributeNode> const& child,
  UInt64 const updateNumber,
  AttributeNotifySlotArray& notifySlots) -> void
{
    if (!slot)
    {
        return;
    }

    if (slot->GetRewireUpdateNumber() == updateNumber)
    {
        return;
    }

    if (slot->HasSourceDependentSlot())
    {
        return;
    }

    if (slot->GetComputeFunction())
    {
        return;
    }

    RewireValueDependantSlotsOnAddChild(slot, start, child, updateNumber, notifySlots);

    FW_DEBUG_ASSERT(!slot->HasSourceDependentSlot());
    FW_DEBUG_ASSERT(!slot->GetComputeFunction());

    RewireSlotOnAddChildCore(std::move(slot), child, updateNumber, notifySlots);
}

///
/// @brief Rewire single slot.
///
/// @param[in, out] slot Slot to rewire.
/// @param[in] child Child node.
/// @param[in] updateNumber Update number.
/// @param[in, out] notifySlots Slots to notify
///
auto AttributeNode::RewireSlotOnAddChildCore(Shared<AttributeSlot>&& slot, Shared<AttributeNode> const& child, UInt64 const updateNumber, AttributeNotifySlotArray& notifySlots) -> void
{
    slot->SetRewireUpdateNumber(updateNumber);
    if (auto const sourceSlot = ResolveSource(slot->GetDescription(), updateNumber))
    {
        auto valueCanChange = True;
        if (!sourceSlot->GetComputeFunction() && sourceSlot->GetOwner()->GetParent() == nullptr)
        {
            valueCanChange = false;
        }

        if (child->InternalHasAttributeConnection(slot->GetDescription().Get().GetId()) || slot->GetValueDependantSlotCount() != 0 || slot->GetSourceDependantSlotCount() > 1)
        {
            slot->SetSourceDependentSlot(sourceSlot);
            if (valueCanChange)
            {
                notifySlots.PushBack(slot);
                child->InvalidateSlotCore(*slot, GetNextUpdateNumber(), updateNumber, true, true, &notifySlots);
            }
            else
            {
                slot->AddUpdateNumber(updateNumber);
            }
        }
        else
        {
            slot->DetachFromSourceDependentSlot();
            slot->DetachFromValueDependentSlots();
            child->EraseAttributeSlot(slot->GetDescription());

            auto sourceDependantSlots = slot->GetSourceDependantSlots();
            auto valueDependantSlots = slot->GetValueDependantSlots();

            slot->UnsafeClearSourceDependantSlots();
            for (auto i = SInt64(0); i < sourceDependantSlots.GetSize(); ++i)
            {
                if (auto const sourceDependantSlot = sourceDependantSlots.GetValueAt(i).Lock())
                {
                    sourceDependantSlot->UnsafeSetSourceDependentSlot(sourceSlot);
                }
            }

            if (valueCanChange)
            {
                for (auto i = SInt64(0); i < sourceDependantSlots.GetSize(); ++i)
                {
                    if (auto sourceDependantSlot = sourceDependantSlots.GetValueAt(i).Lock())
                    {
                        if (auto const owner = sourceDependantSlot->GetOwner())
                        {
                            owner->InvalidateSlot(sourceDependantSlot, updateNumber, false, &notifySlots);
                        }
                    }
                }
            }

            for (auto i = SInt64(0); i < valueDependantSlots.GetSize(); ++i)
            {
                if (auto valueDependantSlot = valueDependantSlots.GetValueAt(i).Lock())
                {
                    if (auto const owner = valueDependantSlot->GetOwner())
                    {
                        owner->InvalidateSlot(valueDependantSlot, updateNumber, true, valueCanChange ? &notifySlots : nullptr);
                    }
                }
            }
            FW_DEBUG_ASSERT(slot->GetSourceDependantSlotCount() == 0);
            FW_DEBUG_ASSERT(slot->GetValueDependantSlotCount() == 0);

            if (slot.GetUseCount() == 1)
            {
                // Try to reuse capacity of vector.
                sourceDependantSlots.Clear();
                slot->UnsafeSetSourceDependantSlots(std::move(sourceDependantSlots));
                _slotMap->RecycleSlot(std::move(slot));
            }
            else
            {
                FW_DEBUG_ASSERT(false); // TODO: Does this case happen?
            }
        }
    }
}

///
/// @brief Rewire value dependant slots.
///
/// @param[in] slot Slot to rewire.
/// @param[in] start Starting slot of rewiring.
/// @param[in] child Child node.
/// @param[in] updateNumber Update number.
/// @param[in, out] notifySlots Slots to notify.
///
auto AttributeNode::RewireValueDependantSlotsOnAddChild(
  Shared<AttributeSlot> const& slot,
  Shared<AttributeSlot> const& start,
  Shared<AttributeNode> const& child,
  UInt64 const updateNumber,
  AttributeNotifySlotArray& notifySlots) -> void
{
    auto const valueDependantSlots = slot->GetValueDependantSlots();
    for (auto i = SInt64(0); i < valueDependantSlots.GetSize(); ++i)
    {
        if (auto valueDependantSlot = valueDependantSlots.GetValueAt(i).Lock())
        {
            if (!valueDependantSlot->HasSourceDependentSlot())
            {
                if (valueDependantSlot->GetOwner() == child && valueDependantSlot != start)
                {
                    RewireSlotOnAddChild(valueDependantSlot, start, child, updateNumber, notifySlots);
                }
            }
        }
    }
}

///
/// @brief Recursively mark a slot for invalidation.
///
/// Recursively traverse the dependency graph and mark the slot and its dependant slots for invalidation.
/// `updateNumber` is used to create a set of slots which have been updated in specific operations.
///
/// After the traversal, `slot` will be added to `notifySlots`.
///
/// @param[in] slot Slot to mark for invalidation.
/// @param[in] updateNumber Update number.
/// @param[in] notifyThisSlot Whether to notify this slot for invalidation.
/// @param[in, out] notifySlots Slots to notify.
///
/// @note Source dependencies must be updated before calling this function.
///
auto AttributeNode::InvalidateSlot(Shared<AttributeSlot> const& slot, UInt64 const updateNumber, Bool const notifyThisSlot, AttributeNotifySlotArray* notifySlots) -> void
{
    if (slot)
    {
        if (notifyThisSlot && notifySlots)
        {
            notifySlots->PushBack(slot);
        }
        auto const markUpdateNumber = GetNextUpdateNumber();
        InvalidateSlotCore(*slot, markUpdateNumber, updateNumber, true, true, notifySlots);
    }
}

///
/// @brief Update slot by its own compute function.
///
/// @param[in, out] functionChanged Assigns true when function cache was updated.
/// @param[in] slot Attribute slot.
/// @param[in] updateNumber Update number .
///
/// @return true if `slot` has its own compute function.
///
auto AttributeNode::UpdateSlotByComputeFunction(Bool& functionChanged, AttributeSlot& slot, UInt64 const updateNumber) -> Bool
{
    if (auto const& function = slot.GetComputeFunction())
    {
        auto const& references = slot.GetReferences();
        auto const& referenceKind = slot.GetReferenceKind();

        auto dependentSlots = boost::container::small_vector<Shared<AttributeSlot>, 4>();
        dependentSlots.reserve(references.size());
        for (auto const& reference : references)
        {
            if (auto resolved = ResolveValue(reference, updateNumber))
            {
                dependentSlots.push_back(std::move(resolved));
            }
        }
        functionChanged |= slot.SetFunctionCache(function, references, referenceKind);
        slot.SetValueDependentSlots(dependentSlots);
        FW_DEBUG_ASSERT(slot.GetComputeFunctionCache());
        return true;
    }
    return false;
}

///
/// @brief Update slot by its source reference.
///
/// @param[in, out] functionChanged Assigns true when function cache was changed.
/// @param[in] slot Attribute slot.
/// @param[in] updateNumber Update number.
/// @param[in] useResolveValueCore If true, ResolveValueCore() will be used (skips depth probing).
///
/// @return true if `slot` has source dependent slot.
///
auto AttributeNode::UpdateSlotBySourceDependentSlot(Bool& functionChanged, AttributeSlot& slot, UInt64 const updateNumber, Bool const useResolveValueCore) -> Bool
{
    if (auto const sourceSlot = slot.GetSourceDependentSlot())
    {
        auto const& references = sourceSlot->GetReferenceCache();
        auto const& computeFunction = sourceSlot->GetComputeFunctionCache();
        auto const& referenceKind = sourceSlot->GetReferenceKindCache();

        if (referenceKind == StaticAttributeReferenceKind::Direct)
        {
            auto dependentSlots = boost::container::small_vector<Shared<AttributeSlot>, 4>();
            dependentSlots.reserve(references.size());
            for (auto const& reference : references)
            {
                if (auto valueSlot = useResolveValueCore ? ResolveValueCore(reference, updateNumber) : ResolveValue(reference, updateNumber))
                {
                    dependentSlots.push_back(std::move(valueSlot));
                }
            }
            functionChanged |= slot.SetFunctionCache(computeFunction, references, referenceKind);
            slot.SetValueDependentSlots(dependentSlots);
        }
        else if (referenceKind == StaticAttributeReferenceKind::Cache)
        {
            functionChanged |= slot.SetFunctionCache(AttributeComputeFunction::MakeFunction([](std::span<AttributeValue const> const args) -> AttributeValue { return args[0]; }), {}, referenceKind);
            slot.SetValueDependentSlots({&sourceSlot, 1});
        }
        else
        {
            FW_DEBUG_ASSERT(false);
        }
        FW_DEBUG_ASSERT(slot.GetComputeFunctionCache());
        return true;
    }
    return false;
}

///
/// @brief Update slot by its default description.
///
/// @param[in, out] functionChanged Assigns true when function cache was changed.
/// @param[in] slot Attribute slot.
/// @param[in] updateNumber Update number.
/// @param[in] useResolveValueCore If true, ResolveValueCore() will be used (skips depth probing).
///
auto AttributeNode::UpdateSlotByDefaultDescription(Bool& functionChanged, AttributeSlot& slot, UInt64 const updateNumber, Bool const useResolveValueCore) -> void
{
    auto const& description = slot.GetDescription().Get();
    auto const& references = description.GetReferences();
    auto const& computeFunction = description.GetComputeFunction();
    auto const& referenceKind = description.GetReferenceKind();

    auto dependentSlots = boost::container::small_vector<Shared<AttributeSlot>, 4>();
    dependentSlots.reserve(references.size());
    for (auto const& reference : references)
    {
        if (auto valueSlot = useResolveValueCore ? ResolveValueCore(reference, updateNumber) : ResolveValue(reference, updateNumber))
        {
            dependentSlots.push_back(std::move(valueSlot));
        }
    }
    functionChanged |= slot.SetFunctionCache(computeFunction, references, referenceKind);
    slot.SetValueDependentSlots(dependentSlots);
    FW_DEBUG_ASSERT(slot.GetComputeFunctionCache());
}

///
/// @brief Recursively update value of attributes.
///
/// Recursively traverse dependency graph and mark slots that have potentially changed value.
/// `markUpdateNumber` is used to track whether a slot has already been updated in the current traversal.
/// `updateNumber` is used to create a set of slots which have been updated in specific operations.
///
/// @param[in] slot A slot to update.
/// @param[in] markUpdateNumber Mark update number.
/// @param[in] updateNumber Update number.
/// @param[in] invalidateSourceDependantSlots Whether to invalidate source dependant slots.
/// @param[in] invalidateValueDependantSlots Whether to invalidate value dependant slots.
/// @param[in] notifyThisSlot Whether to notify this slot for invalidation. Dependant slots will still be notified.
/// @param[in, out] notifySlots List of slots to notify value change.
///
/// @note Source dependencies must be updated before calling this function.
///
auto AttributeNode::InvalidateSlotCore(
  AttributeSlot& slot,
  UInt64 const markUpdateNumber,
  UInt64 const updateNumber,
  Bool const invalidateSourceDependantSlots,
  Bool const invalidateValueDependantSlots,
  AttributeNotifySlotArray* notifySlots) -> void
{
    FW_DEBUG_ASSERT(slot.GetOwner() == GetSelf());

    // Prevent multiple updates within the same traversal.
    if (markUpdateNumber <= slot.GetMarkUpdateNumber())
    {
        FW_DEBUG_ASSERT(slot.GetComputeFunctionCache());
        return;
    }
    slot.SetMarkUpdateNumber(markUpdateNumber);

    // We have to detach dependent slots before calling ResolveValue() since it may trigger invalidation on parent node.
    slot.DetachFromValueDependentSlots();
    slot.ClearValueCache();

    auto functionChanged = False;

    if (!UpdateSlotByComputeFunction(functionChanged, slot, updateNumber))
    {
        if (!UpdateSlotBySourceDependentSlot(functionChanged, slot, updateNumber, false))
        {
            UpdateSlotByDefaultDescription(functionChanged, slot, updateNumber, false);
        }
    }

    if (invalidateSourceDependantSlots && functionChanged)
    {
        auto const sourceDependantSlots = slot.GetSourceDependantSlots();
        for (auto i = SInt64(0); i < sourceDependantSlots.GetSize(); ++i)
        {
            if (auto const sourceDependantSlot = sourceDependantSlots.GetValueAt(i).Lock())
            {
                if (auto const node = sourceDependantSlot->GetOwner())
                {
                    if (notifySlots)
                    {
                        notifySlots->PushBack(sourceDependantSlot);
                    }
                    node->InvalidateSlotCore(*sourceDependantSlot, markUpdateNumber, updateNumber, invalidateSourceDependantSlots, invalidateValueDependantSlots, notifySlots);
                }
            }
        }
    }

    if (invalidateValueDependantSlots)
    {
        auto const valueDependantSlots = slot.GetValueDependantSlots();
        for (auto i = SInt64(0); i < valueDependantSlots.GetSize(); ++i)
        {
            if (auto const valueDependantSlot = valueDependantSlots.GetValueAt(i).Lock())
            {
                if (auto const node = valueDependantSlot->GetOwner())
                {
                    if (notifySlots)
                    {
                        notifySlots->PushBack(valueDependantSlot);
                    }
                    node->InvalidateSlotCore(*valueDependantSlot, markUpdateNumber, updateNumber, invalidateSourceDependantSlots, invalidateValueDependantSlots, notifySlots);
                }
            }
        }
    }
    slot.AddUpdateNumber(updateNumber);
    FW_DEBUG_ASSERT(slot.GetComputeFunctionCache());
}

///
/// @brief Send notify event recursively.
///
auto AttributeNode::NotifyInvalidatedRecursive(AttributeSlot& slot, UInt64 const updateNumber) -> void
{
    if (!slot.RemoveUpdateNumber(updateNumber))
    {
        return;
    }

    if (auto const owner = slot.GetOwner())
    {
        auto const attributeId = slot.GetDescription().Get().GetId();
        if (owner->InternalHasAttributeConnection(attributeId))
        {
            auto parameter = Event<AttributeEvent::Invalidated>();
            parameter->SetId(attributeId);
            auto event = Event<>(std::move(parameter));
            owner->InternalSendAttributeEvent(attributeId, event);
        }
    }

    {
        auto const sourceDependantSlots = slot.GetSourceDependantSlots();
        for (auto i = SInt64(0); i < sourceDependantSlots.GetSize(); ++i)
        {
            if (auto const sourceDependantSlot = sourceDependantSlots.GetValueAt(i).Lock())
            {
                if (auto const node = sourceDependantSlot->GetOwner())
                {
                    node->NotifyInvalidatedRecursive(*sourceDependantSlot, updateNumber);
                }
            }
        }
    }
    {
        auto const valueDependantSlots = slot.GetValueDependantSlots();
        for (auto i = SInt64(0); i < valueDependantSlots.GetSize(); ++i)
        {
            if (auto const valueDependantSlot = valueDependantSlots.GetValueAt(i).Lock())
            {
                if (auto const node = valueDependantSlot->GetOwner())
                {
                    node->NotifyInvalidatedRecursive(*valueDependantSlot, updateNumber);
                }
            }
        }
    }
}

///
/// @brief Get a temporary array of slots.
///
auto AttributeNode::GetTemporaryNotifySlotArray() -> AttributeNotifySlotArray
{
    return AttributeNotifySlotArray();
}

///
/// @brief Check if an attribute has a connection.
///
/// @param attributeId Attribute ID to check.
///
auto AttributeNode::InternalHasAttributeConnection(AttributeId const attributeId) const -> Bool
{
    auto const slotNumber = SlotNumber(static_cast<UInt64>(attributeId));
    return _signal.HasSlotWithNumber(slotNumber);
}

///
/// @brief Send an attribute event.
///
auto AttributeNode::InternalSendAttributeEvent(AttributeId const attributeId, Event<>& event) -> Bool
{
    auto const slotNumber = SlotNumber(static_cast<UInt64>(attributeId));
    return _signal(slotNumber, event);
}

///
/// @brief Notify value change.
///
/// @param[in] notifySlots Slots to notify.
/// @param[in] updateNumber Update number.
///
auto AttributeNode::NotifyInvalidatedRecursiveAll(AttributeNotifySlotArray const& notifySlots, UInt64 const updateNumber) -> void
{
    for (auto const& weakSlot : notifySlots.GetSlots())
    {
        if (auto const slot = weakSlot.Lock())
        {
            if (auto const owner = slot->GetOwner())
            {
                owner->NotifyInvalidatedRecursive(*slot, updateNumber);
            }
        }
    }
}

///
/// @brief Basic check for reference loop.
///
auto AttributeNode::CheckReferenceLoop(StaticAttributeBaseRef reference) -> Bool
{
    auto stack = boost::container::small_vector<AttributeId, 8>();
    return [](this auto self, auto const& reference, auto& stack) -> Bool {
        if (std::find_if(stack.begin(), stack.end(), [&](auto r) { return r == reference.Get().GetId(); }) == stack.end())
        {
            stack.push_back(reference.Get().GetId());
            for (auto const& ref : reference.Get().GetReferences())
            {
                if (!self(ref, stack))
                {
                    FW_DEBUG_ASSERT(false);
                    return false;
                }
            }
            stack.pop_back();
            return true;
        }
        FW_DEBUG_ASSERT(false);
        return false;
    }(reference, stack);
}
}
