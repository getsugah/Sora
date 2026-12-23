#include "madosources.h"
#include "mado.h"
#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDateTime>
#include <QRegularExpression>
#include <algorithm>
#include <QUrl>
#undef signals
#include <gio/gdesktopappinfo.h>
#define signals Q_SIGNALS

namespace {
constexpr int mediaShown = 6000;            // annonce d'un morceau
constexpr qint64 transferSilence = 600000;  // progression abandonnée sans nouvelle

struct AppInfo {
    QString name, icon;
};

// Nom et icône (encodée pour image://apps) d'un fichier .desktop installé.
AppInfo appInfo(QString id) {
    if (id.isEmpty()) return {};
    if (!id.endsWith(".desktop")) id += ".desktop";
    auto *info = g_desktop_app_info_new(id.toUtf8().constData());
    if (!info) return {};
    AppInfo out{QString::fromUtf8(g_app_info_get_name(G_APP_INFO(info))), {}};
    auto *icon = g_app_info_get_icon(G_APP_INFO(info));
    QString name;
    if (G_IS_THEMED_ICON(icon)) name = QString::fromUtf8(g_themed_icon_get_names(G_THEMED_ICON(icon))[0]);
    else if (G_IS_FILE_ICON(icon))
        if (auto *path = g_file_get_path(g_file_icon_get_file(G_FILE_ICON(icon)))) {
            name = QString::fromUtf8(path);
            g_free(path);
        }
    out.icon = QString::fromLatin1(QUrl::toPercentEncoding(name));
    g_object_unref(info);
    return out;
}

QVariantMap unwrap(const QVariant &value) {
    if (value.canConvert<QDBusArgument>()) return qdbus_cast<QVariantMap>(value.value<QDBusArgument>());
    return value.toMap();
}
}

MadoSources::MadoSources(Mado &target) : mado(target) {
    auto bus = QDBusConnection::sessionBus();
    bus.connect({}, {}, "com.canonical.Unity.LauncherEntry", "Update", this,
                SLOT(launcherUpdate(QString,QVariantMap,QDBusMessage)));
    bus.connect({}, "/org/mpris/MediaPlayer2", "org.freedesktop.DBus.Properties", "PropertiesChanged", this,
                SLOT(mediaChanged(QString,QVariantMap,QStringList,QDBusMessage)));
    bus.connect("org.freedesktop.DBus", "/org/freedesktop/DBus", "org.freedesktop.DBus", "NameOwnerChanged", this,
                SLOT(nameOwnerChanged(QString,QString,QString)));
    mediaTimeout.setSingleShot(true);
    connect(&mediaTimeout, &QTimer::timeout, this, [this] {
        announced.clear();
        mado.setLocal("media", {}, 0);
    });
    staleTransfers.setInterval(60000);
    connect(&staleTransfers, &QTimer::timeout, this, [this] {
        const auto now = QDateTime::currentMSecsSinceEpoch();
        for (const auto &id : transfers.keys())
            if (now - transfers.value(id).seen > transferSilence) dropProgress(id);
    });
}

void MadoSources::configure(bool showMedia, bool showProgress) {
    media = showMedia;
    progress = showProgress;
    if (!media) {
        mediaTimeout.stop();
        announced.clear();
        mado.setLocal("media", {}, 0);
    }
    if (!progress)
        for (const auto &id : transfers.keys()) dropProgress(id);
}

void MadoSources::launcherUpdate(const QString &uri, const QVariantMap &properties, const QDBusMessage &message) {
    if (!progress) return;
    QString id = uri;
    id.remove(QRegularExpression("^application://"));
    id.remove(QRegularExpression("\\.desktop$"));
    if (id.isEmpty() || id.size() > 255) return;
    const auto visible = properties.value("progress-visible");
    const auto value = properties.value("progress");
    // Une mise à jour partielle (compteur seul) ne touche pas à la progression.
    if (!visible.isValid() && !value.isValid()) return;
    if (visible.isValid() && !visible.toBool()) return dropProgress(id);
    const double fraction = value.toDouble();
    if (!transfers.contains(id) && !visible.toBool()) return;
    const auto app = appInfo(id);
    if (app.name.isEmpty()) return;     // application inconnue : rien d'invérifiable à l'écran
    transfers.insert(id, {message.service(), QDateTime::currentMSecsSinceEpoch()});
    staleTransfers.start();
    QVariantMap fields{{"title", app.name}, {"icon", app.icon},
                       {"progress", value.isValid() ? std::clamp(fraction, 0.0, 1.0) : -1.0}};
    mado.setLocal("progress:" + id, fields, 10);
}

