#pragma once
// Généré par ui/tokens/generate.py depuis ui/tokens/sora.json : ne pas modifier à la main.
#include <QColor>
#include <QPalette>

namespace SoraTokens {

struct Colors {
    QRgb window;
    QRgb sidebar;
    QRgb card;
    QRgb cardHover;
    QRgb field;
    QRgb view;
    QRgb menu;
    QRgb menuBorder;
    QRgb tooltip;
    QRgb tooltipText;
    QRgb shadow;
    QRgb scrim;
    QRgb raised;
    QRgb track;
    QRgb knob;
    QRgb control;
    QRgb hover;
    QRgb island;
    QRgb dock;
    QRgb titlebar;
    QRgb header;
    QRgb line;
    QRgb border;
    QRgb sideEdge;
    QRgb islandLine;
    QRgb text;
    QRgb textSecondary;
    QRgb textDisabled;
    QRgb placeholder;
    QRgb accent;
    QRgb accentText;
    QRgb tintText;
    QRgb dangerText;
    QRgb accentAlternate;
    QRgb selection;
    QRgb selectionText;
    QRgb link;
    QRgb visited;
    QRgb danger;
    QRgb dangerSoft;
    QRgb warning;
    QRgb success;
    QRgb warm;
    QRgb glyph;
    QRgb bevelLight;
    QRgb bevelMidlight;
    QRgb bevelMid;
    QRgb bevelDark;
    QRgb bevelShadow;
    QRgb alternateBase;
};
inline constexpr Colors dark{0xff2a2f37, 0xff1a1e25, 0xff323843, 0xff3b414c, 0xff1f232a, 0xff1f232a, 0xff363c47, 0x1affffff, 0xff101318, 0xffffffff, 0xff000000, 0x80000000, 0xff454c58, 0xff3c434d, 0xffffffff, 0x14ffffff, 0x24ffffff, 0xc41b1f26, 0xb01b1f26, 0xff23272e, 0xff1f232a, 0x14ffffff, 0x2effffff, 0x66000000, 0x24ffffff, 0xffe7eaef, 0xff8e98a6, 0xff6b7480, 0xff8b94a1, 0xff609bc5, 0xff13202b, 0xffffffff, 0xffffffff, 0xff4f86ad, 0x4d609bc5, 0xffffffff, 0xff8bbbe0, 0xffc49bd9, 0xffe06c6c, 0x33e06c6c, 0xffe6aa50, 0xff6ebe8c, 0xffffcdaf, 0xffc3cad4, 0xff3d434e, 0xff383e49, 0xff2c313a, 0xff16191e, 0xff000000, 0xff252a32};
inline constexpr Colors light{0xffffffff, 0xffe3e8f1, 0xfff5f7fb, 0xffebeff5, 0xfff5f7fb, 0xffffffff, 0xffffffff, 0x1f000000, 0xff202a38, 0xffffffff, 0xff1b2a40, 0x40000000, 0xffffffff, 0xffd3d8e1, 0xffffffff, 0x0f000000, 0x14000000, 0xd2f5f6fa, 0xbff5f6fa, 0xfff3f5f9, 0xffe3e8f1, 0x14000000, 0x1f000000, 0x24000000, 0x80ffffff, 0xff202a38, 0xff687789, 0xff9aa5b3, 0xff8792a2, 0xff609bc5, 0xff13202b, 0xffffffff, 0xffffffff, 0xff4f86ad, 0x40609bc5, 0xff1d4f75, 0xff3a74a3, 0xff8a55a8, 0xffe06c6c, 0x33e06c6c, 0xffe6aa50, 0xff6ebe8c, 0xffc4683f, 0xff4a5566, 0xffffffff, 0xffeef1f6, 0xffd5dbe4, 0xffb9c1cd, 0xff7a8494, 0xfff0f3f8};
inline const Colors &colors(bool isDark) { return isDark ? dark : light; }

// Barre de titre (module KWin).
struct Decoration { QRgb bar, barInactive, text, textInactive, glyph, hover, press, danger, edge; };
inline constexpr Decoration decorationDark{0xff2a2f37, 0xff23272e, 0xffe7eaef, 0xff8b94a1, 0xffc3cad4, 0x1affffff, 0x2effffff, 0xffe06c6c, 0x6e000000};
inline constexpr Decoration decorationLight{0xffffffff, 0xfff3f5f9, 0xff202a38, 0xff8792a2, 0xff4a5566, 0x12000000, 0x22000000, 0xffe06c6c, 0x28000000};

inline constexpr int radiusWindow = 12;
inline constexpr int radiusCard = 10;
inline constexpr int radiusControl = 7;
inline constexpr int sizeSpacing = 8;
inline constexpr int sizeHeaderHeight = 52;
inline constexpr int sizeRowHeight = 44;
inline constexpr int sizeSidebarItemHeight = 28;
inline constexpr int sizeTitleBar = 32;
inline constexpr const char *fontFamily = "Inter";
inline constexpr const char *fontMono = "JetBrains Mono";
inline constexpr int fontSmall = 12;
inline constexpr int fontBody = 13;
inline constexpr int fontTitle = 15;
inline constexpr int fontPage = 19;
inline constexpr int motionFast = 120;
inline constexpr int motionNormal = 200;

// Palette Qt Widgets (mêmes rôles que les palettes qt6ct de Sora).
inline QPalette qtPalette(bool isDark) {
    QPalette p;
    if (isDark) {
        p.setColor(QPalette::WindowText, QColor::fromRgba(0xffe7eaef));
        p.setColor(QPalette::Disabled, QPalette::WindowText, QColor::fromRgba(0xff6b7480));
        p.setColor(QPalette::Button, QColor::fromRgba(0xff363c47));
        p.setColor(QPalette::Light, QColor::fromRgba(0xff3d434e));
        p.setColor(QPalette::Midlight, QColor::fromRgba(0xff383e49));
        p.setColor(QPalette::Dark, QColor::fromRgba(0xff16191e));
        p.setColor(QPalette::Mid, QColor::fromRgba(0xff2c313a));
        p.setColor(QPalette::Text, QColor::fromRgba(0xffe7eaef));
        p.setColor(QPalette::Disabled, QPalette::Text, QColor::fromRgba(0xff6b7480));
        p.setColor(QPalette::BrightText, QColor::fromRgba(0xffffffff));
        p.setColor(QPalette::ButtonText, QColor::fromRgba(0xffe7eaef));
        p.setColor(QPalette::Disabled, QPalette::ButtonText, QColor::fromRgba(0xff6b7480));
        p.setColor(QPalette::Base, QColor::fromRgba(0xff1f232a));
        p.setColor(QPalette::Window, QColor::fromRgba(0xff2a2f37));
        p.setColor(QPalette::Shadow, QColor::fromRgba(0xff000000));
        p.setColor(QPalette::Highlight, QColor::fromRgba(0xff609bc5));
        p.setColor(QPalette::HighlightedText, QColor::fromRgba(0xff13202b));
        p.setColor(QPalette::Link, QColor::fromRgba(0xff8bbbe0));
        p.setColor(QPalette::LinkVisited, QColor::fromRgba(0xffc49bd9));
        p.setColor(QPalette::AlternateBase, QColor::fromRgba(0xff252a32));
        p.setColor(QPalette::ToolTipBase, QColor::fromRgba(0xff363c47));
        p.setColor(QPalette::ToolTipText, QColor::fromRgba(0xffe7eaef));
        p.setColor(QPalette::PlaceholderText, QColor::fromRgba(0xff8b94a1));
    }
    if (!isDark) {
        p.setColor(QPalette::WindowText, QColor::fromRgba(0xff202a38));
        p.setColor(QPalette::Disabled, QPalette::WindowText, QColor::fromRgba(0xffa3acb9));
        p.setColor(QPalette::Button, QColor::fromRgba(0xfff5f7fb));
        p.setColor(QPalette::Light, QColor::fromRgba(0xffffffff));
        p.setColor(QPalette::Midlight, QColor::fromRgba(0xffeef1f6));
        p.setColor(QPalette::Dark, QColor::fromRgba(0xffb9c1cd));
        p.setColor(QPalette::Mid, QColor::fromRgba(0xffd5dbe4));
        p.setColor(QPalette::Text, QColor::fromRgba(0xff202a38));
        p.setColor(QPalette::Disabled, QPalette::Text, QColor::fromRgba(0xffa3acb9));
        p.setColor(QPalette::BrightText, QColor::fromRgba(0xffffffff));
        p.setColor(QPalette::ButtonText, QColor::fromRgba(0xff202a38));
        p.setColor(QPalette::Disabled, QPalette::ButtonText, QColor::fromRgba(0xffa3acb9));
        p.setColor(QPalette::Base, QColor::fromRgba(0xffffffff));
        p.setColor(QPalette::Window, QColor::fromRgba(0xfff5f7fb));
        p.setColor(QPalette::Shadow, QColor::fromRgba(0xff7a8494));
        p.setColor(QPalette::Highlight, QColor::fromRgba(0xff609bc5));
        p.setColor(QPalette::HighlightedText, QColor::fromRgba(0xff13202b));
        p.setColor(QPalette::Link, QColor::fromRgba(0xff3a74a3));
        p.setColor(QPalette::LinkVisited, QColor::fromRgba(0xff8a55a8));
        p.setColor(QPalette::AlternateBase, QColor::fromRgba(0xfff0f3f8));
        p.setColor(QPalette::ToolTipBase, QColor::fromRgba(0xffffffff));
        p.setColor(QPalette::ToolTipText, QColor::fromRgba(0xff202a38));
        p.setColor(QPalette::PlaceholderText, QColor::fromRgba(0xff8792a2));
    }
    return p;
}

} // namespace SoraTokens
