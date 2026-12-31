#include <gio/gdesktopappinfo.h>
#ifdef SORA_PIXBUF
#include <gdk-pixbuf/gdk-pixbuf.h>
#endif
#include <QStandardPaths>
#include "applications.h"
#include <QIcon>
#include <QUrl>
#include <QFileInfo>
#include <QPainter>
#include <QRegularExpression>
#include <algorithm>
#include <cctype>

namespace {
// Rubrique du menu d'après les catégories freedesktop de la fiche.
QString groupOf(const char *categories) {
    const auto list = QString::fromUtf8(categories ? categories : "").split(';', Qt::SkipEmptyParts);
    auto has = [&](std::initializer_list<const char *> names) {
        for (auto n : names) if (list.contains(QLatin1String(n))) return true;
        return false;
    };
    if (has({"Game"})) return "Jeux";
    if (has({"Network", "WebBrowser", "Email", "Chat", "InstantMessaging"})) return "Internet";
    if (has({"AudioVideo", "Audio", "Video", "Graphics", "Photography", "Music"})) return "Multimédia";
    if (has({"Office", "TextEditor", "WordProcessor", "Spreadsheet", "Calculator", "Dictionary"})) return "Bureautique";
    return "Système";
}
QString normalized(QString text) {
    static const QRegularExpression accents("\\p{M}+");
    return text.normalized(QString::NormalizationForm_D).remove(accents).toCaseFolded();
}

class AppIcons : public QQuickImageProvider {
public:
    AppIcons() : QQuickImageProvider(Image) {}
    QImage requestImage(const QString &key, QSize *size, const QSize &requested) override {
        const auto side = qBound(16, requested.width(), 128);
        const auto name = QUrl::fromPercentEncoding(key.toUtf8());
        const auto icon = name.startsWith('/') ? QIcon(name) : QIcon::fromTheme(name);
        auto image = icon.pixmap(side).toImage();
#ifdef SORA_PIXBUF
        // Minimal Qt installations may lack the SVG image plugin.
        if (image.isNull()) {
            auto path = name.startsWith('/') ? name : QStandardPaths::locate(QStandardPaths::GenericDataLocation,
                            "icons/hicolor/scalable/apps/" + name + ".svg");
            if (!path.isEmpty()) {
                auto pixels = gdk_pixbuf_new_from_file_at_scale(QFile::encodeName(path).constData(), side, side, true, nullptr);
                if (pixels) {
                    image = QImage(gdk_pixbuf_get_pixels(pixels), gdk_pixbuf_get_width(pixels),
                                   gdk_pixbuf_get_height(pixels), gdk_pixbuf_get_rowstride(pixels),
                                   gdk_pixbuf_get_has_alpha(pixels) ? QImage::Format_RGBA8888 : QImage::Format_RGB888).copy();
                    g_object_unref(pixels);
                }
            }
        }
#endif
        if (image.isNull()) {
            image = QImage(side, side, QImage::Format_ARGB32_Premultiplied);
            image.fill(Qt::transparent);
            QPainter p(&image);
            p.setRenderHint(QPainter::Antialiasing);
            p.setWindow(0,0,48,48);
            p.setPen(Qt::NoPen);
            p.setBrush(QColor("#547497"));
            p.drawRoundedRect(1,1,46,46,12,12);
            p.setBrush(QColor("#dceefa"));
            p.drawRoundedRect(9,12,30,24,3,3);
            p.setBrush(QColor("#547497"));
            p.drawRect(12,18,24,15);
        }
        if (size) *size = image.size();
        return image;
    }
};
}

QQuickImageProvider *Applications::icons() { return new AppIcons; }

Applications::Applications() {
    pins = settings.value("pinned").toStringList();
    pins.removeDuplicates();
    recents = settings.value("recent").toStringList();
    order = settings.value("dockOrder").toStringList();
    reload();
}

// Outils d'appoint que Sora pilote lui-même ou ouvre depuis Musubi (boutons « avancé ») : installés,
// mais absents de la grille et de la recherche.
static const QSet<QString> supportTools{
    "qt6ct.desktop",                       // thème des applications Qt, réglé par Sora
    "org.xfce.mousepad-settings.desktop",  // aussi dans le menu de Mousepad
    "blueman-manager.desktop", "blueman-adapters.desktop", "nm-connection-editor.desktop"};