void MadoSources::dropProgress(const QString &id) {
    if (!transfers.remove(id)) return;
    mado.setLocal("progress:" + id, {}, 0);
    if (transfers.isEmpty()) staleTransfers.stop();
}

void MadoSources::mediaChanged(const QString &interface, const QVariantMap &changed, const QStringList &,
                               const QDBusMessage &message) {
    if (!media || interface != "org.mpris.MediaPlayer2.Player") return;
    if (!changed.contains("PlaybackStatus") && !changed.contains("Metadata")) return;
    readPlayer(message.service());
}

void MadoSources::readPlayer(const QString &sender) {
    auto bus = QDBusConnection::sessionBus();
    auto call = [&](const QString &interface) {
        auto m = QDBusMessage::createMethodCall(sender, "/org/mpris/MediaPlayer2", "org.freedesktop.DBus.Properties", "GetAll");
        m.setArguments({interface});
        return bus.asyncCall(m, 1000);
    };
    auto *player = new QDBusPendingCallWatcher(call("org.mpris.MediaPlayer2.Player"), this);
    auto *root = new QDBusPendingCallWatcher(call("org.mpris.MediaPlayer2"), this);
    auto finish = [this, sender, player, root] {
        if (!player->isFinished() || !root->isFinished()) return;
        const QDBusPendingReply<QVariantMap> state(*player), about(*root);
        player->deleteLater();
        root->deleteLater();
        if (!media || state.isError()) return;
        const auto p = state.value();
        const auto meta = unwrap(p.value("Metadata"));
        const QString title = meta.value("xesam:title").toString().simplified();
        const bool playing = p.value("PlaybackStatus").toString() == "Playing";
        if (!playing || title.isEmpty()) {
            tracks.remove(sender);
            if (announced == sender) {
                mediaTimeout.stop();
                announced.clear();
                mado.setLocal("media", {}, 0);
            }
            return;
        }
        QVariant artists = meta.value("xesam:artist");
        if (artists.canConvert<QDBusArgument>()) artists = qdbus_cast<QStringList>(artists.value<QDBusArgument>());
        const QString artist = artists.toStringList().join(", ").simplified();
        const QString key = title + '\n' + artist;
        if (tracks.value(sender) == key) return;    // même morceau : déjà annoncé
        tracks.insert(sender, key);
        auto app = appInfo(about.isError() ? QString() : about.value().value("DesktopEntry").toString());
        if (app.icon.isEmpty()) app.icon = "audio-x-generic";
        mado.setLocal("media", {{"title", title.left(120)}, {"description", artist.left(240)}, {"icon", app.icon},
                                {"caption", app.name.isEmpty() ? tr("Lecture") : app.name.left(40)}, {"bar", false}}, -10);
        announced = sender;
        mediaTimeout.start(mediaShown);
    };
    connect(player, &QDBusPendingCallWatcher::finished, this, finish);
    connect(root, &QDBusPendingCallWatcher::finished, this, finish);
}

void MadoSources::nameOwnerChanged(const QString &name, const QString &oldOwner, const QString &newOwner) {
    if (!newOwner.isEmpty() || oldOwner.isEmpty()) return;
    // Application fermée : sa progression disparaît, son morceau aussi.
    for (const auto &id : transfers.keys())
        if (transfers.value(id).sender == name || transfers.value(id).sender == oldOwner) dropProgress(id);
    tracks.remove(oldOwner);
    if (announced == oldOwner) {
        mediaTimeout.stop();
        announced.clear();
        mado.setLocal("media", {}, 0);
    }
}
