// SPDX-License-Identifier: MPL-2.0
#pragma once

#include "Futurewalker.Attribute.Prelude.hpp"

#include "Futurewalker.Core.StaticReference.hpp"
#include "Futurewalker.Core.Function.hpp"
#include "Futurewalker.Core.Pointer.hpp"

#include <variant>
#include <span>

namespace FW_DETAIL_NS
{
class StaticAttributeBase;
using StaticAttributeBaseRef = StaticReference<StaticAttributeBase const>;

///
/// @brief Kind of reference of static attribute.
///
enum class StaticAttributeReferenceKind
{
    Direct, //!< Direct reference.
    Cache,  //!< Cached reference.
};
}
