#include <gio/gdesktopappinfo.h>
#include "xdgsettings.h"
#include <QDir>
#include <QSaveFile>
#include <QSet>
#include <algorithm>

namespace {
struct Category { QString label; QStringList types; };
const QList<Category> categories{
    {"Navigateur web", {"x-scheme-handler/https", "x-scheme-handler/http", "text/html"}},
    {"Courriel", {"x-scheme-handler/mailto"}}, {"Fichiers", {"inode/directory"}},
    {"Texte", {"text/plain"}}, {"Images", {"image/png", "image/jpeg", "image/webp", "image/gif"}},
    {"Musique", {"audio/mpeg", "audio/flac", "audio/ogg", "audio/x-wav"}},
    {"Vidéo", {"video/mp4", "video/x-matroska", "video/webm"}},
    {"Documents PDF", {"application/pdf"}}, {"Terminal", {}}
};
QString config() { return QString::fromUtf8(g_get_user_config_dir()); }
QString terminalList() { return config() + "/xdg-terminals.list"; }
QString userDir() { return config() + "/autostart"; }
QStringList systemDirs() {
    QStringList paths;
    for (auto p = g_get_system_config_dirs(); *p; ++p) paths << QString::fromUtf8(*p) + "/autostart";
    return paths;
}
bool valid(const QString &id) {
    return id.endsWith(".desktop") && !id.contains('/') && !id.contains(QChar::Null)
        && !id.contains('\n') && !id.contains('\r');
}
QString source(const QString &id, bool systemOnly = false) {
    if (!valid(id)) return {};
    auto dirs = systemDirs();
    if (!systemOnly) dirs.prepend(userDir());
    for (const auto &dir : dirs) {
        const auto file = dir + "/" + id;
        if (QFileInfo::exists(file)) return file;
    }
    return {};
}
QString writeFile(const QString &path, const QByteArray &bytes) {
    if (QFileInfo(path).isSymLink() || !QDir().mkpath(QFileInfo(path).absolutePath()))
        return "Impossible de modifier ce fichier de configuration.";
    QSaveFile out(path);
    if (!out.open(QIODevice::WriteOnly) || out.write(bytes) != bytes.size() || !out.commit()) return out.errorString();
    return {};
}
QString currentTerminal() {
    QFile f(terminalList());
    if (f.open(QIODevice::ReadOnly)) while (!f.atEnd()) {
        const auto line = f.readLine().trimmed();
        if (!line.isEmpty() && !line.startsWith('#')) return QString::fromUtf8(line);
    }
    return "org.sora.Kotoba.desktop";
}
QString setTerminal(const QString &id) {
    QFile f(terminalList());
    if (f.exists() && !f.open(QIODevice::ReadOnly)) return f.errorString();
    QByteArray data = id.toUtf8() + '\n';
    while (f.isOpen() && !f.atEnd()) {
        const auto line = f.readLine();
        if (line.trimmed() != id.toUtf8()) data += line;
    }
    return writeFile(terminalList(), data);
}
using Apps = QMap<QString, QString>;
void includeApp(Apps &apps, GAppInfo *app) {
    const auto id = QString::fromUtf8(g_app_info_get_id(app));
    if (valid(id)) apps.insert(id, QString::fromUtf8(g_app_info_get_display_name(app)));
}
void sortRows(QVariantList &rows) {
    std::sort(rows.begin(), rows.end(), [](const QVariant &a, const QVariant &b) {
        return QString::localeAwareCompare(a.toMap()["name"].toString(), b.toMap()["name"].toString()) < 0;
    });
}
QVariantList rowsFor(const Apps &apps) {
    QVariantList rows;
    for (auto it = apps.begin(); it != apps.end(); ++it)
        rows << QVariantMap{{"id", it.key()}, {"name", it.value()}};
    sortRows(rows);
    return rows;
}
bool load(GKeyFile *key, const QString &path) {
    return !path.isEmpty() && g_key_file_load_from_file(key, QFile::encodeName(path),
        GKeyFileFlags(G_KEY_FILE_KEEP_COMMENTS | G_KEY_FILE_KEEP_TRANSLATIONS), nullptr);
}
constexpr auto group = "Desktop Entry";
QString field(GKeyFile *key, const char *name) {
    g_autofree char *value = g_key_file_get_locale_string(key, group, name, nullptr, nullptr);
    return QString::fromUtf8(value);
}
bool visible(GKeyFile *key) {
    const auto only = field(key, "OnlyShowIn").split(';', Qt::SkipEmptyParts);
    const auto except = field(key, "NotShowIn").split(';', Qt::SkipEmptyParts);
    return !g_key_file_get_boolean(key, group, "NoDisplay", nullptr)
        && (only.isEmpty() || only.contains("Sora", Qt::CaseInsensitive))
        && !except.contains("Sora", Qt::CaseInsensitive);
}
QString saveEntry(GKeyFile *key, const QString &id) {
    gsize length = 0;
    g_autofree char *text = g_key_file_to_data(key, &length, nullptr);
    if (!text || !length) return "Fiche d’application invalide.";
    return writeFile(userDir() + "/" + id, QByteArray(text, length));
}
}

