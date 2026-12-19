#include "sorastyle.h"
#include "../../experiments/common/soratokens.h"

#include <QAbstractItemView>
#include <QAbstractScrollArea>
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QLineEdit>
#include <QMenu>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QRadioButton>
#include <QScrollBar>
#include <QSlider>
#include <QSpinBox>
#include <QStyleFactory>
#include <QStyleOption>
#include <QTabBar>
#include <QToolButton>

namespace {
// Couleurs dérivées de la palette : le style suit qt6ct (Sora clair/sombre) ou la palette d'une application.
bool darkPalette(const QPalette &p) { return p.color(QPalette::Window).lightness() < 128; }
QColor withAlpha(QColor c, int a) { c.setAlpha(a); return c; }
QColor ink(const QPalette &p) { return p.color(QPalette::WindowText); }
QColor accent(const QPalette &p) { return p.color(QPalette::Active, QPalette::Highlight); }
// Fond d'un contrôle (bouton, onglet choisi) : voile du texte sur le fond, comme les jetons control/hover.
QColor controlFill(const QPalette &p, bool hover, bool down) {
    const bool dark = darkPalette(p);
    const int a = down ? (dark ? 56 : 40) : hover ? (dark ? 36 : 24) : (dark ? 20 : 15);
    return withAlpha(ink(p), a);
}
QColor lineColor(const QPalette &p) { return withAlpha(ink(p), darkPalette(p) ? 46 : 31); }
QColor strongLine(const QPalette &p) { return withAlpha(ink(p), darkPalette(p) ? 90 : 70); }
QColor selectionFill(const QPalette &p) { return withAlpha(accent(p), darkPalette(p) ? 77 : 64); }
QColor menuFill(const QPalette &p) { return darkPalette(p) ? p.color(QPalette::Button) : p.color(QPalette::Base); }
QColor secondaryText(const QPalette &p) {
    const QColor t = ink(p), w = p.color(QPalette::Window);
    return QColor::fromRgbF(t.redF() * 0.62 + w.redF() * 0.38, t.greenF() * 0.62 + w.greenF() * 0.38, t.blueF() * 0.62 + w.blueF() * 0.38);
}

void roundRect(QPainter *p, const QRectF &r, qreal radius, const QBrush &fill, const QPen &pen = Qt::NoPen) {
    p->save();
    p->setRenderHint(QPainter::Antialiasing);
    p->setPen(pen);
    p->setBrush(fill);
    p->drawRoundedRect(r, radius, radius);
    p->restore();
}
// Contour net d'1 px : rectangle décalé d'un demi-pixel.
QRectF inner(const QRect &r, qreal w = 1) { return QRectF(r).adjusted(w / 2, w / 2, -w / 2, -w / 2); }

void chevron(QPainter *p, const QRectF &r, Qt::ArrowType dir, const QColor &c, qreal size = 4) {
    p->save();
    p->setRenderHint(QPainter::Antialiasing);
    p->setPen(QPen(c, 1.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p->setBrush(Qt::NoBrush);
    const QPointF m = r.center();
    const qreal s = size, h = size / 2;
    QPolygonF poly;
    switch (dir) {
    case Qt::DownArrow: poly << QPointF(m.x() - s, m.y() - h) << QPointF(m.x(), m.y() + h) << QPointF(m.x() + s, m.y() - h); break;
    case Qt::UpArrow: poly << QPointF(m.x() - s, m.y() + h) << QPointF(m.x(), m.y() - h) << QPointF(m.x() + s, m.y() + h); break;
    case Qt::LeftArrow: poly << QPointF(m.x() + h, m.y() - s) << QPointF(m.x() - h, m.y()) << QPointF(m.x() + h, m.y() + s); break;
    default: poly << QPointF(m.x() - h, m.y() - s) << QPointF(m.x() + h, m.y()) << QPointF(m.x() - h, m.y() + s); break;
    }
    p->drawPolyline(poly);
    p->restore();
}

void checkMark(QPainter *p, const QRectF &r, const QColor &c) {
    p->save();
    p->setRenderHint(QPainter::Antialiasing);
    p->setPen(QPen(c, 2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    const qreal w = r.width(), h = r.height();
    QPolygonF poly{QPointF(r.x() + w * 0.24, r.y() + h * 0.52), QPointF(r.x() + w * 0.43, r.y() + h * 0.70),
                   QPointF(r.x() + w * 0.76, r.y() + h * 0.32)};
    p->drawPolyline(poly);
    p->restore();
}

bool fieldFocus(const QStyleOption *o) { return (o->state & QStyle::State_HasFocus) && (o->state & QStyle::State_Enabled); }

// Champ de saisie : fond Base, contour fin, contour d'accent au focus.
void field(QPainter *p, const QStyleOption *o, const QRect &rect) {
    const bool focus = fieldFocus(o);
    QColor fill = o->palette.color(QPalette::Base);
    if (!(o->state & QStyle::State_Enabled)) fill = withAlpha(fill, 140);
    roundRect(p, inner(rect, focus ? 1.5 : 1), SoraTokens::radiusControl, fill,
              QPen(focus ? accent(o->palette) : lineColor(o->palette), focus ? 1.5 : 1));
}
}  // namespace

SoraStyle::SoraStyle() : QProxyStyle(QStyleFactory::create(QStringLiteral("Fusion"))) {
    setObjectName(QStringLiteral("Sora"));
}

void SoraStyle::polish(QWidget *widget) {
    QProxyStyle::polish(widget);
    // Menus et bulles aux coins arrondis : fenêtres translucides (composées par KWin).
    if (qobject_cast<QMenu *>(widget) || widget->inherits("QTipLabel")) {
        if (!widget->testAttribute(Qt::WA_TranslucentBackground)) {
            widget->setAttribute(Qt::WA_TranslucentBackground);
            widget->setProperty("_sora_translucent", true);
        }
    }
    if (qobject_cast<QAbstractButton *>(widget) || qobject_cast<QComboBox *>(widget) || qobject_cast<QScrollBar *>(widget)
        || qobject_cast<QTabBar *>(widget) || qobject_cast<QSlider *>(widget) || qobject_cast<QLineEdit *>(widget)
        || qobject_cast<QAbstractSpinBox *>(widget))
        widget->setAttribute(Qt::WA_Hover);
}

void SoraStyle::unpolish(QWidget *widget) {
    if (widget->property("_sora_translucent").toBool()) {
        widget->setAttribute(Qt::WA_TranslucentBackground, false);
        widget->setProperty("_sora_translucent", QVariant());
    }
    QProxyStyle::unpolish(widget);
}

void SoraStyle::drawPrimitive(PrimitiveElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget) const {
    const QPalette &pal = option->palette;
    const bool enabled = option->state & State_Enabled;
    const bool hover = enabled && (option->state & State_MouseOver);
    const bool down = enabled && (option->state & (State_Sunken | State_On));
    switch (element) {
    case PE_PanelButtonCommand: {
        const auto *button = qstyleoption_cast<const QStyleOptionButton *>(option);
        const bool primary = button && (button->features & QStyleOptionButton::DefaultButton);
        const bool flat = button && (button->features & QStyleOptionButton::Flat);
        if (flat && !hover && !down) return;
        QColor fill = primary ? accent(pal) : controlFill(pal, hover, down);
        if (primary && down) fill = fill.darker(115);
        else if (primary && hover) fill = fill.lighter(108);
        if (!enabled) fill = controlFill(pal, false, false);
        roundRect(painter, QRectF(option->rect).adjusted(1, 1, -1, -1), SoraTokens::radiusControl, fill);
        return;
    }
    case PE_PanelButtonTool: {
        const bool raised = !(option->state & State_AutoRaise);
        if (!hover && !down && !raised) return;
        roundRect(painter, QRectF(option->rect).adjusted(1, 1, -1, -1), SoraTokens::radiusControl, controlFill(pal, hover, down));
        return;
    }
    case PE_FrameButtonTool:
    case PE_FrameDefaultButton:
    case PE_FrameButtonBevel:
        return;
    case PE_FrameFocusRect: {
        // Pas de cadre pointillé dans les vues : la sélection suffit. Ailleurs, contour d'accent arrondi.
        if (qobject_cast<const QAbstractItemView *>(widget)) return;
        if (const auto *fr = qstyleoption_cast<const QStyleOptionFocusRect *>(option); fr && widget && widget->inherits("QCheckBox")) {
            Q_UNUSED(fr)
        }
        roundRect(painter, inner(option->rect, 1.5), SoraTokens::radiusControl, Qt::NoBrush, QPen(accent(pal), 1.5));
        return;
    }
    case PE_IndicatorTabClose: {
        // Fermeture d'un onglet : croix fine, discrète au repos, rond au survol.
        const QRectF area(option->rect);
        const qreal side = qMin(area.width(), area.height());
        const QRectF disc(area.center() - QPointF(side / 2, side / 2), QSizeF(side, side));
        if (hover || down) roundRect(painter, disc, side / 2, controlFill(pal, hover, down));
        QColor cross = ink(pal);
        if (!hover && !down) cross.setAlphaF(cross.alphaF() * ((option->state & State_Selected) ? .75 : .5));
        const qreal arm = side * .19;
        const QPointF c = disc.center();
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);
        painter->setPen(QPen(cross, 1.4, Qt::SolidLine, Qt::RoundCap));
        painter->drawLine(c + QPointF(-arm, -arm), c + QPointF(arm, arm));
        painter->drawLine(c + QPointF(-arm, arm), c + QPointF(arm, -arm));
        painter->restore();
        return;
    }
    case PE_PanelLineEdit: {
        const auto *frame = qstyleoption_cast<const QStyleOptionFrame *>(option);
        if (frame && frame->lineWidth <= 0) return;   // champ intégré (liste déroulante, compteur) : dessiné par son parent
        field(painter, option, option->rect);
        return;
    }
    case PE_FrameLineEdit:
        return;
    case PE_IndicatorCheckBox: {
        const QRectF r = QRectF(option->rect).adjusted(0.5, 0.5, -0.5, -0.5);
        const bool on = option->state & (State_On | State_NoChange);
        if (on) {
            roundRect(painter, r, 4, enabled ? accent(pal) : controlFill(pal, false, true));
            const QColor mark = enabled ? pal.color(QPalette::HighlightedText) : pal.color(QPalette::Disabled, QPalette::WindowText);
            if (option->state & State_NoChange) {
                painter->save();
                painter->setRenderHint(QPainter::Antialiasing);
                painter->setPen(QPen(mark, 2, Qt::SolidLine, Qt::RoundCap));
                painter->drawLine(QPointF(r.x() + r.width() * 0.28, r.center().y()), QPointF(r.right() - r.width() * 0.28, r.center().y()));
                painter->restore();
            } else {
                checkMark(painter, r, mark);
            }
        } else {
            roundRect(painter, r, 4, pal.color(QPalette::Base), QPen(hover ? accent(pal) : strongLine(pal), 1));
        }
        return;
    }
    case PE_IndicatorRadioButton: {
        const QRectF r = QRectF(option->rect).adjusted(0.5, 0.5, -0.5, -0.5);
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);
        if (option->state & State_On) {
            painter->setPen(Qt::NoPen);
            painter->setBrush(enabled ? accent(pal) : controlFill(pal, false, true));
            painter->drawEllipse(r);
            painter->setBrush(enabled ? pal.color(QPalette::HighlightedText) : pal.color(QPalette::Disabled, QPalette::WindowText));
            const qreal d = r.width() * 0.36;
            painter->drawEllipse(QRectF(r.center().x() - d / 2, r.center().y() - d / 2, d, d));
        } else {
            painter->setPen(QPen(hover ? accent(pal) : strongLine(pal), 1));
            painter->setBrush(pal.color(QPalette::Base));
            painter->drawEllipse(r);
        }
        painter->restore();
        return;
    }
    case PE_PanelMenu:
    case PE_FrameMenu: {
        if (element == PE_FrameMenu) return;
        if (qobject_cast<const QMenu *>(widget) && widget->testAttribute(Qt::WA_TranslucentBackground)) {
            painter->setCompositionMode(QPainter::CompositionMode_Source);
            painter->fillRect(option->rect, Qt::transparent);
            painter->setCompositionMode(QPainter::CompositionMode_SourceOver);
            roundRect(painter, inner(option->rect), SoraTokens::radiusCard, menuFill(pal), QPen(lineColor(pal), 1));
        } else {
            painter->fillRect(option->rect, menuFill(pal));
        }
        return;
    }
    case PE_PanelTipLabel: {
        if (widget && widget->testAttribute(Qt::WA_TranslucentBackground)) {
            painter->setCompositionMode(QPainter::CompositionMode_Source);
            painter->fillRect(option->rect, Qt::transparent);
            painter->setCompositionMode(QPainter::CompositionMode_SourceOver);
            roundRect(painter, inner(option->rect), SoraTokens::radiusControl, pal.color(QPalette::ToolTipBase), QPen(lineColor(pal), 1));
        } else {
            painter->fillRect(option->rect, pal.color(QPalette::ToolTipBase));
        }
        return;
    }
    case PE_IndicatorArrowDown:
    case PE_IndicatorArrowUp:
    case PE_IndicatorArrowLeft:
    case PE_IndicatorArrowRight: {
        const Qt::ArrowType dir = element == PE_IndicatorArrowDown ? Qt::DownArrow : element == PE_IndicatorArrowUp ? Qt::UpArrow
                                : element == PE_IndicatorArrowLeft ? Qt::LeftArrow : Qt::RightArrow;
        chevron(painter, option->rect, dir, enabled ? ink(pal) : pal.color(QPalette::Disabled, QPalette::WindowText),
                qMin(4.0, option->rect.height() / 4.0));
        return;
    }
    case PE_PanelItemViewRow: {
        // Rangée (tableaux, arbres) : seulement l'alternance ; la sélection est dessinée par l'élément.
        const auto *item = qstyleoption_cast<const QStyleOptionViewItem *>(option);
        if (item && (item->features & QStyleOptionViewItem::Alternate)) painter->fillRect(option->rect, pal.color(QPalette::AlternateBase));
        return;
    }
    case PE_FrameTabBarBase:
        return;
    case PE_PanelItemViewItem: {
        const auto *item = qstyleoption_cast<const QStyleOptionViewItem *>(option);
        if (!item) break;
        QColor fill;
        if (item->state & State_Selected) fill = selectionFill(pal);
        else if (hover) fill = controlFill(pal, false, false);
        else if (item->backgroundBrush.style() != Qt::NoBrush) { painter->fillRect(option->rect, item->backgroundBrush); return; }
        else if (item->features & QStyleOptionViewItem::Alternate) { painter->fillRect(option->rect, pal.color(QPalette::AlternateBase)); return; }
        else return;
        // Listes et arbres : bandeau arrondi ; tableaux : cellule pleine (les cellules se touchent).
        const auto *view = qobject_cast<const QAbstractItemView *>(widget);
        const bool rounded = view && !view->inherits("QTableView") && item->viewItemPosition == QStyleOptionViewItem::OnlyOne;
        if (rounded) roundRect(painter, QRectF(option->rect).adjusted(1, 1, -1, -1), 6, fill);
        else painter->fillRect(option->rect, fill);
        return;
    }
    default:
        break;
    }
    QProxyStyle::drawPrimitive(element, option, painter, widget);
}

void SoraStyle::drawControl(ControlElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget) const {
    const QPalette &pal = option->palette;
    const bool enabled = option->state & State_Enabled;
    const bool hover = enabled && (option->state & State_MouseOver);
    switch (element) {
    case CE_PushButtonLabel: {
        // Bouton principal : texte de l'accent (jeton accentText).
        if (const auto *button = qstyleoption_cast<const QStyleOptionButton *>(option);
            button && (button->features & QStyleOptionButton::DefaultButton) && enabled) {
            QStyleOptionButton copy(*button);
            copy.palette.setColor(QPalette::ButtonText, pal.color(QPalette::HighlightedText));
            QProxyStyle::drawControl(element, &copy, painter, widget);
            return;
        }
        break;
    }
    case CE_ItemViewItem: {
        // Sélection translucide : le texte garde sa couleur normale.
        if (const auto *item = qstyleoption_cast<const QStyleOptionViewItem *>(option)) {
            QStyleOptionViewItem copy(*item);
            copy.palette.setColor(QPalette::HighlightedText, pal.color(QPalette::Text));
            QProxyStyle::drawControl(element, &copy, painter, widget);
            return;
        }
        break;
    }
    case CE_MenuItem: {
        const auto *mi = qstyleoption_cast<const QStyleOptionMenuItem *>(option);
        if (!mi) break;
        const QRect r = mi->rect;
        if (mi->menuItemType == QStyleOptionMenuItem::Separator) {
            painter->fillRect(QRect(r.x() + 8, r.center().y(), r.width() - 16, 1), lineColor(pal));
            return;
        }
        const bool selected = (mi->state & State_Selected) && enabled;
        if (selected) roundRect(painter, QRectF(r).adjusted(0, 1, 0, -1), 6, selectionFill(pal));
        const QColor text = enabled ? ink(pal) : pal.color(QPalette::Disabled, QPalette::WindowText);
        int x = r.x() + 10;
        if (mi->menuHasCheckableItems) {
            const QRectF box(x, r.center().y() - 8, 16, 16);
            if (mi->checked) {
                if (mi->checkType == QStyleOptionMenuItem::Exclusive) {
                    painter->save();
                    painter->setRenderHint(QPainter::Antialiasing);
                    painter->setPen(Qt::NoPen);
                    painter->setBrush(enabled ? accent(pal) : text);
                    painter->drawEllipse(QRectF(box.center().x() - 3.5, box.center().y() - 3.5, 7, 7));
                    painter->restore();
                } else {
                    checkMark(painter, box, enabled ? accent(pal) : text);
                }
            }
            x += 24;
        }
        if (mi->maxIconWidth > 0) {
            if (!mi->icon.isNull()) {
                const int s = pixelMetric(PM_SmallIconSize, option, widget);
                const QPixmap pm = mi->icon.pixmap(QSize(s, s), painter->device() ? painter->device()->devicePixelRatio() : 1.0,
                                                   enabled ? QIcon::Normal : QIcon::Disabled);
                painter->drawPixmap(x, r.center().y() - s / 2, pm);
            }
            x += mi->maxIconWidth + 8;
        }
        QString label = mi->text, shortcut;
        if (const int tab = label.indexOf('\t'); tab >= 0) { shortcut = label.mid(tab + 1); label = label.left(tab); }
        int flags = Qt::AlignVCenter | Qt::TextShowMnemonic | Qt::TextDontClip | Qt::TextSingleLine;
        if (!styleHint(SH_UnderlineShortcut, mi, widget)) flags |= Qt::TextHideMnemonic;
        const int right = r.right() - (mi->menuItemType == QStyleOptionMenuItem::SubMenu ? 26 : 12);
        painter->save();
        painter->setFont(mi->font);
        if (!shortcut.isEmpty()) {
            painter->setPen(enabled ? secondaryText(pal) : text);
            painter->drawText(QRect(x, r.y(), right - x, r.height()), (flags & ~Qt::AlignLeft) | Qt::AlignRight, shortcut);
        }
        painter->setPen(text);
        painter->drawText(QRect(x, r.y(), right - x, r.height()), flags | Qt::AlignLeft, label);
        painter->restore();
        if (mi->menuItemType == QStyleOptionMenuItem::SubMenu)
            chevron(painter, QRectF(r.right() - 22, r.y(), 12, r.height()), Qt::RightArrow, text, 3.5);
        return;
    }
    case CE_MenuBarItem: {
        const auto *mi = qstyleoption_cast<const QStyleOptionMenuItem *>(option);
        if (!mi) break;
        const bool active = enabled && (option->state & (State_Selected | State_Sunken));
        if (active) roundRect(painter, QRectF(option->rect).adjusted(1, 3, -1, -3), 6, controlFill(pal, true, option->state & State_Sunken));
        int flags = Qt::AlignCenter | Qt::TextShowMnemonic | Qt::TextDontClip | Qt::TextSingleLine;
        if (!styleHint(SH_UnderlineShortcut, mi, widget)) flags |= Qt::TextHideMnemonic;
        drawItemText(painter, option->rect, flags, pal, enabled, mi->text, QPalette::WindowText);
        return;
    }
    case CE_MenuBarEmptyArea:
        painter->fillRect(option->rect, pal.color(QPalette::Window));
        return;
    case CE_MenuEmptyArea:
        return;
    case CE_TabBarTabShape: {
        const auto *tab = qstyleoption_cast<const QStyleOptionTab *>(option);
        if (!tab || (tab->shape != QTabBar::RoundedNorth && tab->shape != QTabBar::RoundedSouth)) break;
        const bool selected = tab->state & State_Selected;
        if (!selected && !hover) return;
        roundRect(painter, QRectF(option->rect).adjusted(2, 4, -2, -4), 8, controlFill(pal, hover && !selected, selected));
        return;
    }
    case CE_TabBarTabLabel: {
        if (const auto *tab = qstyleoption_cast<const QStyleOptionTab *>(option); tab && !(tab->state & State_Selected)) {
            QStyleOptionTab copy(*tab);
            copy.palette.setColor(QPalette::WindowText, secondaryText(pal));
            QProxyStyle::drawControl(element, &copy, painter, widget);
            return;
        }
        break;
    }
    case CE_ProgressBarGroove:
        roundRect(painter, QRectF(option->rect).adjusted(0, option->rect.height() / 2.0 - 3, 0, -(option->rect.height() / 2.0 - 3)), 3,
                  controlFill(pal, false, true));
        return;
    case CE_ProgressBarContents: {
        const auto *bar = qstyleoption_cast<const QStyleOptionProgressBar *>(option);
        if (!bar || bar->maximum == bar->minimum) break;   // indéterminé : animation de Fusion
        const qreal f = qBound(0.0, qreal(bar->progress - bar->minimum) / (bar->maximum - bar->minimum), 1.0);
        const QRectF track = QRectF(option->rect).adjusted(0, option->rect.height() / 2.0 - 3, 0, -(option->rect.height() / 2.0 - 3));
        if (f > 0) roundRect(painter, QRectF(track.x(), track.y(), qMax(6.0, track.width() * f), track.height()), 3, accent(pal));
        return;
    }
    case CE_HeaderSection: {
        painter->fillRect(option->rect, pal.color(QPalette::Base));
        painter->fillRect(QRect(option->rect.left(), option->rect.bottom(), option->rect.width(), 1), lineColor(pal));
        painter->fillRect(QRect(option->rect.right(), option->rect.top() + 6, 1, option->rect.height() - 12), lineColor(pal));
        return;
    }
    case CE_ScrollBarSlider:
    case CE_ScrollBarAddLine:
    case CE_ScrollBarSubLine:
    case CE_ScrollBarAddPage:
    case CE_ScrollBarSubPage:
    case CE_ScrollBarFirst:
    case CE_ScrollBarLast:
        return;   // tout est dessiné dans CC_ScrollBar
    default:
        break;
    }
    QProxyStyle::drawControl(element, option, painter, widget);
}

void SoraStyle::drawComplexControl(ComplexControl control, const QStyleOptionComplex *option, QPainter *painter, const QWidget *widget) const {
    const QPalette &pal = option->palette;
    const bool enabled = option->state & State_Enabled;
    const bool hover = enabled && (option->state & State_MouseOver);
    switch (control) {
    case CC_ScrollBar: {
        const auto *bar = qstyleoption_cast<const QStyleOptionSlider *>(option);
        if (!bar) break;
        if (bar->maximum == bar->minimum) return;
        const bool horizontal = bar->orientation == Qt::Horizontal;
        const bool pressed = bar->activeSubControls & SC_ScrollBarSlider && (bar->state & State_Sunken);
        // Poignée fine, épaissie au survol, comme les barres de Sora.Controls.
        const qreal thickness = hover || pressed ? 8 : 5;
        QRectF handle = subControlRect(CC_ScrollBar, option, SC_ScrollBarSlider, widget);
        if (horizontal) handle = QRectF(handle.x() + 2, handle.bottom() - thickness - 1, handle.width() - 4, thickness);
        else handle = QRectF(handle.right() - thickness - 1, handle.y() + 2, thickness, handle.height() - 4);
        const QColor c = withAlpha(ink(pal), pressed ? 150 : hover ? 120 : 90);
        roundRect(painter, handle, thickness / 2, c);
        return;
    }
    case CC_Slider: {
        const auto *slider = qstyleoption_cast<const QStyleOptionSlider *>(option);
        if (!slider) break;
        const bool horizontal = slider->orientation == Qt::Horizontal;
        const QRect groove = subControlRect(CC_Slider, option, SC_SliderGroove, widget);
        const QRect handle = subControlRect(CC_Slider, option, SC_SliderHandle, widget);
        if (slider->subControls & SC_SliderTickmarks && slider->tickPosition != QSlider::NoTicks) {
            QStyleOptionSlider ticks(*slider);
            ticks.subControls = SC_SliderTickmarks;
            QProxyStyle::drawComplexControl(control, &ticks, painter, widget);
        }
        if (slider->subControls & SC_SliderGroove) {
            const QRectF track = horizontal ? QRectF(groove.x(), groove.center().y() - 2, groove.width(), 4)
                                            : QRectF(groove.center().x() - 2, groove.y(), 4, groove.height());
            roundRect(painter, track, 2, controlFill(pal, false, true));
            QRectF filled = track;
            if (horizontal) {
                if (slider->upsideDown) filled.setLeft(handle.center().x()); else filled.setRight(handle.center().x());
            } else {
                if (slider->upsideDown) filled.setBottom(handle.center().y()); else filled.setTop(handle.center().y());
            }
            roundRect(painter, filled, 2, enabled ? accent(pal) : strongLine(pal));
        }
        if (slider->subControls & SC_SliderHandle) {
            const qreal d = 16;
            const QRectF knob(handle.center().x() - d / 2 + 0.5, handle.center().y() - d / 2 + 0.5, d, d);
            painter->save();
            painter->setRenderHint(QPainter::Antialiasing);
            painter->setPen(QPen(slider->state & State_HasFocus ? accent(pal) : QColor(0, 0, 0, 60), 1));
            painter->setBrush(enabled ? QColor(Qt::white) : pal.color(QPalette::Disabled, QPalette::WindowText));
            painter->drawEllipse(knob.adjusted(hover ? -1 : 0, hover ? -1 : 0, hover ? 1 : 0, hover ? 1 : 0));
            painter->restore();
        }
        return;
    }
    case CC_ComboBox: {
        const auto *combo = qstyleoption_cast<const QStyleOptionComboBox *>(option);
        if (!combo) break;
        if (combo->editable) {
            field(painter, option, option->rect);
        } else if (combo->frame) {
            const bool down = enabled && (combo->state & State_On);
            roundRect(painter, QRectF(option->rect).adjusted(1, 1, -1, -1), SoraTokens::radiusControl, controlFill(pal, hover, down));
            if (fieldFocus(option))
                roundRect(painter, inner(option->rect, 1.5), SoraTokens::radiusControl, Qt::NoBrush, QPen(accent(pal), 1.5));
        }
        const QRect arrow = subControlRect(CC_ComboBox, option, SC_ComboBoxArrow, widget);
        chevron(painter, arrow, Qt::DownArrow, enabled ? secondaryText(pal) : pal.color(QPalette::Disabled, QPalette::WindowText), 3.5);
        return;
    }
    case CC_SpinBox: {
        const auto *spin = qstyleoption_cast<const QStyleOptionSpinBox *>(option);
        if (!spin) break;
        if (spin->frame) field(painter, option, option->rect);
        if (spin->buttonSymbols == QAbstractSpinBox::NoButtons) return;
        for (const auto &[sub, dir, step] : {std::tuple{SC_SpinBoxUp, Qt::UpArrow, QAbstractSpinBox::StepUpEnabled},
                                             std::tuple{SC_SpinBoxDown, Qt::DownArrow, QAbstractSpinBox::StepDownEnabled}}) {
            const QRect r = subControlRect(CC_SpinBox, option, sub, widget);
            const bool on = enabled && (spin->stepEnabled & step);
            if (on && (spin->activeSubControls & sub) && (spin->state & State_MouseOver))
                roundRect(painter, QRectF(r).adjusted(1, 1, -2, -1), 4, controlFill(pal, true, spin->state & State_Sunken));
            chevron(painter, r, dir, on ? secondaryText(pal) : pal.color(QPalette::Disabled, QPalette::WindowText), 3);
        }
        return;
    }
    default:
        break;
    }
    QProxyStyle::drawComplexControl(control, option, painter, widget);
}

QRect SoraStyle::subControlRect(ComplexControl control, const QStyleOptionComplex *option, SubControl sub, const QWidget *widget) const {
    if (control == CC_ScrollBar) {
        // Pas de flèches : la poignée parcourt toute la longueur.
        const auto *bar = qstyleoption_cast<const QStyleOptionSlider *>(option);
        if (!bar) return QProxyStyle::subControlRect(control, option, sub, widget);
        const QRect r = bar->rect;
        const bool horizontal = bar->orientation == Qt::Horizontal;
        const int length = horizontal ? r.width() : r.height();
        const int range = bar->maximum - bar->minimum;
        int handle = range <= 0 ? length
                   : qMax(pixelMetric(PM_ScrollBarSliderMin, bar, widget), int(qint64(bar->pageStep) * length / (range + bar->pageStep)));
        handle = qMin(handle, length);
        const int start = sliderPositionFromValue(bar->minimum, bar->maximum, bar->sliderPosition, length - handle, bar->upsideDown);
        QRect result;
        switch (sub) {
        case SC_ScrollBarSlider:
            result = horizontal ? QRect(r.x() + start, r.y(), handle, r.height()) : QRect(r.x(), r.y() + start, r.width(), handle);
            break;
        case SC_ScrollBarSubPage:
            result = horizontal ? QRect(r.x(), r.y(), start, r.height()) : QRect(r.x(), r.y(), r.width(), start);
            break;
        case SC_ScrollBarAddPage:
            result = horizontal ? QRect(r.x() + start + handle, r.y(), length - start - handle, r.height())
                                : QRect(r.x(), r.y() + start + handle, r.width(), length - start - handle);
            break;
        case SC_ScrollBarGroove:
            result = r;
            break;
        default:
            return QRect();   // flèches, premier, dernier : absents
        }
        return visualRect(bar->direction, r, result);
    }
    const QRect r = QProxyStyle::subControlRect(control, option, sub, widget);
    // Texte des listes déroulantes et des compteurs : même marge que les champs.
    if ((control == CC_ComboBox && sub == SC_ComboBoxEditField) || (control == CC_SpinBox && sub == SC_SpinBoxEditField))
        return r.adjusted(6, 0, 0, 0);
    return r;
}

QRect SoraStyle::subElementRect(SubElement element, const QStyleOption *option, const QWidget *widget) const {
    if (element == SE_LineEditContents) {
        // Marge intérieure des champs, comme TextField de Sora.Controls.
        const auto *frame = qstyleoption_cast<const QStyleOptionFrame *>(option);
        const QRect r = QProxyStyle::subElementRect(element, option, widget);
        return frame && frame->lineWidth > 0 ? r.adjusted(6, 0, -6, 0) : r;
    }
    return QProxyStyle::subElementRect(element, option, widget);
}

QSize SoraStyle::sizeFromContents(ContentsType type, const QStyleOption *option, const QSize &size, const QWidget *widget) const {
    QSize s = QProxyStyle::sizeFromContents(type, option, size, widget);
    switch (type) {
    case CT_PushButton:
        if (const auto *b = qstyleoption_cast<const QStyleOptionButton *>(option); b && !b->text.isEmpty())
            s.setWidth(qMax(s.width() + 8, 80));
        s.setHeight(qMax(s.height(), 32));
        break;
    case CT_MenuItem:
        if (const auto *mi = qstyleoption_cast<const QStyleOptionMenuItem *>(option)) {
            if (mi->menuItemType == QStyleOptionMenuItem::Separator) s.setHeight(9);
            else s = QSize(s.width() + 24, qMax(s.height(), 30));
        }
        break;
    case CT_MenuBarItem:
        s = QSize(s.width() + 8, qMax(s.height(), 28));
        break;
    case CT_LineEdit:
        s = QSize(s.width() + 12, qMax(s.height(), 30));
        break;
    case CT_SpinBox:
        s.setHeight(qMax(s.height(), 30));
        break;
    case CT_ComboBox:
        s = QSize(s.width() + 8, qMax(s.height(), 32));
        break;
    case CT_ItemViewItem:
        // Listes et arbres un peu aérés ; les tableaux gardent leur densité.
        if (!qobject_cast<const QAbstractItemView *>(widget) || !widget->inherits("QTableView")) s.setHeight(s.height() + 6);
        break;
    case CT_TabBarTab:
        s = QSize(s.width() + 8, qMax(s.height(), 34));
        break;
    default:
        break;
    }
    return s;
}

int SoraStyle::pixelMetric(PixelMetric metric, const QStyleOption *option, const QWidget *widget) const {
    switch (metric) {
    case PM_ScrollBarExtent: return 12;
    case PM_TabCloseIndicatorWidth:
    case PM_TabCloseIndicatorHeight: return 18;
    case PM_ScrollBarSliderMin: return 32;
    case PM_MenuPanelWidth: return 5;
    case PM_MenuHMargin:
    case PM_MenuVMargin: return 0;
    case PM_MenuBarItemSpacing: return 2;
    case PM_IndicatorWidth:
    case PM_IndicatorHeight:
    case PM_ExclusiveIndicatorWidth:
    case PM_ExclusiveIndicatorHeight: return 16;
    case PM_CheckBoxLabelSpacing:
    case PM_RadioButtonLabelSpacing: return 8;
    case PM_SliderLength:
    case PM_SliderControlThickness: return 18;
    case PM_SliderThickness: return 22;
    case PM_ToolTipLabelFrameWidth: return 6;
    case PM_TabBarTabHSpace: return 20;
    case PM_TabBarTabVSpace: return 12;
    case PM_TabBarBaseOverlap:
    case PM_TabBarBaseHeight: return 0;
    case PM_ButtonShiftHorizontal:
    case PM_ButtonShiftVertical: return 0;
    default: break;
    }
    return QProxyStyle::pixelMetric(metric, option, widget);
}

int SoraStyle::styleHint(StyleHint hint, const QStyleOption *option, const QWidget *widget, QStyleHintReturn *returnData) const {
    switch (hint) {
    case SH_DialogButtonLayout: return QDialogButtonBox::GnomeLayout;   // action principale à droite, comme dans Sora
    case SH_ScrollBar_Transient: return 0;
    case SH_EtchDisabledText:
    case SH_DitherDisabledText: return 0;
    case SH_Menu_Scrollable: return 1;
    case SH_ToolTip_Mask: return 0;
    case SH_TabBar_Alignment: return Qt::AlignLeft;
    case SH_Table_GridLineColor: return int(lineColor(option ? option->palette : QApplication::palette()).rgba());
    default: break;
    }
    return QProxyStyle::styleHint(hint, option, widget, returnData);
}
