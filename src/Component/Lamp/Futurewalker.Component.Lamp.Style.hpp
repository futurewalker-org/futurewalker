// SPDX-License-Identifier: MPL-2.0
#pragma once

#include "Futurewalker.Component.Lamp.Prelude.hpp"

#include "Futurewalker.Application.CornerRadius.hpp"
#include "Futurewalker.Application.EdgeInsets.hpp"

#include "Futurewalker.Attribute.StaticAttribute.hpp"

#include "Futurewalker.Graphics.FontWeight.hpp"

#include "Futurewalker.Color.hpp"

#include "Futurewalker.Core.NonConstructible.hpp"

namespace FW_LAMP_DETAIL_NS
{
namespace FW_EXPORT
{
///
/// @brief Semantic style attributes.
///
struct Style : NonConstructible
{
    // Semantic colors.
    FW_STATIC_ATTRIBUTE(RGBAColor, ColorPrimary);
    FW_STATIC_ATTRIBUTE(RGBAColor, ColorPrimaryContainer);
    FW_STATIC_ATTRIBUTE(RGBAColor, ColorOnPrimary);
    FW_STATIC_ATTRIBUTE(RGBAColor, ColorOnPrimaryContainer);
    FW_STATIC_ATTRIBUTE(RGBAColor, ColorSecondary);
    FW_STATIC_ATTRIBUTE(RGBAColor, ColorSecondaryContainer);
    FW_STATIC_ATTRIBUTE(RGBAColor, ColorOnSecondary);
    FW_STATIC_ATTRIBUTE(RGBAColor, ColorOnSecondaryContainer);
    FW_STATIC_ATTRIBUTE(RGBAColor, ColorTertiary);
    FW_STATIC_ATTRIBUTE(RGBAColor, ColorTertiaryContainer);
    FW_STATIC_ATTRIBUTE(RGBAColor, ColorOnTertiary);
    FW_STATIC_ATTRIBUTE(RGBAColor, ColorOnTertiaryContainer);
    FW_STATIC_ATTRIBUTE(RGBAColor, ColorSurface);
    FW_STATIC_ATTRIBUTE(RGBAColor, ColorSurfaceVariant);
    FW_STATIC_ATTRIBUTE(RGBAColor, ColorSurfaceDim);
    FW_STATIC_ATTRIBUTE(RGBAColor, ColorSurfaceBright);
    FW_STATIC_ATTRIBUTE(RGBAColor, ColorSurfaceContainerLowest);
    FW_STATIC_ATTRIBUTE(RGBAColor, ColorSurfaceContainerLow);
    FW_STATIC_ATTRIBUTE(RGBAColor, ColorSurfaceContainer);
    FW_STATIC_ATTRIBUTE(RGBAColor, ColorSurfaceContainerHigh);
    FW_STATIC_ATTRIBUTE(RGBAColor, ColorSurfaceContainerHighest);
    FW_STATIC_ATTRIBUTE(RGBAColor, ColorOnSurface);
    FW_STATIC_ATTRIBUTE(RGBAColor, ColorOnSurfaceVariant);
    FW_STATIC_ATTRIBUTE(RGBAColor, ColorOutline);
    FW_STATIC_ATTRIBUTE(RGBAColor, ColorOutlineVariant);
    FW_STATIC_ATTRIBUTE(RGBAColor, ColorError);
    FW_STATIC_ATTRIBUTE(RGBAColor, ColorErrorContainer);
    FW_STATIC_ATTRIBUTE(RGBAColor, ColorOnError);
    FW_STATIC_ATTRIBUTE(RGBAColor, ColorOnErrorContainer);

    // Alpha values.
    FW_STATIC_ATTRIBUTE(Channel, AlphaNone); // Fully transparent
    FW_STATIC_ATTRIBUTE(Channel, AlphaOpaque); // Fully opaque
    FW_STATIC_ATTRIBUTE(Channel, AlphaEnabled);  // Enabled state
    FW_STATIC_ATTRIBUTE(Channel, AlphaDisabled); // Disabled state
    FW_STATIC_ATTRIBUTE(Channel, AlphaHighlightHover); // Highlight on hover
    FW_STATIC_ATTRIBUTE(Channel, AlphaHighlightPress); // Highlight on press

