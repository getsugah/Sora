// Zone de notification : hôte StatusNotifierItem (Steam, Discord, KeePassXC…) et, si personne
// d'autre ne le fournit, le service org.kde.StatusNotifierWatcher qui recense les icônes.
// Menus des icônes : com.canonical.dbusmenu (GetLayout, Event), affichés par le menu du dock.
#pragma once
#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusContext>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusServiceWatcher>
#include <QDBusVariant>
#include <QDateTime>
#include <QDirIterator>
#include <QIcon>
#include <QImage>
#include <QPainter>
#include <QJsonDocument>
#include <QMap>
#include <QObject>
#include <QQuickImageProvider>
#include <QUrl>
#include <QtEndian>
#include <algorithm>
#include <cmath>
#include <QCoreApplication>
#include <QPointer>

namespace TrayDetail {
inline const QString itemInterface = QStringLiteral("org.kde.StatusNotifierItem");
inline const QString menuInterface = QStringLiteral("com.canonical.dbusmenu");

// a(iiay) : plus grande image, octets ARGB en ordre réseau.
inline QImage pixmap(const QVariant &value) {
    QImage best;
    if (!value.canConvert<QDBusArgument>()) return best;
    const auto arg = value.value<QDBusArgument>();
    if (arg.currentType() != QDBusArgument::ArrayType) return best;
    arg.beginArray();
    while (!arg.atEnd()) {
        int w = 0, h = 0; QByteArray bytes;
        arg.beginStructure(); arg >> w >> h >> bytes; arg.endStructure();
        if (w <= 0 || h <= 0 || bytes.size() < w * h * 4 || w * h <= best.width() * best.height()) continue;
        QImage image(w, h, QImage::Format_ARGB32);
        const auto *src = reinterpret_cast<const quint32 *>(bytes.constData());
        for (int y = 0; y < h; ++y) {
            auto *line = reinterpret_cast<quint32 *>(image.scanLine(y));
            for (int x = 0; x < w; ++x) line[x] = qFromBigEndian(src[y * w + x]);
        }
        best = image;
    }
    arg.endArray();
    return best;
}

// (sa(iiay)ss) : nom d'icône, images, titre, texte.
inline QStringList tooltip(const QVariant &value) {
    if (!value.canConvert<QDBusArgument>()) return {};
    const auto arg = value.value<QDBusArgument>();
    if (arg.currentType() != QDBusArgument::StructureType) return {};
    QString icon, title, text;
    arg.beginStructure();
    arg >> icon;
    arg.beginArray();
    while (!arg.atEnd()) { int w, h; QByteArray b; arg.beginStructure(); arg >> w >> h >> b; arg.endStructure(); }
    arg.endArray();
    arg >> title >> text;
    arg.endStructure();
    return {title, text};
}

// (ia{sv}av) récursif → lignes du menu, sous-menus aplatis avec un en-tête.
inline void layout(const QDBusArgument &arg, QVariantList &rows, int depth) {
    int id = 0; QVariantMap props;
    arg.beginStructure();
    arg >> id >> props;
    const bool visible = props.value("visible", true).toBool();
    const bool separator = props.value("type").toString() == "separator";
    const bool submenu = props.value("children-display").toString() == "submenu";
    QString label = props.value("label").toString();
    label.replace("__", "\x01").remove('_').replace("\x01", "_");
    if (depth > 0 && visible) {
        if (separator) rows << QVariantMap{{"kind", "line"}};
        else if (submenu) rows << QVariantMap{{"kind", "heading"}, {"label", label}};
        else {
            const auto toggle = props.value("toggle-type").toString();
            rows << QVariantMap{{"kind", "tray"}, {"id", id}, {"label", label},
                                {"enabled", props.value("enabled", true).toBool()},
                                {"checkable", !toggle.isEmpty()},
                                {"checked", props.value("toggle-state").toInt() == 1}};
        }
    }
    arg.beginArray();
    while (!arg.atEnd()) {
        QDBusVariant child; arg >> child;
        if (visible || depth == 0) layout(child.variant().value<QDBusArgument>(), rows, depth + 1);
    }
    arg.endArray();
    if (depth > 0 && visible && submenu) rows << QVariantMap{{"kind", "line"}};  // fin du sous-menu
    arg.endStructure();
}
}