void Applications::reload() {
    QVariantList next;
    GList *all = g_app_info_get_all();
    for (auto *it = all; it; it = it->next) {
        auto app = G_APP_INFO(it->data);
        if (!G_IS_DESKTOP_APP_INFO(app) || !g_app_info_should_show(app)) continue;
        auto entry = G_DESKTOP_APP_INFO(app);
        QString id = QString::fromUtf8(g_app_info_get_id(app));
        QString name = QString::fromUtf8(g_app_info_get_name(app));
        if (id.isEmpty() || name.isEmpty() || supportTools.contains(id)) continue;
        QString icon;
        auto *gicon = g_app_info_get_icon(app);
        if (G_IS_THEMED_ICON(gicon)) icon = QString::fromUtf8(g_themed_icon_get_names(G_THEMED_ICON(gicon))[0]);
        else if (G_IS_FILE_ICON(gicon)) {
            auto path = g_file_get_path(g_file_icon_get_file(G_FILE_ICON(gicon)));
            icon = QString::fromUtf8(path);
            g_free(path);
        }
        const QString wm = QString::fromUtf8(g_desktop_app_info_get_startup_wm_class(entry));
        QString words = name + " " + QString::fromUtf8(g_app_info_get_display_name(app)) + " " + id + " " + QString::fromUtf8(g_desktop_app_info_get_generic_name(entry));
        for (auto keys = g_desktop_app_info_get_keywords(entry); keys && *keys; ++keys)
            words += " " + QString::fromUtf8(*keys);
        // Rôle affiché sous le nom : nom générique, sinon début du commentaire.
        QString role = QString::fromUtf8(g_desktop_app_info_get_generic_name(entry));
        // Commentaire seulement s'il est court : sinon il serait coupé sous l'icône.
        if (role.isEmpty()) {
            const auto comment = QString::fromUtf8(g_app_info_get_description(app)).section('.', 0, 0).simplified();
            if (comment.size() <= 26) role = comment;
        }
        if (role.compare(name, Qt::CaseInsensitive) == 0) role.clear();
        next.append(QVariantMap{{"id",id}, {"name",name}, {"wm",wm.toLower()}, {"role",role.simplified()},
                                {"group",groupOf(g_desktop_app_info_get_categories(entry))},
                                {"icon","image://apps/" + QString::fromLatin1(QUrl::toPercentEncoding(icon.isEmpty() ? "application-x-executable" : icon))},
                                {"words",normalized(words)}});
    }
    g_list_free_full(all, g_object_unref);
    std::sort(next.begin(), next.end(), [](const QVariant &a, const QVariant &b) {
        return a.toMap()["name"].toString().localeAwareCompare(b.toMap()["name"].toString()) < 0;
    });
    if (catalog != next) {
        catalog = next;
        emit resultsChanged();
        emit pinsChanged();
        emit recentChanged();
    }
}
QStringList Applications::dockOrder() const {
    static const QStringList fixed{"sora:hako", "sora:kagami", "sora:fude", "sora:musubi"};
    auto known = [&](const QString &t) { return fixed.contains(t) || (pins.contains(t) && !lookup(t).isEmpty()); };
    QStringList out;
    for (const auto &t : order) if (known(t) && !out.contains(t)) out << t;
    // Icônes fixes absentes de l'ordre enregistré : à leur place par défaut.
    for (int i = 0; i < 3; ++i) if (!out.contains(fixed[i])) out.insert(qMin(i, int(out.size())), fixed[i]);
    const bool musubiLast = !out.contains(fixed[3]) || out.last() == fixed[3];
    out.removeAll(fixed[3]);
    // Nouvelles épingles : après les autres, avant Musubi s'il fermait la liste.
    for (const auto &p : pins) if (known(p) && !out.contains(p)) out << p;
    if (musubiLast) out << fixed[3];
    else {
        const int at = order.indexOf(fixed[3]);
        out.insert(qBound(0, at, int(out.size())), fixed[3]);
    }
    return out;
}
void Applications::moveInDock(QString token, int position) {
    auto list = dockOrder();
    const int from = list.indexOf(token);
    if (from < 0) return;
    const int to = qBound(0, position, int(list.size()) - 1);
    if (from == to) return;
    list.move(from, to);
    order = list;
    settings.setValue("dockOrder", order);
    settings.sync();
    emit pinsChanged();
}
QVariantList Applications::recent() const {
    QVariantList rows;
    for (const auto &id : recents) {
        auto item = lookup(id);
        if (!item.isEmpty()) rows.append(item);
    }
    return rows;
}

