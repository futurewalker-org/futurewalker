// SPDX-License-Identifier: MPL-2.0

#include "Futurewalker.Component.Lamp.MenuItemViewBuilder.hpp"
#include "Futurewalker.Component.Lamp.MenuItemView.hpp"
#include "Futurewalker.Component.Lamp.TextView.hpp"
#include "Futurewalker.Component.Lamp.IconView.hpp"
#include "Futurewalker.Component.Lamp.Separator.hpp"
#include "Futurewalker.Component.Lamp.Style.hpp"

#include "Futurewalker.Application.MenuItem.hpp"
#include "Futurewalker.Application.KeyFunction.hpp"

#include "Futurewalker.Resource.ResourceManager.hpp"
#include "Futurewalker.Resource.Resource.hpp"

#include "Futurewalker.Graphics.SvgDocument.hpp"

#include "Futurewalker.Base.Debug.hpp"

#include "Resource/Futurewalker.Component.Lamp.hpp"
#include "Resource/Futurewalker.Component.Lamp.Icon.hpp"

namespace FW_LAMP_DETAIL_NS
{
namespace
{
auto GetAccessKeyString(String const& accessKey, Flags<ModifierKeyFlag> const modifiers) -> String
{
    auto parts = std::vector<String>();
    auto modifierStrings = KeyFunction::GetModifierKeyStrings(modifiers);
    parts.insert(parts.end(), modifierStrings.begin(), modifierStrings.end());
    parts.push_back(accessKey);
    return StringFunction::Join(u8"+", parts);
}
}

///
/// @brief Make standard menu item view builder for menu view.
///
auto MenuItemViewBuilder::MakeForMenuView() -> MenuItemViewBuilder
{
    return MenuItemViewBuilder([](MenuItemViewBuilder const&, MenuItem const& item) -> Shared<View> {
        auto const type = item.GetType();
        if (type == MenuItemType::Item)
        {
            auto itemView = MenuItemView::Make();
            if (!item.GetLeadingIcon().IsEmpty())
            {
                auto leadingIcon = IconView::MakeWithIcon(item.GetLeadingIcon());
                AttributeNode::SetReference<IconViewStyle::Size>(*leadingIcon, Style::Size200);
                itemView->SetLeadingView(leadingIcon);
            }
            {
                auto text = TextView::MakeWithText(item.GetTitle());
                AttributeNode::SetValue<TextViewStyle::VerticalTrim>(*text, TextViewVerticalTrim::CapHeight);
                itemView->SetMiddleView(text);
            }
            if (!item.GetTrailingIcon().IsEmpty())
            {
                auto trailingIcon = IconView::MakeWithIcon(item.GetTrailingIcon());
                AttributeNode::SetReference<IconViewStyle::Size>(*trailingIcon, Style::Size200);
                itemView->SetTrailingView(trailingIcon);
            }
            if (!item.GetAccessKey().IsEmpty())
            {
                auto accessKeyString = GetAccessKeyString(item.GetAccessKey(), item.GetAccessKeyModifiers());
                auto accessKeyText = TextView::MakeWithText(accessKeyString);
                AttributeNode::SetReference<TextViewStyle::FontSize>(*accessKeyText, Style::FontSize80);
                AttributeNode::SetValue<TextViewStyle::VerticalTrim>(*accessKeyText, TextViewVerticalTrim::CapHeight);
                accessKeyText->SetEnabled(false);
                itemView->SetTrailingView(accessKeyText);
            }
            return itemView;
        }
        else if (type == MenuItemType::SubMenu)
        {
            auto itemView = MenuItemView::Make();
            if (!item.GetLeadingIcon().IsEmpty())
            {
                auto leadingIcon = IconView::MakeWithIcon(item.GetLeadingIcon());
                AttributeNode::SetReference<IconViewStyle::Size>(*leadingIcon, Style::Size200);
                itemView->SetLeadingView(leadingIcon);
            }
            {
                auto text = TextView::MakeWithText(item.GetTitle());
                AttributeNode::SetValue<TextViewStyle::VerticalTrim>(*text, TextViewVerticalTrim::CapHeight);
                itemView->SetMiddleView(text);
            }
            {
                auto resource = ResourceManager::GetResource(M::Futurewalker::Component::Lamp);
                auto file = resource->LoadFile(R::Futurewalker::Component::Lamp::Icon::ChevronRight);
                auto svg = Graphics::SvgDocument::LoadFromStream(file);
                auto icon = Icon::MakeFromSvgDocument(std::move(svg));
                auto trailingIcon = IconView::MakeWithIcon(icon);
                AttributeNode::SetReference<IconViewStyle::Size>(*trailingIcon, Style::Size200);
                itemView->SetTrailingView(trailingIcon);
            }
            return itemView;
        }
        else if (type == MenuItemType::Separator)
        {
            FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_FUNCTION(Dp, AttributeStartMargin, [](EdgeInsets const& padding) { return padding.leading; }, MenuItemViewStyle::Padding);
            FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_FUNCTION(Dp, AttributeEndMargin, [](EdgeInsets const& padding) { return padding.trailing; }, MenuItemViewStyle::Padding);
            auto separator = Separator::Make();
            separator->SetAlpha(Style::AlphaOpaque);
            separator->SetColor(Style::ColorOutlineVariant);
            separator->SetStartMargin(AttributeStartMargin);
            separator->SetEndMargin(AttributeEndMargin);
            separator->SetLayoutThickness(Style::Size60);
            separator->SetDrawingThickness(Style::Size20);
            return separator;
        }
        else
        {
            FW_DEBUG_ASSERT(false);
        }
        return {};
    });
}

auto MenuItemViewBuilder::Make(MenuItemViewBuilderFunction const& function) -> MenuItemViewBuilder
{
    return MenuItemViewBuilder(function);
}

///
/// @brief Builds item view for the given menu item.
///
/// @param item Menu item.
///
/// @return Menu item view.
///
/// @note Returned view only contains layout for the menu item. Interaction handling (e.g., button) should be provided by the caller.
///
auto MenuItemViewBuilder::Build(MenuItem const& item) const -> Shared<View>
{
    if (_function)
    {
        return _function(*this, item);
    }
    return {};
}

MenuItemViewBuilder::MenuItemViewBuilder(MenuItemViewBuilderFunction const& function)
  : _function(function)
{
}
}