QVariantList XdgSettings::defaults() const {
    QList<Apps> options(categories.size());
    // Les fiches de Sora ne disposent pas toujours d’un cache mimeinfo.cache.
    auto *all = g_app_info_get_all();
    for (auto *item = all; item; item = item->next) {
        auto *app = G_APP_INFO(item->data);
        if (!G_IS_DESKTOP_APP_INFO(app) || !g_app_info_should_show(app)) continue;
        const auto cats = QString::fromUtf8(g_desktop_app_info_get_categories(G_DESKTOP_APP_INFO(app))).split(';');
        if (cats.contains("TerminalEmulator")) includeApp(options.last(), app);
        const auto types = g_app_info_get_supported_types(app);
        for (auto t = types; t && *t; ++t)
            for (int i = 0; i < categories.size()-1; ++i)
                if (categories[i].types.first() == QLatin1String(*t)) includeApp(options[i], app);
    }
    g_list_free_full(all, g_object_unref);
    QVariantList result;
    for (int i = 0; i < categories.size(); ++i) {
        const auto &cat = categories[i];
        QString current;
        if (cat.types.isEmpty()) current = currentTerminal();
        else {
            const auto mime = cat.types.first().toUtf8();
            auto *apps = g_app_info_get_all_for_type(mime);
            for (auto *item = apps; item; item = item->next) includeApp(options[i], G_APP_INFO(item->data));
            g_list_free_full(apps, g_object_unref);
            g_autoptr(GAppInfo) app = g_app_info_get_default_for_type(mime, false);
            if (app) {
                includeApp(options[i], app);
                current = QString::fromUtf8(g_app_info_get_id(app));
            }
        }
        result << QVariantMap{{"label", cat.label}, {"current", current}, {"options", rowsFor(options[i])}};
    }
    return result;
}

QString XdgSettings::setDefault(int category, const QString &id) const {
    if (category < 0 || category >= categories.size() || !valid(id)) return "Choix invalide.";
    const auto options = defaults().at(category).toMap()["options"].toList();
    if (std::none_of(options.begin(), options.end(), [&](const QVariant &v) { return v.toMap()["id"] == id; }))
        return "Application indisponible.";
    const auto &types = categories[category].types;
    if (types.isEmpty()) return setTerminal(id);
    g_autoptr(GDesktopAppInfo) app = g_desktop_app_info_new(id.toUtf8());
    if (!app) return "Application introuvable.";
    for (const auto &type : types) {
        g_autoptr(GError) error = nullptr;
        if (!g_app_info_set_as_default_for_type(G_APP_INFO(app), type.toUtf8(), &error))
            return "Association impossible pour " + type + " · " + QString::fromUtf8(error->message);
    }
    return {};
}

QVariantList XdgSettings::startup() const {
    QVariantList result;
    QSet<QString> seen;
    const auto dirs = QStringList{userDir()} + systemDirs();
    for (const auto &dir : dirs) {
        for (const auto &id : QDir(dir).entryList({"*.desktop"}, QDir::Files)) {
            if (seen.contains(id)) continue;
            seen.insert(id);
            g_autoptr(GKeyFile) key = g_key_file_new();
            if (!load(key, dir + "/" + id) || !visible(key)) continue;
            auto name = field(key, "Name");
            const bool enabled = !g_key_file_get_boolean(key, group, "Hidden", nullptr)
                && field(key, "X-GNOME-Autostart-enabled") != "false";
            result << QVariantMap{{"id", id}, {"name", name.isEmpty() ? id.chopped(8) : name},
                {"comment", field(key, "Comment")}, {"active", enabled}, {"personal", source(id, true).isEmpty()}};
        }
    }
    sortRows(result);
    return result;
}

QVariantList XdgSettings::candidates() const {
    Apps apps;
    auto *all = g_app_info_get_all();
    for (auto *item = all; item; item = item->next) {
        auto *app = G_APP_INFO(item->data);
        if (G_IS_DESKTOP_APP_INFO(app) && g_app_info_should_show(app)
            && source(QString::fromUtf8(g_app_info_get_id(app))).isEmpty()) includeApp(apps, app);
    }
    g_list_free_full(all, g_object_unref);
    return rowsFor(apps);
}

QString XdgSettings::add(const QString &id) const {
    if (!valid(id) || !source(id).isEmpty()) return "Application déjà présente ou invalide.";
    g_autoptr(GDesktopAppInfo) app = g_desktop_app_info_new(id.toUtf8());
    g_autoptr(GKeyFile) key = g_key_file_new();
    if (!app || !g_app_info_should_show(G_APP_INFO(app))
        || !load(key, QString::fromUtf8(g_desktop_app_info_get_filename(app))) || !visible(key))
        return "Application indisponible.";
    g_key_file_remove_key(key, group, "Hidden", nullptr);
    g_key_file_remove_key(key, group, "X-GNOME-Autostart-enabled", nullptr);
    return saveEntry(key, id);
}

QString XdgSettings::enable(const QString &id, bool enabled) const {
    g_autoptr(GKeyFile) key = g_key_file_new();
    if (!load(key, source(id)) || !visible(key)) return "Entrée indisponible.";
    g_key_file_set_boolean(key, group, "Hidden", !enabled);
    if (enabled) g_key_file_remove_key(key, group, "X-GNOME-Autostart-enabled", nullptr);
    return saveEntry(key, id);
}

QString XdgSettings::remove(const QString &id) const {
    if (!valid(id) || !source(id, true).isEmpty()) return "Seule une entrée personnelle peut être retirée.";
    QFile file(userDir() + "/" + id);
    return file.remove() ? QString() : file.errorString();
}
