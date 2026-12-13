// SPDX-License-Identifier: MPL-2.0

#include "Futurewalker.Component.Lamp.TextButton.hpp"
#include "Futurewalker.Component.Lamp.TextView.hpp"
#include "Futurewalker.Component.Lamp.IconView.hpp"
#include "Futurewalker.Component.Lamp.ButtonView.hpp"

#include "Futurewalker.Application.IconView.hpp"
#include "Futurewalker.Application.FlexLayout.hpp"
#include "Futurewalker.Application.PaddingView.hpp"
#include "Futurewalker.Application.ConstrainedView.hpp"

#include "Futurewalker.Attribute.StaticAttribute.hpp" 

namespace FW_LAMP_DETAIL_NS
{
auto TextButton::Make() -> Shared<TextButton>
{
    return View::MakeDerived<TextButton>();
}

auto TextButton::MakeWithContent(Shared<View> content) -> Shared<TextButton>
{
    auto button = Make();
    button->SetContent(content);
    return button;
}

auto TextButton::MakeWithText(AttributeArg<String> const& text) -> Shared<TextButton>
{
    auto textView = TextView::MakeWithText(text);
    return MakeWithContent(textView);
}

auto TextButton::MakeWithTextAndIcon(AttributeArg<String> const& text, AttributeArg<Icon> const& icon) -> Shared<TextButton>
{
    FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_FUNCTION(EdgeInsets, AttributeIconMargin, [](Dp const& s) { return EdgeInsets(0, 0, s, 0); }, TextButtonStyle::IconSpace);

    auto textView = TextView::MakeWithText(text);
    auto iconView = IconView::MakeWithIcon(icon);
    auto flex = FlexLayout::Make();
    flex->SetDirection(FlexLayoutDirection::Row);
    flex->SetMainAxisAlignment(FlexLayoutMainAxisAlignment::Start);
    flex->SetCrossAxisAlignment(FlexLayoutCrossAxisAlignment::Stretch);
    flex->SetMainAxisSize(FlexLayoutMainAxisSize::Min);
    flex->SetCrossAxisSize(FlexLayoutCrossAxisSize::Min);
    flex->AddChild(PaddingView::MakeWithPaddingAndContent(AttributeIconMargin, iconView));
    flex->AddChild(textView);
    FlexLayout::SetChildGrowFactor(textView, 1.0);
    FlexLayout::SetChildShrinkFactor(textView, 1.0);
    return MakeWithContent(flex);
}

auto TextButton::SetContent(Shared<View> content) -> void
{
    if (_paddingView)
    {
        _paddingView->SetContent(content);
    }
}

auto TextButton::GetContent() -> Shared<View>
{
    if (_paddingView)
    {
        return _paddingView->GetContent();
    }
    return {};
}

auto TextButton::SetAllowedButtons(Flags<PointerButtonFlag> const buttons) -> void
{
    if (_buttonView)
    {
        _buttonView->SetAllowedButtons(buttons);
    }
}

auto TextButton::SetAllowedActions(Flags<ButtonViewActionFlag> const actions) -> void
{
    if (_buttonView)
    {
        _buttonView->SetAllowedActions(actions);
    }
}

TextButton::TextButton(PassKey<View> key)
  : View(key)
{
}

auto TextButton::Initialize() -> void
{
    FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_FUNCTION(AxisConstraints, AttributeHeightConstraints, [](Dp const& s) { return AxisConstraints::MakeUnbounded(s); }, TextButtonStyle::MinimumHeight);

    _paddingView = PaddingView::MakeWithPaddingAndContent(TextButtonStyle::Padding, _buttonView);
    _paddingView->SetPadding(TextButtonStyle::Padding);

    _constrainedView = ConstrainedView::MakeWithContent(_paddingView);
    _constrainedView->SetHeightConstraints(AttributeHeightConstraints);

    _buttonView = ButtonView::MakeWithContent(_constrainedView);
    _buttonView->SetBackgroundColor(TextButtonStyle::BackgroundColor);
    _buttonView->SetBackgroundAlpha(TextButtonStyle::BackgroundAlpha);
    _buttonView->SetDisabledBackgroundColor(TextButtonStyle::DisabledBackgroundColor);
    _buttonView->SetDisabledBackgroundAlpha(TextButtonStyle::DisabledBackgroundAlpha);
    _buttonView->SetBorderColor(TextButtonStyle::BorderColor);
    _buttonView->SetBorderAlpha(TextButtonStyle::BorderAlpha);
    _buttonView->SetBorderWidth(TextButtonStyle::BorderWidth);
    _buttonView->SetDisabledBorderColor(TextButtonStyle::DisabledBorderColor);
    _buttonView->SetDisabledBorderAlpha(TextButtonStyle::DisabledBorderAlpha);
    _buttonView->SetDisabledBorderWidth(TextButtonStyle::DisabledBorderWidth);
    _buttonView->SetFocusedBorderColor(TextButtonStyle::FocusedBorderColor);
    _buttonView->SetFocusedBorderAlpha(TextButtonStyle::FocusedBorderAlpha);
    _buttonView->SetFocusedBorderWidth(TextButtonStyle::FocusedBorderWidth);
    _buttonView->SetHighlightColor(TextButtonStyle::HighlightColor);
    _buttonView->SetHoverHighlightAlpha(TextButtonStyle::HoverHighlightAlpha);
    _buttonView->SetPressHighlightAlpha(TextButtonStyle::PressHighlightAlpha);
    _buttonView->SetCornerRadius(TextButtonStyle::CornerRadius);

    FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_VALUE(RGBAColor, AttributeTextColorCache, {});
    FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_VALUE(RGBAColor, AttributeDisabledTextColorCache, {});
    FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_VALUE(RGBAColor, AttributeIconColorCache, {});
    FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_VALUE(RGBAColor, AttributeDisabledIconColorCache, {});
    FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_VALUE(Dp, AttributeTextFontSizeCache, {0});
    FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_VALUE(Graphics::FontWeight, AttributeTextFontWeightCache, {0});
    FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_VALUE(Graphics::FontWidth, AttributeTextFontWidthCache, {0});
    FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_VALUE(Graphics::FontSlant, AttributeTextFontSlantCache, {});
    FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_VALUE(Graphics::FontFamily, AttributeTextFontFamilyCache, {});
    FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_VALUE(TextViewHorizontalAlignment, AttributeTextHorizontalAlignmentCache, {});
    FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_VALUE(TextViewVerticalAlignment, AttributeTextVerticalAlignmentCache, {});
    FW_LOCAL_STATIC_ATTRIBUTE_DEFAULT_VALUE(TextViewVerticalTrim, AttributeTextVerticalTrimCache, {});

    AttributeNode::SetCache<AttributeTextColorCache>(*this, TextButtonStyle::TextColor);
    AttributeNode::SetCache<AttributeDisabledTextColorCache>(*this, TextButtonStyle::DisabledTextColor);
    AttributeNode::SetCache<AttributeIconColorCache>(*this, TextButtonStyle::IconColor);
    AttributeNode::SetCache<AttributeDisabledIconColorCache>(*this, TextButtonStyle::DisabledIconColor);
    AttributeNode::SetCache<AttributeTextFontSizeCache>(*this, TextButtonStyle::TextFontSize);
    AttributeNode::SetCache<AttributeTextFontWeightCache>(*this, TextButtonStyle::TextFontWeight);
    AttributeNode::SetCache<AttributeTextFontWidthCache>(*this, TextButtonStyle::TextFontWidth);
    AttributeNode::SetCache<AttributeTextFontSlantCache>(*this, TextButtonStyle::TextFontSlant);
    AttributeNode::SetCache<AttributeTextFontFamilyCache>(*this, TextButtonStyle::TextFontFamily);
    AttributeNode::SetCache<AttributeTextHorizontalAlignmentCache>(*this, TextButtonStyle::TextHorizontalAlignment);
    AttributeNode::SetCache<AttributeTextVerticalAlignmentCache>(*this, TextButtonStyle::TextVerticalAlignment);
    AttributeNode::SetCache<AttributeTextVerticalTrimCache>(*this, TextButtonStyle::TextVerticalTrim);

    AttributeNode::SetReference<TextViewStyle::Color>(*_buttonView, AttributeTextColorCache);
    AttributeNode::SetReference<TextViewStyle::DisabledColor>(*_buttonView, AttributeDisabledTextColorCache);
    AttributeNode::SetReference<TextViewStyle::FontSize>(*_buttonView, AttributeTextFontSizeCache);
    AttributeNode::SetReference<TextViewStyle::FontWeight>(*_buttonView, AttributeTextFontWeightCache);
    AttributeNode::SetReference<TextViewStyle::FontWidth>(*_buttonView, AttributeTextFontWidthCache);
    AttributeNode::SetReference<TextViewStyle::FontSlant>(*_buttonView, AttributeTextFontSlantCache);
    AttributeNode::SetReference<TextViewStyle::FontFamily>(*_buttonView, AttributeTextFontFamilyCache);
    AttributeNode::SetReference<TextViewStyle::HorizontalAlignment>(*_buttonView, AttributeTextHorizontalAlignmentCache);
    AttributeNode::SetReference<TextViewStyle::VerticalAlignment>(*_buttonView, AttributeTextVerticalAlignmentCache);
    AttributeNode::SetReference<TextViewStyle::VerticalTrim>(*_buttonView, AttributeTextVerticalTrimCache);
    AttributeNode::SetReference<IconViewStyle::Color>(*_buttonView, AttributeIconColorCache);
    AttributeNode::SetReference<IconViewStyle::DisabledColor>(*_buttonView, AttributeDisabledIconColorCache);

    AddChildBack(_buttonView);

    EventReceiver::Connect(*this, *this, &TextButton::ReceiveEvent);
}

auto TextButton::ReceiveEvent(Event<>& event) -> Bool
{
    if (event.Is<ButtonViewEvent>())
    {
        if (event.Is<ButtonViewEvent::Press>())
        {
            auto pressEvent = Event<>(Event<TextButtonEvent::Press>());
            SendEvent(pressEvent);
        }
        return true;
    }
    return false;
}
}
