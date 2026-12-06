// SPDX-License-Identifier: MPL-2.0
#pragma once

#include "Futurewalker.Attribute.Prelude.hpp"

#include "Futurewalker.Core.Memory.hpp"
#include "Futurewalker.Core.Identifier.hpp"
#include "Futurewalker.Base.UniqueIdentifier.hpp"

#include <list>

namespace FW_DETAIL_NS
{
namespace FW_EXPORT
{
class AttributeNode;
using AttributeNodeList = std::list<Shared<AttributeNode>>;
using AttributeNodeId = Identifier<UInt64, AttributeNode>;
using UniqueAttributeNodeId = UniqueIdentifier<UInt64, AttributeNode>;
}
}
