// SPDX-License-Identifier: MPL-2.0
#pragma once

#include "Futurewalker.Core.Memory.hpp"
#include "Futurewalker.Core.Primitive.hpp"

namespace FW_DETAIL_NS
{
template <class Signature>
class SlotImpl;

namespace FW_EXPORT
{
template <class Signature>
class Slot;

///
/// @brief 64-bit unsigned integer value used to identify slots in a combiner-specific way.
///
using SlotNumber = Integer<uint64_t, class SlotNumberTag>;
}
}
