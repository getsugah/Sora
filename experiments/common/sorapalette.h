#pragma once
// Palette Qt Widgets de Sora (Fusion), partagée par Kotoba et Fude : mêmes rôles que les palettes
// qt6ct des applications tierces, tirés de ui/tokens/sora.json (soratokens.h, généré).
#include "soratokens.h"
#include <QApplication>
#include <QStyleFactory>

inline void applySoraPalette(QApplication &app, bool dark) {
    app.setStyle(QStyleFactory::create("Fusion"));
    app.setPalette(SoraTokens::qtPalette(dark));
}
