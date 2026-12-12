// SPDX-License-Identifier: MPL-2.0 OR CC0-1.0
#include "Gallery.Pages.Typography.hpp"

#include <Futurewalker.Application.FlexLayout.hpp>
#include <Futurewalker.Application.PaddingView.hpp>
#include <Futurewalker.Application.ScrollView.hpp>
#include <Futurewalker.Application.BoxView.hpp>
#include <Futurewalker.Application.ClipView.hpp>
#include <Futurewalker.Application.Icon.hpp>

#include <Futurewalker.Resource.ResourceManager.hpp>
#include <Futurewalker.Resource.Resource.hpp>

#include <Futurewalker.Graphics.SvgDocument.hpp>

#include <Futurewalker.Component.Lamp.TextView.hpp>
#include <Futurewalker.Component.Lamp.Style.hpp>

#include "Resource/Gallery.hpp"
#include "Resource/Gallery.String.TypographyPage.hpp"

namespace Futurewalker::Gallery
{
namespace
{
auto MakeTextView(StaticAttributeRef<Dp> const fontSize, String const text) -> Shared<View>
{
    auto textView = Lamp::TextView::MakeWithText(text);
    AttributeNode::SetReference<Lamp::TextViewStyle::FontSize>(*textView, fontSize);
    return textView;
}

auto MakeTextViewWithColors(StaticAttributeRef<Dp> const fontSize, RGBAColor const& fg, RGBAColor const& bg, String const& text)
{
    auto textView = Lamp::TextView::MakeWithText(text);
    AttributeNode::SetReference<Lamp::TextViewStyle::FontSize>(*textView, fontSize);
    AttributeNode::SetValue<Lamp::TextViewStyle::Color>(*textView, fg);
    auto padding =PaddingView::MakeWithPaddingAndContent(Lamp::Style::Padding40, textView);
    auto box = BoxView::MakeWithContent(padding);
    box->SetBackgroundColor(bg);
    box->SetBackgroundAlpha(1.0);
    return box;
}

auto MakeFontSizeList()
{
    auto innerColumn = FlexLayout::Make();
    innerColumn->SetCrossAxisAlignment(FlexLayoutCrossAxisAlignment::Start);
    innerColumn->AddChild(MakeTextView(Lamp::Style::FontSize70, u8"FontSize70"));
    innerColumn->AddChild(MakeTextView(Lamp::Style::FontSize80, u8"FontSize80"));
    innerColumn->AddChild(MakeTextView(Lamp::Style::FontSize100, u8"FontSize100"));
    innerColumn->AddChild(MakeTextView(Lamp::Style::FontSize200, u8"FontSize200"));
    innerColumn->AddChild(MakeTextView(Lamp::Style::FontSize300, u8"FontSize300"));
    innerColumn->AddChild(MakeTextView(Lamp::Style::FontSize400, u8"FontSize400"));
    innerColumn->AddChild(MakeTextView(Lamp::Style::FontSize500, u8"FontSize500"));
    innerColumn->AddChild(MakeTextView(Lamp::Style::FontSize600, u8"FontSize600"));
    innerColumn->AddChild(MakeTextView(Lamp::Style::FontSize700, u8"FontSize700"));
    innerColumn->AddChild(MakeTextView(Lamp::Style::FontSize800, u8"FontSize800"));
    innerColumn->AddChild(MakeTextView(Lamp::Style::FontSize900, u8"FontSize900"));
    innerColumn->AddChild(MakeTextView(Lamp::Style::FontSize1000, u8"FontSize1000"));
    innerColumn->AddChild(MakeTextView(Lamp::Style::FontSize1100, u8"FontSize1100"));
    innerColumn->AddChild(MakeTextView(Lamp::Style::FontSize1200, u8"FontSize1200"));
    innerColumn->AddChild(MakeTextView(Lamp::Style::FontSize1300, u8"FontSize1300"));
    innerColumn->AddChild(MakeTextView(Lamp::Style::FontSize1400, u8"FontSize1400"));

    auto padding = PaddingView::MakeWithPaddingAndContent(Lamp::Style::Padding160, innerColumn);
    auto clip = ClipView::MakeWithContent(padding);
    clip->SetCornerRadius(Lamp::Style::CornerRadius80);
    auto container = BoxView::MakeWithContent(clip);
    container->SetBackgroundColor(Lamp::Style::ColorSurfaceContainer);
    container->SetBorderColor(Lamp::Style::ColorOutlineVariant);
    container->SetCornerRadius(Lamp::Style::CornerRadius80);
    container->SetBorderWidth(1);
    return container;
}

auto MakeGammaTestList()
{
    auto innerColumn = FlexLayout::Make();
    innerColumn->SetCrossAxisAlignment(FlexLayoutCrossAxisAlignment::Start);
    auto const text = String(u8"Welcome to the Futurewalker Gallery!");
    innerColumn->AddChild(MakeTextViewWithColors(Lamp::Style::FontSize1000, RGBAColor(0, 0, 0, 1), RGBAColor(1, 1, 1, 1), text));
    innerColumn->AddChild(MakeTextViewWithColors(Lamp::Style::FontSize1000, RGBAColor(1, 1, 1, 1), RGBAColor(0, 0, 0, 1), text));
    innerColumn->AddChild(MakeTextViewWithColors(Lamp::Style::FontSize1000, RGBAColor(0, 0, 0, 1), RGBAColor::MakeFromHex(0xFEF7FFFF), text));
    innerColumn->AddChild(MakeTextViewWithColors(Lamp::Style::FontSize1000, RGBAColor(0, 0, 0, 1), RGBAColor::MakeFromHex(0xF3EDF7FF), text));
    innerColumn->AddChild(MakeTextViewWithColors(Lamp::Style::FontSize1000, RGBAColor(1, 0, 0, 1), RGBAColor(0, 1, 0, 1), text));
    innerColumn->AddChild(MakeTextViewWithColors(Lamp::Style::FontSize1000, RGBAColor(0, 1, 0, 1), RGBAColor(1, 0, 0, 1), text));
    innerColumn->AddChild(MakeTextViewWithColors(Lamp::Style::FontSize200, RGBAColor(0, 0, 0, 1), RGBAColor(1, 1, 1, 1), text));
    innerColumn->AddChild(MakeTextViewWithColors(Lamp::Style::FontSize200, RGBAColor(1, 1, 1, 1), RGBAColor(0, 0, 0, 1), text));
    innerColumn->AddChild(MakeTextViewWithColors(Lamp::Style::FontSize200, RGBAColor(0, 0, 0, 1), RGBAColor::MakeFromHex(0xFEF7FFFF), text));
    innerColumn->AddChild(MakeTextViewWithColors(Lamp::Style::FontSize200, RGBAColor(0, 0, 0, 1), RGBAColor::MakeFromHex(0xF3EDF7FF), text));
    innerColumn->AddChild(MakeTextViewWithColors(Lamp::Style::FontSize200, RGBAColor(1, 0, 0, 1), RGBAColor(0, 1, 0, 1), text));
    innerColumn->AddChild(MakeTextViewWithColors(Lamp::Style::FontSize200, RGBAColor(0, 1, 0, 1), RGBAColor(1, 0, 0, 1), text));
    auto padding = PaddingView::MakeWithPaddingAndContent(Lamp::Style::Padding240, innerColumn);
    auto clip = ClipView::MakeWithContent(padding);
    clip->SetCornerRadius(Lamp::Style::CornerRadius80);
    auto container = BoxView::MakeWithContent(clip);
    container->SetBackgroundColor(Lamp::Style::ColorSurfaceContainer);
    container->SetBorderColor(Lamp::Style::ColorOutlineVariant);
    container->SetCornerRadius(Lamp::Style::CornerRadius80);
    container->SetBorderWidth(1);
    return container;
}
}

auto TypographyPage::Make() -> Shared<TypographyPage>
{
    return View::MakeDerived<TypographyPage>();
}

TypographyPage::TypographyPage(PassKey<View> key)
  : View(key)
{
}

auto TypographyPage::Initialize() -> void
{
    auto resource = ResourceManager::GetResource(M::Gallery);

    auto column = FlexLayout::Make();
    column->SetDirection(FlexLayoutDirection::Column);
    column->SetMainAxisSize(FlexLayoutMainAxisSize::Max);
    column->SetMainAxisAlignment(FlexLayoutMainAxisAlignment::Start);
    column->SetCrossAxisAlignment(FlexLayoutCrossAxisAlignment::Stretch);
    column->SetCrossAxisSize(FlexLayoutCrossAxisSize::Max);
    {
        auto text = Lamp::TextView::MakeWithText(resource->LoadString(R::Gallery::String::TypographyPage::Title));
        AttributeNode::SetReference<Lamp::TextViewStyle::FontSize>(*text, Lamp::Style::FontSize700);
        column->AddChild(text);
    }
    {
        auto text = Lamp::TextView::MakeWithText(resource->LoadString(R::Gallery::String::TypographyPage::FontSizeDescription));
        AttributeNode::SetReference<Lamp::TextViewStyle::FontSize>(*text, Lamp::Style::FontSize100);
        AttributeNode::SetReference<Lamp::TextViewStyle::Color>(*text, Lamp::Style::ColorOnSurfaceVariant);
        FlexLayout::SetChildMargin(text, EdgeInsets(0, 10, 0, 0));
        column->AddChild(text);
    }
    {
        auto fontSizeListContainer = MakeFontSizeList();
        FlexLayout::SetChildMargin(fontSizeListContainer, EdgeInsets(0, 10, 0, 0));
        column->AddChild(fontSizeListContainer);
    }
    {
        auto text = Lamp::TextView::MakeWithText(resource->LoadString(R::Gallery::String::TypographyPage::AntiAliasingDescription));
        AttributeNode::SetReference<Lamp::TextViewStyle::FontSize>(*text, Lamp::Style::FontSize100);
        AttributeNode::SetReference<Lamp::TextViewStyle::Color>(*text, Lamp::Style::ColorOnSurfaceVariant);
        FlexLayout::SetChildMargin(text, EdgeInsets(0, 10, 0, 0));
        column->AddChild(text);
    }
    {
        auto gammaTestContainer = MakeGammaTestList();
        FlexLayout::SetChildMargin(gammaTestContainer, EdgeInsets(0, 10, 0, 0));
        column->AddChild(gammaTestContainer);
    }
    auto columnPadding = PaddingView::MakeWithPaddingAndContent(Lamp::Style::Padding240, column);
    auto scroll = ScrollView::MakeWithContent(columnPadding);
    scroll->SetDirection(ScrollViewDirection::Vertical);
    AddChildFront(scroll);
}
}