class TrayWatcher : public QObject, protected QDBusContext {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.kde.StatusNotifierWatcher")
    Q_PROPERTY(QStringList RegisteredStatusNotifierItems READ registered)
    Q_PROPERTY(bool IsStatusNotifierHostRegistered READ hostRegistered)
    Q_PROPERTY(int ProtocolVersion READ protocol)
public:
    using QObject::QObject;
    QStringList registered() const { return items; }
    bool hostRegistered() const { return true; }
    int protocol() const { return 0; }
    QStringList items;
public slots:
    void RegisterStatusNotifierItem(const QString &name) {
        // Nom de service (KDE) ou chemin d'objet (Ayatana) : dans ce cas le service est l'appelant.
        const QString service = name.startsWith('/') ? message().service() : name;
        const QString path = name.startsWith('/') ? name : QStringLiteral("/StatusNotifierItem");
        const QString key = service + path;
        if (items.contains(key)) return;
        items << key;
        emit StatusNotifierItemRegistered(key);
    }
    void RegisterStatusNotifierHost(const QString &) { emit StatusNotifierHostRegistered(); }
signals:
    void StatusNotifierItemRegistered(const QString &item);
    void StatusNotifierItemUnregistered(const QString &item);
    void StatusNotifierHostRegistered();
    void StatusNotifierHostUnregistered();
};

class Tray : public QObject, protected QDBusContext {
    Q_OBJECT
    // [{key, title, tooltip, icon (image://tray/…), attention}]
    Q_PROPERTY(QVariantList items READ list NOTIFY changed)
    struct Item {
        QString service, path, id, title, status, iconName, attentionName, themePath, menu, tipTitle, tipText;
        QImage pixmap, attentionPixmap;
        bool itemIsMenu = false, ready = false;
        int revision = 0;
    };
public:
    class Icons : public QQuickImageProvider {
    public:
        explicit Icons(Tray *owner) : QQuickImageProvider(Image), tray(owner) {}
        QImage requestImage(const QString &id, QSize *size, const QSize &requested) override {
            const int side = qBound(16, requested.width() > 0 ? requested.width() : 22, 64);
            const QString query = id.section('?', 1);
            const int at = query.indexOf("ink=");
            const QColor ink = at >= 0 ? QColor(QUrl::fromPercentEncoding(query.mid(at + 4).section('&', 0, 0).toUtf8())) : QColor();
            QImage image = tray ? tray->image(QUrl::fromPercentEncoding(id.section('?', 0, 0).toUtf8()), side, ink) : QImage();
            if (image.isNull()) { image = QImage(side, side, QImage::Format_ARGB32); image.fill(Qt::transparent); }
            if (size) *size = image.size();
            return image;
        }
    private:
        QPointer<Tray> tray;
    };

    explicit Tray(QObject *parent = nullptr) : QObject(parent) {
        hidden = qEnvironmentVariable("SORA_TRAY_HIDE", "nm-applet,blueman").split(',', Qt::SkipEmptyParts);
        auto bus = QDBusConnection::sessionBus();
        watch.setConnection(bus);
        watch.setWatchMode(QDBusServiceWatcher::WatchForUnregistration);
        connect(&watch, &QDBusServiceWatcher::serviceUnregistered, this, [this](const QString &service) {
            for (const auto &key : items.keys()) if (items[key].service == service) remove(key);
        });
        // Recensement : le nôtre si le nom est libre, sinon celui déjà présent.
        if (bus.registerObject("/StatusNotifierWatcher", &watcher, QDBusConnection::ExportAllSlots |
                               QDBusConnection::ExportAllSignals | QDBusConnection::ExportAllProperties) &&
            bus.registerService("org.kde.StatusNotifierWatcher")) {
            own = true;
            connect(&watcher, &TrayWatcher::StatusNotifierItemRegistered, this, &Tray::add);
        } else {
            bus.connect("org.kde.StatusNotifierWatcher", "/StatusNotifierWatcher", "org.kde.StatusNotifierWatcher",
                        "StatusNotifierItemRegistered", this, SLOT(add(QString)));
            bus.connect("org.kde.StatusNotifierWatcher", "/StatusNotifierWatcher", "org.kde.StatusNotifierWatcher",
                        "StatusNotifierItemUnregistered", this, SLOT(remove(QString)));
            QDBusMessage get = QDBusMessage::createMethodCall("org.kde.StatusNotifierWatcher", "/StatusNotifierWatcher",
                                                              "org.freedesktop.DBus.Properties", "Get");
            get << QStringLiteral("org.kde.StatusNotifierWatcher") << QStringLiteral("RegisteredStatusNotifierItems");
            const auto reply = bus.call(get);
            if (!reply.arguments().isEmpty())
                for (const auto &key : reply.arguments().first().value<QDBusVariant>().variant().toStringList()) add(key);
        }
        bus.registerService(QStringLiteral("org.kde.StatusNotifierHost-%1").arg(QCoreApplication::applicationPid()));
    }
    bool ownsWatcher() const { return own; }
    QQuickImageProvider *icons() { return new Icons(this); }