    // Size values for dimensions which scale with the font size.
    FW_STATIC_ATTRIBUTE(Dp, Size0);
    FW_STATIC_ATTRIBUTE(Dp, Size10);
    FW_STATIC_ATTRIBUTE(Dp, Size20);
    FW_STATIC_ATTRIBUTE(Dp, Size30);
    FW_STATIC_ATTRIBUTE(Dp, Size40);
    FW_STATIC_ATTRIBUTE(Dp, Size50);
    FW_STATIC_ATTRIBUTE(Dp, Size60);
    FW_STATIC_ATTRIBUTE(Dp, Size70);
    FW_STATIC_ATTRIBUTE(Dp, Size80);
    FW_STATIC_ATTRIBUTE(Dp, Size90);
    FW_STATIC_ATTRIBUTE(Dp, Size100);
    FW_STATIC_ATTRIBUTE(Dp, Size110);
    FW_STATIC_ATTRIBUTE(Dp, Size120);
    FW_STATIC_ATTRIBUTE(Dp, Size130);
    FW_STATIC_ATTRIBUTE(Dp, Size140);
    FW_STATIC_ATTRIBUTE(Dp, Size150);
    FW_STATIC_ATTRIBUTE(Dp, Size160);
    FW_STATIC_ATTRIBUTE(Dp, Size170);
    FW_STATIC_ATTRIBUTE(Dp, Size180);
    FW_STATIC_ATTRIBUTE(Dp, Size190);
    FW_STATIC_ATTRIBUTE(Dp, Size200);
    FW_STATIC_ATTRIBUTE(Dp, Size220);
    FW_STATIC_ATTRIBUTE(Dp, Size240);
    FW_STATIC_ATTRIBUTE(Dp, Size260);
    FW_STATIC_ATTRIBUTE(Dp, Size280);
    FW_STATIC_ATTRIBUTE(Dp, Size300);
    FW_STATIC_ATTRIBUTE(Dp, Size320);
    FW_STATIC_ATTRIBUTE(Dp, Size340);
    FW_STATIC_ATTRIBUTE(Dp, Size360);
    FW_STATIC_ATTRIBUTE(Dp, Size380);
    FW_STATIC_ATTRIBUTE(Dp, Size400);
    FW_STATIC_ATTRIBUTE(Dp, Size420);
    FW_STATIC_ATTRIBUTE(Dp, Size440);
    FW_STATIC_ATTRIBUTE(Dp, Size460);
    FW_STATIC_ATTRIBUTE(Dp, Size480);
    FW_STATIC_ATTRIBUTE(Dp, Size500);
    FW_STATIC_ATTRIBUTE(Dp, Size520);
    FW_STATIC_ATTRIBUTE(Dp, Size540);
    FW_STATIC_ATTRIBUTE(Dp, Size560);
    FW_STATIC_ATTRIBUTE(Dp, Size580);
    FW_STATIC_ATTRIBUTE(Dp, Size600);
    FW_STATIC_ATTRIBUTE(Dp, Size620);

    // Size values for dimensions which scale with the spacing of UI.
    FW_STATIC_ATTRIBUTE(Dp, Space0);
    FW_STATIC_ATTRIBUTE(Dp, Space10);
    FW_STATIC_ATTRIBUTE(Dp, Space20);
    FW_STATIC_ATTRIBUTE(Dp, Space30);
    FW_STATIC_ATTRIBUTE(Dp, Space40);
    FW_STATIC_ATTRIBUTE(Dp, Space50);
    FW_STATIC_ATTRIBUTE(Dp, Space60);
    FW_STATIC_ATTRIBUTE(Dp, Space70);
    FW_STATIC_ATTRIBUTE(Dp, Space80);
    FW_STATIC_ATTRIBUTE(Dp, Space90);
    FW_STATIC_ATTRIBUTE(Dp, Space100);
    FW_STATIC_ATTRIBUTE(Dp, Space110);
    FW_STATIC_ATTRIBUTE(Dp, Space120);
    FW_STATIC_ATTRIBUTE(Dp, Space130);
    FW_STATIC_ATTRIBUTE(Dp, Space140);
    FW_STATIC_ATTRIBUTE(Dp, Space150);
    FW_STATIC_ATTRIBUTE(Dp, Space160);
    FW_STATIC_ATTRIBUTE(Dp, Space170);
    FW_STATIC_ATTRIBUTE(Dp, Space180);
    FW_STATIC_ATTRIBUTE(Dp, Space190);
    FW_STATIC_ATTRIBUTE(Dp, Space200);
    FW_STATIC_ATTRIBUTE(Dp, Space220);
    FW_STATIC_ATTRIBUTE(Dp, Space240);
    FW_STATIC_ATTRIBUTE(Dp, Space260);
    FW_STATIC_ATTRIBUTE(Dp, Space280);
    FW_STATIC_ATTRIBUTE(Dp, Space290);
    FW_STATIC_ATTRIBUTE(Dp, Space300);
    FW_STATIC_ATTRIBUTE(Dp, Space320);
    FW_STATIC_ATTRIBUTE(Dp, Space340);
    FW_STATIC_ATTRIBUTE(Dp, Space360);
    FW_STATIC_ATTRIBUTE(Dp, Space380);
    FW_STATIC_ATTRIBUTE(Dp, Space400);
    FW_STATIC_ATTRIBUTE(Dp, Space420);
    FW_STATIC_ATTRIBUTE(Dp, Space440);
    FW_STATIC_ATTRIBUTE(Dp, Space460);
    FW_STATIC_ATTRIBUTE(Dp, Space480);
    FW_STATIC_ATTRIBUTE(Dp, Space500);
    FW_STATIC_ATTRIBUTE(Dp, Space520);
    FW_STATIC_ATTRIBUTE(Dp, Space540);
    FW_STATIC_ATTRIBUTE(Dp, Space560);
    FW_STATIC_ATTRIBUTE(Dp, Space580);
    FW_STATIC_ATTRIBUTE(Dp, Space600);
    FW_STATIC_ATTRIBUTE(Dp, Space620);

