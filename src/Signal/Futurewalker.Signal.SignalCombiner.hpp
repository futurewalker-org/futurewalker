// SPDX-License-Identifier: MPL-2.0
#pragma once

#include "Futurewalker.Signal.Prelude.hpp"

#include "Futurewalker.Async.Async.hpp"
#include "Futurewalker.Async.Lazy.hpp"
#include "Futurewalker.Async.AsyncFunction.hpp"

#include "Futurewalker.Core.Optional.hpp"
#include "Futurewalker.Core.TypeTraits.hpp"

#include <cassert>

namespace FW_DETAIL_NS
{
namespace FW_EXPORT
{
template <class>
struct SignalCombinerVoid
{
    using ResultType = void;

    template <class... Args>
    auto operator()(auto&& slots, Args&&... args) -> ResultType
    {
        for (auto&& slot : slots)
        {
            try
            {
                slot(args...);
            }
            catch (...)
            {
                assert(false);
            }
        }
    }
};

///
/// @brief A signal combiner which returns disjunction of each slot's result.
///
template <class>
struct SignalCombinerAnyOf
{
    using ResultType = Bool;

    template <class... Args>
    auto operator()(auto&& slots, Args&&... args) -> ResultType
    {
        auto result = False;
        for (auto&& slot : slots)
        {
            try
            {
                if (auto r = slot(args...))
                {
                    if (*r)
                    {
                        result = true;
                    }
                }
            }
            catch (...)
            {
                assert(false);
            }
        }
        return result;
    }
};

///
/// @brief A signal combiner which returns disjunction of the results of slots matching a specific slot number.
///
template <class>
struct SignalCombinerAnyOfMatched
{
    using ResultType = Bool;

    template <class... Args>
    auto operator()(auto&& slots, SlotNumber const number, Args&&... args) -> ResultType
    {
        auto result = False;
        for (auto&& slot : slots)
        {
            try
            {
                if (slot.GetNumber() == number)
                {
                    if (auto r = slot(args...))
                    {
                        if (*r)
                        {
                            result = true;
                        }
                    }
                }
            }
            catch (...)
            {
                assert(false);
            }
        }
        return result;
    }
};
}
}