    QVariantList list() const {
        QVariantList out;
        for (auto it = items.cbegin(); it != items.cend(); ++it) {
            const auto &i = it.value();
            if (!i.ready || i.status == "Passive" || hidden.contains(i.id, Qt::CaseInsensitive)) continue;
            const QString name = !i.tipTitle.isEmpty() ? i.tipTitle : !i.title.isEmpty() ? i.title : i.id;
            out << QVariantMap{{"key", it.key()}, {"title", name}, {"tooltip", i.tipText},
                               {"attention", i.status == "NeedsAttention"},
                               {"icon", "image://tray/" + QString::fromUtf8(QUrl::toPercentEncoding(it.key())) +
                                        "?" + QString::number(i.revision)}};
        }
        return out;
    }
    // Icône d'un élément. Avec ink valide, icône d'une seule couleur (celle du texte du thème) :
    // version « -symbolic » du thème si elle existe, sinon l'image d'origine teintée.
    QImage image(const QString &key, int side, const QColor &ink = QColor()) const {
        const auto it = items.constFind(key);
        if (it == items.cend()) return {};
        const bool attention = it->status == "NeedsAttention";
        const QString name = attention && !it->attentionName.isEmpty() ? it->attentionName : it->iconName;
        if (ink.isValid() && !name.isEmpty() && !name.startsWith('/')) {
            const QString symbolic = name.endsWith("-symbolic") ? name : name + "-symbolic";
            if (QIcon::hasThemeIcon(symbolic)) {
                const QImage img = QIcon::fromTheme(symbolic).pixmap(side).toImage();
                if (!img.isNull()) return tint(img, ink, false);
            }
        }
        const QImage img = original(*it, attention, name, side);
        return ink.isValid() && !img.isNull() ? tint(img, ink, true) : img;
    }
    QImage original(const Item &i, bool attention, const QString &name, int side) const {
        const QImage pix = attention && !i.attentionPixmap.isNull() ? i.attentionPixmap : i.pixmap;
        if (!name.isEmpty()) {
            if (name.startsWith('/')) { QImage file(name); if (!file.isNull()) return file.scaled(side, side, Qt::KeepAspectRatio, Qt::SmoothTransformation); }
            if (!i.themePath.isEmpty()) {
                QDirIterator files(i.themePath, {name + ".png", name + ".svg", name + ".xpm"}, QDir::Files, QDirIterator::Subdirectories);
                QString found;
                while (files.hasNext()) { const auto f = files.next(); if (found.isEmpty() || f.contains("scalable") || f.contains(QString::number(side))) found = f; }
                if (!found.isEmpty()) { const auto img = QIcon(found).pixmap(side).toImage(); if (!img.isNull()) return img; }
            }
            const QIcon icon = QIcon::fromTheme(name);
            if (!icon.isNull()) return icon.pixmap(side).toImage();
        }
        if (!pix.isNull()) return pix.scaled(side, side, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        return {};
    }
    // Teinte unie. Icône au trait (peu de surface couverte) : sa forme telle quelle. Icône pleine
    // (logo sur une pastille colorée) : le fond, pris sur le pourtour, devient transparent et le
    // dessin qui s'en distingue prend la couleur ; sinon on n'obtiendrait qu'un carré blanc.
    static QImage tint(const QImage &source, const QColor &ink, bool guess) {
        const QImage src = source.convertToFormat(QImage::Format_ARGB32);
        const int w = src.width(), h = src.height();
        int covered = 0;
        QList<QRgb> edge;
        for (int y = 0; y < h; ++y) {
            const auto *line = reinterpret_cast<const QRgb *>(src.constScanLine(y));
            for (int x = 0; x < w; ++x) {
                if (qAlpha(line[x]) < 200) continue;
                ++covered;
                if (qMin(qMin(x, y), qMin(w - 1 - x, h - 1 - y)) < w * 0.22) edge << line[x];
            }
        }
        const bool filled = guess && w * h > 0 && covered > w * h * 0.45 && !edge.isEmpty();
        QRgb ground = 0;
        if (filled) {
            std::sort(edge.begin(), edge.end(), [](QRgb a, QRgb b) { return qGray(a) < qGray(b); });
            ground = edge.at(edge.size() / 2);
        }
        QImage out(w, h, QImage::Format_ARGB32_Premultiplied);
        qreal kept = 0;
        for (int y = 0; y < h; ++y) {
            const auto *in = reinterpret_cast<const QRgb *>(src.constScanLine(y));
            auto *o = reinterpret_cast<QRgb *>(out.scanLine(y));
            for (int x = 0; x < w; ++x) {
                qreal a = qAlpha(in[x]) / 255.0;
                if (filled) {
                    const int dr = qRed(in[x]) - qRed(ground), dg = qGreen(in[x]) - qGreen(ground), db = qBlue(in[x]) - qBlue(ground);
                    a *= qBound(0.0, (std::sqrt(qreal(dr * dr + dg * dg + db * db)) - 30) / 60, 1.0);
                }
                kept += a;
                a *= ink.alphaF();
                o[x] = qRgba(qRound(ink.red() * a), qRound(ink.green() * a), qRound(ink.blue() * a), qRound(a * 255));
            }
        }
        // Pastille sans dessin distinct (aplat) : il ne resterait presque rien, on garde sa forme.
        if (filled && kept < covered * 0.08) return tint(source, ink, false);
        if (!filled) return out;
        // Le dessin isolé n'occupe souvent qu'une partie de la pastille : recadré et agrandi.
        QRect box;
        for (int y = 0; y < h; ++y) {
            const auto *line = reinterpret_cast<const QRgb *>(out.constScanLine(y));
            for (int x = 0; x < w; ++x) if (qAlpha(line[x]) > 24) box |= QRect(x, y, 1, 1);
        }
        if (box.isEmpty()) return out;
        QImage fitted(w, h, QImage::Format_ARGB32_Premultiplied);
        fitted.fill(Qt::transparent);
        const QImage part = out.copy(box).scaled(qRound(w * 0.86), qRound(h * 0.86), Qt::KeepAspectRatio, Qt::SmoothTransformation);
        QPainter(&fitted).drawImage((w - part.width()) / 2, (h - part.height()) / 2, part);
        return fitted;
    }

    Q_INVOKABLE void activate(const QString &key, int x, int y) {
        const auto it = items.constFind(key);
        if (it == items.cend()) return;
        if (it->itemIsMenu && !it->menu.isEmpty()) { emit menuWanted(key); return; }
        auto msg = QDBusMessage::createMethodCall(it->service, it->path, TrayDetail::itemInterface, "Activate");
        msg << x << y;
        auto *call = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(msg), this);
        const bool hasMenu = !it->menu.isEmpty();
        connect(call, &QDBusPendingCallWatcher::finished, this, [this, call, key, hasMenu] {
            call->deleteLater();
            if (call->isError() && hasMenu) emit menuWanted(key);  // Activate absent : menu à la place
        });
    }
    Q_INVOKABLE void secondary(const QString &key, int x, int y) { send(key, "SecondaryActivate", {x, y}); }
    Q_INVOKABLE void scroll(const QString &key, int delta) { send(key, "Scroll", {delta, QStringLiteral("vertical")}); }
    Q_INVOKABLE bool hasMenu(const QString &key) const { return items.contains(key) && !items[key].menu.isEmpty(); }
    // Lignes du menu (pour DockMenu) : [{kind: tray|line|heading, id, label, enabled, checkable, checked}]
    Q_INVOKABLE QVariantList menu(const QString &key) {
        const auto it = items.constFind(key);
        if (it == items.cend() || it->menu.isEmpty()) return {};
        auto bus = QDBusConnection::sessionBus();
        auto about = QDBusMessage::createMethodCall(it->service, it->menu, TrayDetail::menuInterface, "AboutToShow");
        about << 0;
        bus.call(about, QDBus::Block, 500);
        auto get = QDBusMessage::createMethodCall(it->service, it->menu, TrayDetail::menuInterface, "GetLayout");
        get << 0 << -1 << QStringList();
        const auto reply = bus.call(get, QDBus::Block, 1500);
        if (reply.type() != QDBusMessage::ReplyMessage || reply.arguments().size() < 2) return {};
        QVariantList rows;
        TrayDetail::layout(reply.arguments().at(1).value<QDBusArgument>(), rows, 0);
        for (int i = rows.size() - 1; i > 0; --i)
            if (rows[i].toMap().value("kind") == "line" && rows[i - 1].toMap().value("kind") == "line") rows.removeAt(i);
        while (!rows.isEmpty() && rows.last().toMap().value("kind") == "line") rows.removeLast();
        while (!rows.isEmpty() && rows.first().toMap().value("kind") == "line") rows.removeFirst();
        return rows;
    }
    Q_INVOKABLE void event(const QString &key, int id) {
        const auto it = items.constFind(key);
        if (it == items.cend() || it->menu.isEmpty()) return;
        auto msg = QDBusMessage::createMethodCall(it->service, it->menu, TrayDetail::menuInterface, "Event");
        msg << id << QStringLiteral("clicked") << QVariant::fromValue(QDBusVariant(0))
            << uint(QDateTime::currentSecsSinceEpoch());
        QDBusConnection::sessionBus().asyncCall(msg);
    }
    Q_INVOKABLE QString title(const QString &key) const {
        for (const auto &v : list()) if (v.toMap().value("key") == key) return v.toMap().value("title").toString();
        return {};
    }
public slots:
    // Essais : icônes affichées, en JSON.
    QString describe() const { return QString::fromUtf8(QJsonDocument::fromVariant(list()).toJson(QJsonDocument::Compact)); }
    QString describeMenu(const QString &key) { return QString::fromUtf8(QJsonDocument::fromVariant(menu(key)).toJson(QJsonDocument::Compact)); }
    void add(const QString &key) {
        const int slash = key.indexOf('/');
        if (slash <= 0 || items.contains(key)) return;
        Item item;
        item.service = key.left(slash);
        item.path = key.mid(slash);
        items.insert(key, item);
        watch.addWatchedService(item.service);
        auto bus = QDBusConnection::sessionBus();
        for (const char *signal : {"NewIcon", "NewAttentionIcon", "NewOverlayIcon", "NewTitle", "NewToolTip", "NewMenu"})
            bus.connect(item.service, item.path, TrayDetail::itemInterface, signal, this, SLOT(refreshSender()));
        bus.connect(item.service, item.path, TrayDetail::itemInterface, "NewStatus", this, SLOT(refreshSenderStatus(QString)));
        refresh(key);
    }
    void remove(const QString &key) {
        if (!items.remove(key)) return;
        if (own && watcher.items.removeAll(key)) emit watcher.StatusNotifierItemUnregistered(key);
        emit changed();
    }
signals:
    void changed();
    void menuWanted(const QString &key);
private slots:
    // Les signaux d'un élément ne portent pas sa clé : relire les éléments au même chemin.
    void refreshSender() {
        const QString path = calledFromDBus() ? message().path() : QString();
        for (const auto &key : items.keys()) if (path.isEmpty() || items[key].path == path) refresh(key);
    }
    void refreshSenderStatus(const QString &) { refreshSender(); }
private:
    void refresh(const QString &key) {
        const auto it = items.constFind(key);
        if (it == items.cend()) return;
        auto msg = QDBusMessage::createMethodCall(it->service, it->path, "org.freedesktop.DBus.Properties", "GetAll");
        msg << TrayDetail::itemInterface;
        auto *call = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(msg), this);
        connect(call, &QDBusPendingCallWatcher::finished, this, [this, call, key] {
            call->deleteLater();
            QDBusPendingReply<QVariantMap> reply = *call;
            auto it = items.find(key);
            if (it == items.end()) return;
            if (reply.isError()) { if (!it->ready) remove(key); return; }
            const auto p = reply.value();
            it->id = p.value("Id").toString();
            it->title = p.value("Title").toString();
            it->status = p.value("Status").toString();
            it->iconName = p.value("IconName").toString();
            it->attentionName = p.value("AttentionIconName").toString();
            it->themePath = p.value("IconThemePath").toString();
            it->pixmap = TrayDetail::pixmap(p.value("IconPixmap"));
            it->attentionPixmap = TrayDetail::pixmap(p.value("AttentionIconPixmap"));
            it->menu = p.value("Menu").value<QDBusObjectPath>().path();
            if (it->menu == "/") it->menu.clear();
            it->itemIsMenu = p.value("ItemIsMenu").toBool();
            const auto tip = TrayDetail::tooltip(p.value("ToolTip"));
            it->tipTitle = tip.value(0); it->tipText = tip.value(1);
            it->ready = true;
            ++it->revision;
            emit changed();
        });
    }
    void send(const QString &key, const char *method, const QVariantList &args) {
        const auto it = items.constFind(key);
        if (it == items.cend()) return;
        auto msg = QDBusMessage::createMethodCall(it->service, it->path, TrayDetail::itemInterface, method);
        msg.setArguments(args);
        QDBusConnection::sessionBus().asyncCall(msg);
    }
    TrayWatcher watcher;
    QDBusServiceWatcher watch;
    QMap<QString, Item> items;
    QStringList hidden;
    bool own = false;
};
