// SPDX-License-Identifier: MPL-2.0
#pragma once

#include "Futurewalker.Graphics.TypefaceType.hpp"
#include "Futurewalker.Graphics.FontMetrics.hpp"

#include "Futurewalker.Core.NonCopyable.hpp"

namespace FW_GRAPHICS_DETAIL_NS
{
namespace FW_EXPORT
{
class Typeface : NonCopyable
{
public:
    virtual ~Typeface() = 0;
    virtual auto GetMetrics(Dp const size) const -> FontMetrics = 0;
};
}
}
