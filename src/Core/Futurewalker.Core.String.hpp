// SPDX-License-Identifier: MPL-2.0
#pragma once

#include "Futurewalker.Core.StringType.hpp"
#include "Futurewalker.Core.StringData.hpp"
#include "Futurewalker.Core.StringUnit.hpp"
#include "Futurewalker.Core.StringView.hpp"
#include "Futurewalker.Core.Primitive.hpp"
#include "Futurewalker.Core.PointerIterator.hpp"

#include <compare>

namespace FW_DETAIL_NS
{
namespace FW_EXPORT
{
///
/// @brief Container of Unicode characters.
///
/// String is a container class that holds unicode code points encoded in valid sequence of UTF-8 code units.
///
/// ### Encoding
///
/// String always contains valid sequence of UTF-8 code units.
/// Any invalid code points encountered during construction are replaced with U+FFFD.
///
/// While this always-valid property greatly simplifies text processing, it cannot hold potentially invalid UTF-8 sequences.
/// For example, file paths are often represented as byte sequences that may not be valid UTF-8.
///
/// ### Iteration
///
/// String provides cursor based iteration over Unicode code points.
/// To iterate over UTF-8 code units, obtain a view of the underlying UTF-8 sequence using `GetView()`.
///
/// ### Performance characteristics
///
/// Small strings are allocated on the stack, while larger strings are allocated on the heap.
/// Copying strings is cheap due to copy-on-write optimization, but mutating a string may trigger a memory allocation.
///
/// ### Working with standard library strings
///
/// To construct a String from standard library strings, use `MakeFromStdString` for `std::string` and `MakeFromStdU8String` for `std::u8string`.
/// To convert a String to standard library strings, use `ToStdString` and `ToStdU8String`.
///
class String
{
public:
    using IndexType = CodeUnit;
    using ValueType = char8_t;
    using CharType = char32_t;
    using SizeType = SInt64;

    static auto MakeFromStdString(std::string_view const sv) -> String;
    static auto MakeFromStdU8String(std::u8string_view const sv) -> String;

    String() noexcept = default;
    String(String const& other) noexcept = default;
    String(String&& other) noexcept = default;
    auto operator=(String const& other) noexcept -> String& = default;
    auto operator=(String&& other) noexcept -> String& = default;

    String(CharType c) noexcept;
    String(ValueType v) noexcept;
    String(Pointer<ValueType const> chars);
    String(Pointer<ValueType const> chars, SizeType size);
    String(ValueType const* chars);
    String(ValueType const* chars, SizeType size);
    String(StringView view);

    template <Concepts::ContiguousIterator Iter>
    String(Iter begin, Iter end);

    template <Concepts::Integral T>
    String(T const&) = delete;

    String(std::nullptr_t) = delete;

    operator StringView() const noexcept;

    auto operator==(String const& other) const noexcept -> bool;
    auto operator<=>(String const& other) const noexcept -> std::strong_ordering;

    auto IsEmpty() const noexcept -> Bool;
    auto GetBegin() const noexcept -> IndexType;
    auto GetEnd() const noexcept -> IndexType;
    auto GetSize() const noexcept -> IndexType;
    auto GetNext(IndexType const& index, SInt64 const offset = 1) const -> IndexType;
    auto GetPrev(IndexType const& index, SInt64 const offset = 1) const -> IndexType;
    auto GetChar(IndexType const& index, CharType& value) const -> Bool;
    auto GetCharAndNext(IndexType const& index, CharType& value, IndexType& next) const -> Bool;
    auto GetSubString(IndexType const& begin, IndexType const& end) const noexcept -> String;

    auto GetView() const noexcept -> StringView;
    auto Clear() -> void;
    auto Erase(IndexType const& begin, IndexType const& end) -> void;
    auto Replace(IndexType const& begin, IndexType const& end, String const& string) -> void;
    auto Insert(IndexType const& position, String const& string) -> void;
    auto Append(String const& string) -> void;
    auto Swap(String& other) noexcept -> void;

    auto ToStdString() const -> std::string;
    auto ToStdU8String() const -> std::u8string;

private:
    String(StringData<ValueType>&& data) noexcept;
    StringData<ValueType> _data;
};

///
/// @brief Construct String from pair of input iterators.
///
template <Concepts::ContiguousIterator Iter>
String::String(Iter begin, Iter end)
  : String(StringView(begin, end))
{
}
}
}
