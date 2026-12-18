#include "../common/soratheme.h"
#include "soradecoration.h"
#include "../common/soratokens.h"
#include <KDecoration3/DecoratedWindow>
#include <KDecoration3/DecorationSettings>
#include <KDecoration3/DecorationShadow>
#include <KPluginFactory>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QPainter>
#include <QPainterPath>
#include <QSettings>
#include <QStandardPaths>

K_PLUGIN_FACTORY_WITH_JSON(SoraDecorationFactory, "sora.json", registerPlugin<Sora::Decoration>();)

namespace Sora {

// Couleurs : ui/tokens/sora.json, section « decoration » (soratokens.h, généré).
static Palette fromTokens(const SoraTokens::Decoration &d) {
    auto c = [](QRgb v) { return QColor::fromRgba(v); };
    return {c(d.bar), c(d.barInactive), c(d.text), c(d.textInactive), c(d.glyph), c(d.hover), c(d.press), c(d.danger), c(d.edge)};
}
Palette Palette::dark() { return fromTokens(SoraTokens::decorationDark); }
Palette Palette::light() { return fromTokens(SoraTokens::decorationLight); }

// Thème partagé de Sora (~/.config/sora/theme.conf), surveillé une fois pour
// toutes les fenêtres décorées par ce module dans KWin.
static SoraTheme &sharedTheme() {
    static SoraTheme theme;
    return theme;
}
static Palette chosenPalette() {
    return sharedTheme().dark() ? Palette::dark() : Palette::light();
}

Decoration::Decoration(QObject *parent, const QVariantList &args)
    : KDecoration3::Decoration(parent, args), colors(chosenPalette()) {}

bool Decoration::flat() const {
    return window()->isMaximized();
}

bool Decoration::init() {
    auto *w = window();
    // Pas de bordure visible sur les côtés ; zone de redimensionnement invisible.
    setBorders(QMarginsF(0, titleHeight, 0, 0));
    setResizeOnlyBorders(QMarginsF(6, 6, 6, 6));
    buttons = new KDecoration3::DecorationButtonGroup(
        KDecoration3::DecorationButtonGroup::Position::Right, this,
        // Aucun bouton issu des réglages Plasma : Sora fixe les siens ci-dessous.
        [](KDecoration3::DecorationButtonType, KDecoration3::Decoration *, QObject *)
            -> KDecoration3::DecorationButton * { return nullptr; });
    // Ordre fixe de Sora, indépendant des réglages Plasma : réduire, agrandir, fermer.
    using T = KDecoration3::DecorationButtonType;
    for (auto type : {T::Minimize, T::Maximize, T::Close})
        buttons->addButton(new Button(type, this, buttons));
    buttons->setSpacing(6);
    auto relayout = [this] { layout(); update(); };
    connect(w, &KDecoration3::DecoratedWindow::widthChanged, this, relayout);
    connect(w, &KDecoration3::DecoratedWindow::maximizedChanged, this, [this] { layout(); updateShadow(); update(); });
    connect(w, &KDecoration3::DecoratedWindow::activeChanged, this, [this] { update(); });
    connect(w, &KDecoration3::DecoratedWindow::captionChanged, this, [this] { update(); });
    layout();
    updateShadow();
    connect(&sharedTheme(), &SoraTheme::darkChanged, this, [this] {
        colors = chosenPalette();
        updateShadow();
        update();
        for (auto *button : buttons->buttons()) button->update();
    });
    return true;
}

void Decoration::layout() {
    const qreal width = window()->width();
    setTitleBar(QRectF(0, 0, width, titleHeight));
    buttons->setPos(QPointF(width - buttons->geometry().width() - 8, (titleHeight - Button::size) / 2));
}

void Decoration::updateShadow() {
    // Ombre douce en couches (même principe que Sora UI Shadow), générée une fois.
    const int pad = 28, inner = 2 * int(radius) + 8, side = 2 * pad + inner;
    QImage image(side, side, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    QPainter p(&image);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(Qt::NoPen);
    const QRectF core(pad, pad + 4, inner, inner);
    const int layers = 14;
    for (int i = layers; i > 0; --i) {
        const qreal grow = pad * i / qreal(layers);
        QColor c = colors.edge;
        c.setAlphaF(colors.edge.alphaF() * 0.16 * (1.0 - i / qreal(layers + 1)));
        p.setBrush(c);
        p.drawRoundedRect(core.adjusted(-grow, -grow, grow, grow), radius + grow, radius + grow);
    }
    p.end();
    auto shadow = std::make_shared<KDecoration3::DecorationShadow>();
    shadow->setShadow(image);
    shadow->setPadding(QMarginsF(pad, pad, pad, pad));
    shadow->setInnerShadowRect(QRectF(pad + radius, pad + radius, inner - 2 * radius, inner - 2 * radius));
    setShadow(shadow);
}

void Decoration::paint(QPainter *painter, const QRectF &repaintArea) {
    Q_UNUSED(repaintArea)
    auto *w = window();
    const bool active = w->isActive();
    const QRectF bar(0, 0, w->width(), titleHeight);
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setPen(Qt::NoPen);
    painter->setBrush(active ? colors.bar : colors.barInactive);
    if (flat()) painter->drawRect(bar);
    else {
        // Coins supérieurs arrondis, bas droit (le contenu de l'application suit).
        QPainterPath rounded, lower;
        rounded.addRoundedRect(bar, radius, radius);
        lower.addRect(QRectF(0, radius, bar.width(), bar.height() - radius));
        painter->drawPath(rounded.united(lower));
    }
    // Titre centré, tronqué pour ne jamais passer sous les boutons.
    QFont font = settings()->font();
    font.setFamily("Inter");
    font.setPixelSize(13);
    font.setWeight(QFont::DemiBold);
    painter->setFont(font);
    painter->setPen(active ? colors.text : colors.textInactive);
    const qreal reserve = buttons->geometry().width() + 24;
    const QRectF text(reserve, 0, bar.width() - 2 * reserve, titleHeight);
    painter->drawText(text, Qt::AlignCenter,
                      painter->fontMetrics().elidedText(w->caption(), Qt::ElideRight, int(text.width())));
    painter->restore();
    buttons->paint(painter, repaintArea);
}

Button::Button(KDecoration3::DecorationButtonType type, Decoration *decoration, QObject *parent)
    : KDecoration3::DecorationButton(type, decoration, parent) {
    setGeometry(QRectF(0, 0, size, size));
    auto *w = decoration->window();
    using T = KDecoration3::DecorationButtonType;
    if (type == T::Maximize) {
        setCheckable(true);
        setChecked(w->isMaximized());
        connect(w, &KDecoration3::DecoratedWindow::maximizedChanged, this, &Button::setChecked);
        setVisible(w->isMaximizeable());
        hold = new QTimer(this);
        hold->setSingleShot(true);
        hold->setInterval(450);
        connect(hold, &QTimer::timeout, this, [this] { offered = true; tellShell("offer"); });
        auto leave = [this] {
            hold->stop();
            if (offered) tellShell("withdraw");
            offered = false;
        };
        connect(this, &DecorationButton::hoveredChanged, this, [this, leave](bool hovered) {
            if (hovered && isVisible() && !isPressed()) hold->start();
            else leave();
        });
        connect(this, &DecorationButton::pressedChanged, this, [leave](bool pressed) { if (pressed) leave(); });
    } else if (type == T::Minimize) setVisible(w->isMinimizeable());
    else if (type == T::Close) setVisible(w->isCloseable());
    connect(this, &DecorationButton::hoveredChanged, this, [this] { update(); });
    connect(this, &DecorationButton::pressedChanged, this, [this] { update(); });
}

// Sans session Sora (pas de service org.sora.Probe), l'appel se perd sans effet.
void Button::tellShell(const char *method) {
    QDBusConnection::sessionBus().send(
        QDBusMessage::createMethodCall("org.sora.Probe", "/Snap", "org.sora.Snap", QString::fromLatin1(method)));
}

void Button::paint(QPainter *painter, const QRectF &repaintArea) {
    Q_UNUSED(repaintArea)
    if (!isVisible()) return;
    auto *d = static_cast<Decoration *>(decoration());
    const auto &c = d->palette();
    const bool close = type() == KDecoration3::DecorationButtonType::Close;
    const QRectF r = geometry();
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);
    // Pastille discrète au repos, pleine au survol (rouge pour fermer).
    QColor fill = isPressed() ? c.press : isHovered() ? c.hover : QColor(c.hover.red(), c.hover.green(), c.hover.blue(), c.hover.alpha() / 2);
    if (close && (isHovered() || isPressed())) fill = isPressed() ? c.danger.darker(115) : c.danger;
    painter->setPen(Qt::NoPen);
    painter->setBrush(fill);
    painter->drawEllipse(r);
    QColor ink = close && (isHovered() || isPressed()) ? QColor(Qt::white) : c.glyph;
    if (!d->window()->isActive() && !isHovered()) ink.setAlphaF(0.55);
    QPen pen(ink, 1.3);
    pen.setCapStyle(Qt::RoundCap);
    painter->setPen(pen);
    painter->setBrush(Qt::NoBrush);
    const QPointF m = r.center();
    const qreal s = 3.3;
    using T = KDecoration3::DecorationButtonType;
    switch (type()) {
    case T::Minimize:
        painter->drawLine(QPointF(m.x() - s, m.y()), QPointF(m.x() + s, m.y()));
        break;
    case T::Maximize:
        if (isChecked()) {  // restaurer : deux carrés décalés
            painter->drawRect(QRectF(m.x() - s, m.y() - s + 1.6, 2 * s - 1.6, 2 * s - 1.6));
            painter->drawLine(QPointF(m.x() - s + 1.6, m.y() - s), QPointF(m.x() + s, m.y() - s));
            painter->drawLine(QPointF(m.x() + s, m.y() - s), QPointF(m.x() + s, m.y() + s - 1.6));
        } else painter->drawRoundedRect(QRectF(m.x() - s, m.y() - s, 2 * s, 2 * s), 1.2, 1.2);
        break;
    case T::Close:
        painter->drawLine(QPointF(m.x() - s, m.y() - s), QPointF(m.x() + s, m.y() + s));
        painter->drawLine(QPointF(m.x() + s, m.y() - s), QPointF(m.x() - s, m.y() + s));
        break;
    default:
        break;
    }
    painter->restore();
}

}

#include "soradecoration.moc"