QVariantMap Applications::lookup(const QString &id) const {
    for (const auto &item : catalog) if (item.toMap()["id"] == id) return item.toMap();
    return {};
}
QVariantMap Applications::entryFor(QString appId) const {
    const auto key = appId.toLower();
    if (key.isEmpty()) return {};
    for (const auto &item : catalog) {
        const auto map = item.toMap();
        const auto id = map["id"].toString().toLower();
        if (id == key + ".desktop" || map["wm"].toString() == key
            || id.section('.', -2, -2) == key   // org.kde.dolphin.desktop -> dolphin
            || id == key.section('.', -1) + ".desktop")  // io.github.x.GameShift -> gameshift.desktop
            return map;
    }
    return {};
}
QString Applications::nameFor(QString appId) const {
    return entryFor(appId).value("name").toString();
}
QVariantList Applications::results() const {
    const auto term = normalized(filter.trimmed());
    if (term.isEmpty()) return catalog;
    QVariantList rows;
    for (const auto &item : catalog)
        if (item.toMap()["words"].toString().contains(term)) rows << item;
    return rows;
}
QVariantList Applications::pinned() const {
    QVariantList rows;
    for (const auto &id : pins) {
        auto item = lookup(id);
        if (!item.isEmpty()) rows.append(item);
    }
    return rows;
}
void Applications::report(QString text) {
    problem = text;
    emit errorChanged();
}
void Applications::search(QString text) {
    if (filter == text) return;
    filter = text;
    report({});
    emit resultsChanged();
}
void Applications::pin(QString id) {
    if (lookup(id).isEmpty()) return;
    report({});
    if (!pins.removeAll(id)) pins << id;
    settings.setValue("pinned", pins);
    settings.sync();
    emit pinsChanged();
    if (settings.status() != QSettings::NoError) report("Impossible d’enregistrer les raccourcis dans ce profil.");
}
void Applications::close() {
    if (!showing) return;
    showing = false;
    emit openedChanged();
}
void Applications::toggle() {
    if (showing) return close();
    reload();
    search({});
    report({});
    showing = true;
    emit openedChanged();
}
void Applications::find(QString text) {
    emit findRequested(text);
}
QVariantList Applications::match(const QString &text, int limit) const {
    const auto term = normalized(text.trimmed());
    if (term.isEmpty()) return {};
    QList<QPair<int, QVariantMap>> ranked;
    for (const auto &item : catalog) {
        const auto map = item.toMap();
        const auto name = normalized(map["name"].toString());
        const auto words = map["words"].toString();
        int score = name.startsWith(term) ? 0 : (" " + name).contains(" " + term) ? 1
                  : (" " + words).contains(" " + term) ? 2 : words.contains(term) ? 3 : -1;
        if (score >= 0) ranked.append({score, map});
    }
    std::stable_sort(ranked.begin(), ranked.end(), [](const auto &a, const auto &b) { return a.first < b.first; });
    QVariantList rows;
    for (const auto &r : ranked) {
        if (rows.size() >= limit) break;
        rows << r.second;
    }
    return rows;
}
void moveToAppScope(const QString &appId, qint64 pid) {
    if (pid <= 0) return;
    QString id = appId;
    if (id.endsWith(".desktop")) id.chop(8);
    // Nom d'unité systemd : tout caractère hors [A-Za-z0-9:_.] (dont « - ») devient \xNN.
    QByteArray escaped;
    for (const char c : id.toUtf8()) {
        if (std::isalnum(static_cast<unsigned char>(c)) || c == ':' || c == '_' || c == '.') escaped += c;
        else escaped += QByteArray("\\x") + QByteArray::number(static_cast<unsigned char>(c), 16).rightJustified(2, '0');
    }
    const QByteArray unit = "app-sora-" + escaped + "-" + QByteArray::number(pid) + ".scope";
    GDBusConnection *bus = g_bus_get_sync(G_BUS_TYPE_SESSION, nullptr, nullptr);
    if (!bus) return;
    GVariantBuilder props;
    g_variant_builder_init(&props, G_VARIANT_TYPE("a(sv)"));
    const guint32 pids[] = {guint32(pid)};
    g_variant_builder_add(&props, "(sv)", "PIDs", g_variant_new_fixed_array(G_VARIANT_TYPE_UINT32, pids, 1, sizeof(guint32)));
    g_variant_builder_add(&props, "(sv)", "CollectMode", g_variant_new_string("inactive-or-failed"));
    g_dbus_connection_call(bus, "org.freedesktop.systemd1", "/org/freedesktop/systemd1", "org.freedesktop.systemd1.Manager",
                           "StartTransientUnit", g_variant_new("(ssa(sv)a(sa(sv)))", unit.constData(), "fail", &props, nullptr),
                           nullptr, G_DBUS_CALL_FLAGS_NONE, -1, nullptr, nullptr, nullptr);
    g_object_unref(bus);
}

