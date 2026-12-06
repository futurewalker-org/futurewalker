// SPDX-License-Identifier: MPL-2.0
#pragma once

#include "Futurewalker.Attribute.StaticAttributeType.hpp"
#include "Futurewalker.Attribute.StaticAttributeBase.hpp"
#include "Futurewalker.Attribute.AttributeValue.hpp"
#include "Futurewalker.Attribute.AttributeComputeFunction.hpp"

#include "Futurewalker.Base.UniqueIdentifier.hpp"

#include "Futurewalker.Core.NonCopyable.hpp"
#include "Futurewalker.Core.Pointer.hpp"
#include "Futurewalker.Core.StaticReference.hpp"

#include <variant>
#include <array>

namespace FW_DETAIL_NS
{
namespace FW_EXPORT
{
///
/// @brief Attribute description.
///
/// @tparam T Value type of attribute.
///
template <class T>
class StaticAttribute : public StaticAttributeBase
{
public:
    ///
    /// @brief Value type.
    ///
    using ValueType = T;

    ///
    /// @brief Create new attribute with default value.
    ///
    /// @param value Initial value of attribute. 
    ///
    static auto MakeWithDefaultValue(
#if FW_ENABLE_DEBUG
      Pointer<char const> name,
#endif
      T const& value) -> StaticAttribute<T>
    {
        return StaticAttribute<T>(
#if FW_ENABLE_DEBUG
          name,
#endif
          AttributeComputeFunction::MakeValue(AttributeValue(value)),
          {},
          StaticAttributeReferenceKind::Direct);
    }

    ///
    /// @brief Create new attribute with default reference.
    ///
    /// @param reference Initial reference value of attribute.
    ///
    template <auto const& Reference>
    static auto MakeWithDefaultReference(
#if FW_ENABLE_DEBUG
      Pointer<char const> name
#endif
      ) -> StaticAttribute<T>
    {
        auto const reference = StaticAttributeBaseRef(Reference);
        return StaticAttribute<T>(
#if FW_ENABLE_DEBUG
          name,
#endif
          AttributeComputeFunction::MakeFunction([](std::span<AttributeValue const> const references) -> AttributeValue { return references[0]; }),
          {&reference, 1},
          StaticAttributeReferenceKind::Direct);
    }

    ///
    /// @brief Create new attribute with default cached reference.
    ///
    /// @param reference Initial reference value of attribute.
    ///
    template <auto const& Reference>
    static auto MakeWithDefaultCache(
#if FW_ENABLE_DEBUG
      Pointer<char const> name
#endif
      ) -> StaticAttribute<T>
    {
        auto const reference = StaticAttributeBaseRef(Reference);
        return StaticAttribute<T>(
#if FW_ENABLE_DEBUG
          name,
#endif
          AttributeComputeFunction::MakeFunction([](std::span<AttributeValue const> const references) -> AttributeValue { return references[0]; }),
          {&reference, 1},
          StaticAttributeReferenceKind::Cache);
    }

    ///
    /// @brief Create new attribute with default reference.
    ///
    /// @tparam References Referenced attributes.
    ///
    /// @param f Compute function of attribute.
    ///
    template <auto const&... References, class F>
    static auto MakeWithDefaultFunction(
#if FW_ENABLE_DEBUG
      Pointer<char const> name,
#endif
      F f) -> StaticAttribute<T>
    {
        auto constexpr references = std::array {StaticAttributeBaseRef(References)...};
        return StaticAttribute<T>(
#if FW_ENABLE_DEBUG
          name,
#endif
          AttributeComputeFunction::MakeFunctionWrapper<T, typename std::remove_reference_t<decltype(References)>::ValueType...>(f),
          references,
          StaticAttributeReferenceKind::Direct);
    }

private:
    StaticAttribute() = delete;

    StaticAttribute(
#if FW_ENABLE_DEBUG
      Pointer<char const> name,
#endif
      AttributeComputeFunction const& computeFunction,
      std::span<StaticAttributeBaseRef const> const references,
      StaticAttributeReferenceKind const referenceKind)
      : StaticAttributeBase {
#if FW_ENABLE_DEBUG
            name,
#endif
            computeFunction,
            references,
            referenceKind}
    {
    }
};
}
}
