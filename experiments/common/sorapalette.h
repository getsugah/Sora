#pragma once
// Palette Qt Widgets de Sora (Fusion), partagée par Kotoba et Fude.
#include <QApplication>
#include <QPalette>
#include <QStyleFactory>

inline void applySoraPalette(QApplication &app, bool dark) {
    app.setStyle(QStyleFactory::create("Fusion"));
    QPalette p;
    const QColor window(dark ? "#2a2f37" : "#ffffff"), base(dark ? "#1f232a" : "#fbfcfe"),
        text(dark ? "#e7eaef" : "#202a38"), button(dark ? "#323843" : "#f5f7fb"), accent("#609bc5");
    p.setColor(QPalette::Window, window);
    p.setColor(QPalette::WindowText, text);
    p.setColor(QPalette::Base, base);
    p.setColor(QPalette::AlternateBase, button);
    p.setColor(QPalette::Text, text);
    p.setColor(QPalette::Button, button);
    p.setColor(QPalette::ButtonText, text);
    p.setColor(QPalette::Highlight, accent);
    p.setColor(QPalette::HighlightedText, QColor("#ffffff"));
    p.setColor(QPalette::ToolTipBase, button);
    p.setColor(QPalette::ToolTipText, text);
    p.setColor(QPalette::PlaceholderText, QColor(dark ? "#8b94a1" : "#8792a2"));
    p.setColor(QPalette::Disabled, QPalette::Text, QColor(dark ? "#6b7380" : "#a0a8b4"));
    p.setColor(QPalette::Disabled, QPalette::ButtonText, QColor(dark ? "#6b7380" : "#a0a8b4"));
    p.setColor(QPalette::Disabled, QPalette::WindowText, QColor(dark ? "#6b7380" : "#a0a8b4"));
    app.setPalette(p);
}
