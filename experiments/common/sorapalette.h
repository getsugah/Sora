#pragma once
// Style et palette Qt Widgets de Sora, partagés par Kotoba et Fude : style « Sora » (Fusion redessiné,
// ui/qtstyle) et palette tirée de ui/tokens/sora.json (soratokens.h, généré), comme les applications
// tierces via qt6ct.
#include "soratokens.h"
#include "sorastyle.h"
#include <QApplication>

inline void applySoraPalette(QApplication &app, bool dark) {
    if (!qobject_cast<SoraStyle *>(app.style())) app.setStyle(new SoraStyle);
    app.setPalette(SoraTokens::qtPalette(dark));
}

// Couleur d'un jeton pour une feuille de style Qt : « rgba(r,g,b,a) ».
inline QString soraCss(QRgb c) {
    return QStringLiteral("rgba(%1,%2,%3,%4)").arg(qRed(c)).arg(qGreen(c)).arg(qBlue(c)).arg(qAlpha(c));
}
