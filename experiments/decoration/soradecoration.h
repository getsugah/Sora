// Décorations de fenêtres Sora pour KWin (KDecoration3).
// Mêmes repères que Sora UI (ui/Sora/UI/Theme.qml) : graphite, boutons ronds
// à droite (réduire, agrandir, fermer), coins supérieurs arrondis, ombre douce.
#pragma once
#include <KDecoration3/Decoration>
#include <KDecoration3/DecorationButton>
#include <KDecoration3/DecorationButtonGroup>
#include <QColor>
#include <QTimer>
#include <QVariantList>

namespace Sora {

// Jetons repris de Theme.qml (thème sombre par défaut de Sora).
struct Palette {
    QColor bar, barInactive, text, textInactive, glyph, hover, press, danger, edge;
    static Palette dark();
    static Palette light();
};

class Decoration : public KDecoration3::Decoration {
    Q_OBJECT
public:
    explicit Decoration(QObject *parent = nullptr, const QVariantList &args = {});
    bool init() override;
    void paint(QPainter *painter, const QRectF &repaintArea) override;
    const Palette &palette() const { return colors; }
    static constexpr qreal titleHeight = 40;
    static constexpr qreal radius = 10;

private:
    void layout();
    void updateShadow();
    bool flat() const;  // agrandie : pas d'arrondi ni de bord
    Palette colors;
    KDecoration3::DecorationButtonGroup *buttons = nullptr;
};

class Button : public KDecoration3::DecorationButton {
    Q_OBJECT
public:
    Button(KDecoration3::DecorationButtonType type, Decoration *decoration, QObject *parent);
    void paint(QPainter *painter, const QRectF &repaintArea) override;
    static constexpr qreal size = 22;

private:
    // Agrandir : pointeur posé un instant, le shell propose les dispositions (org.sora.Snap).
    void tellShell(const char *method);
    QTimer *hold = nullptr;
    bool offered = false;
};

}