    // Space values mapped to EdgeInsets .
    FW_STATIC_ATTRIBUTE(EdgeInsets, Padding0);
    FW_STATIC_ATTRIBUTE(EdgeInsets, Padding40);
    FW_STATIC_ATTRIBUTE(EdgeInsets, Padding80);
    FW_STATIC_ATTRIBUTE(EdgeInsets, Padding120);
    FW_STATIC_ATTRIBUTE(EdgeInsets, Padding160);
    FW_STATIC_ATTRIBUTE(EdgeInsets, Padding200);
    FW_STATIC_ATTRIBUTE(EdgeInsets, Padding240);
    FW_STATIC_ATTRIBUTE(EdgeInsets, Padding280);
    FW_STATIC_ATTRIBUTE(EdgeInsets, Padding320);

    // Space values mapped to CornerRadius.
    FW_STATIC_ATTRIBUTE(CornerRadius, CornerRadius0);
    FW_STATIC_ATTRIBUTE(CornerRadius, CornerRadius40);
    FW_STATIC_ATTRIBUTE(CornerRadius, CornerRadius80);
    FW_STATIC_ATTRIBUTE(CornerRadius, CornerRadius120);
    FW_STATIC_ATTRIBUTE(CornerRadius, CornerRadius160);
    FW_STATIC_ATTRIBUTE(CornerRadius, CornerRadius200);
    FW_STATIC_ATTRIBUTE(CornerRadius, CornerRadius240);
    FW_STATIC_ATTRIBUTE(CornerRadius, CornerRadius280);
    FW_STATIC_ATTRIBUTE(CornerRadius, CornerRadius320);
    FW_STATIC_ATTRIBUTE(CornerRadius, CornerRadiusLargest);

    // Font size values.
    FW_STATIC_ATTRIBUTE(Dp, FontSize70);
    FW_STATIC_ATTRIBUTE(Dp, FontSize80);
    FW_STATIC_ATTRIBUTE(Dp, FontSize100);
    FW_STATIC_ATTRIBUTE(Dp, FontSize200);
    FW_STATIC_ATTRIBUTE(Dp, FontSize300);
    FW_STATIC_ATTRIBUTE(Dp, FontSize400);
    FW_STATIC_ATTRIBUTE(Dp, FontSize500);
    FW_STATIC_ATTRIBUTE(Dp, FontSize600);
    FW_STATIC_ATTRIBUTE(Dp, FontSize700);
    FW_STATIC_ATTRIBUTE(Dp, FontSize800);
    FW_STATIC_ATTRIBUTE(Dp, FontSize900);
    FW_STATIC_ATTRIBUTE(Dp, FontSize1000);
    FW_STATIC_ATTRIBUTE(Dp, FontSize1100);
    FW_STATIC_ATTRIBUTE(Dp, FontSize1200);
    FW_STATIC_ATTRIBUTE(Dp, FontSize1300);
    FW_STATIC_ATTRIBUTE(Dp, FontSize1400);
};
}
}