namespace {
void launched(GAppLaunchContext *, GAppInfo *info, GVariant *platform, gpointer) {
    gint32 pid = 0;
    if (info && platform && g_variant_lookup(platform, "pid", "i", &pid))
        moveToAppScope(QString::fromUtf8(g_app_info_get_id(info)), pid);
}
// Les applications lancées par le shell ne doivent pas hériter de son rôle Layer Shell.
GAppLaunchContext *launchContext() {
    auto context = g_app_launch_context_new();
    g_signal_connect(context, "launched", G_CALLBACK(launched), nullptr);
    g_app_launch_context_unsetenv(context, "QT_WAYLAND_SHELL_INTEGRATION");
    g_app_launch_context_unsetenv(context, "SORA_SAMPLE_HOME");
    return context;
}
}
QVariantList Applications::actionsFor(QString id) const {
    QVariantList rows;
    if (lookup(id).isEmpty()) return rows;
    auto entry = g_desktop_app_info_new(id.toUtf8().constData());
    if (!entry) return rows;
    for (auto action = g_desktop_app_info_list_actions(entry); action && *action; ++action) {
        gchar *name = g_desktop_app_info_get_action_name(entry, *action);
        if (name && *name) rows.append(QVariantMap{{"id", QString::fromUtf8(*action)}, {"name", QString::fromUtf8(name)}});
        g_free(name);
    }
    g_object_unref(entry);
    return rows;
}
bool Applications::startAction(QString id, QString action) {
    if (lookup(id).isEmpty()) return false;
    auto entry = g_desktop_app_info_new(id.toUtf8().constData());
    if (!entry) return false;
    const auto key = action.toUtf8();
    bool found = false;
    for (auto a = g_desktop_app_info_list_actions(entry); a && *a; ++a) found |= key == *a;
    if (found) {
        auto context = launchContext();
        g_desktop_app_info_launch_action(entry, key.constData(), context);
        g_object_unref(context);
        close();
    }
    g_object_unref(entry);
    return found;
}
bool Applications::reopen(const QString &appId, bool another) {
    const QString id = entryFor(appId).value("id").toString();
    if (id.isEmpty() || lookup(id).isEmpty()) return false;
    auto entry = g_desktop_app_info_new(id.toUtf8().constData());
    if (!entry) return false;
    const QString categories = QString::fromUtf8(g_desktop_app_info_get_categories(entry) ? g_desktop_app_info_get_categories(entry) : "");
    bool ok = g_app_info_should_show(G_APP_INFO(entry)) && !categories.split(';').contains("Game");
    if (ok) {
        auto context = launchContext();
        if (another) {
            bool found = false;
            for (auto a = g_desktop_app_info_list_actions(entry); a && *a; ++a) found |= QByteArray(*a) == "new-window";
            if (found) g_desktop_app_info_launch_action(entry, "new-window", context);
            ok = found;
        } else {
            GError *error = nullptr;
            ok = g_app_info_launch(G_APP_INFO(entry), nullptr, context, &error);
            g_clear_error(&error);
        }
        g_object_unref(context);
    }
    g_object_unref(entry);
    return ok;
}
bool Applications::openUri(const QString &uri) {
    auto context = launchContext();
    GError *error = nullptr;
    const bool ok = g_app_info_launch_default_for_uri(uri.toUtf8().constData(), context, &error);
    g_object_unref(context);
    g_clear_error(&error);
    return ok;
}
bool Applications::start(QString id) {
    if (lookup(id).isEmpty()) return false;
    auto entry = g_desktop_app_info_new(id.toUtf8().constData());
    auto context = launchContext();
    GError *error = nullptr;
    const bool ok = entry && g_app_info_should_show(G_APP_INFO(entry)) &&
                    g_app_info_launch(G_APP_INFO(entry), nullptr, context, &error);
    if (entry) g_object_unref(entry);
    g_object_unref(context);
    if (ok) {
        recents.removeAll(id);
        recents.prepend(id);
        while (recents.size() > 12) recents.removeLast();
        settings.setValue("recent", recents);
        emit recentChanged();
        emit started(id);
        close();
    } else {
        if (!showing) toggle();
        report("Ouverture impossible. Vérifiez que l’application et ses dépendances sont installées.");
    }
    g_clear_error(&error);
    return ok;
}
