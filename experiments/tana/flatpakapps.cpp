// En-têtes GLib avant Qt (le mot « signals » de Qt gênerait gio).
#include <flatpak.h>
#include "flatpakapps.h"
#include <vector>
#include <QHash>
#include <QFileInfo>
#include <QFile>
#include <QProcess>
#include <QStandardPaths>
#include <QVariantMap>

namespace Flatpak {
namespace {

QString take(GError *&error, const QString &fallback = {}) {
    QString message = error ? QString::fromUtf8(error->message) : fallback;
    g_clear_error(&error);
    return message;
}

FlatpakInstallation *open(QString *error) {
    GError *e = nullptr;
    FlatpakInstallation *inst = flatpak_installation_new_system(nullptr, &e);
    if (!inst && error) *error = "Flatpak inaccessible : " + take(e);
    g_clear_error(&e);
    return inst;
}

QString shortName(const char *ref) {
    const QStringList parts = QString::fromUtf8(ref).split('/');
    return parts.value(1);
}

// Suivi d'une transaction : avancement global sur toutes les opérations, annulation.
struct Run {
    const Progress *progress = nullptr;
    std::atomic_bool *cancel = nullptr;
    GCancellable *cancellable = nullptr;
    int count = 1, index = 0;
    QString verb;
};

void changed(FlatpakTransactionProgress *p, gpointer data) {
    auto *run = static_cast<Run *>(data);
    if (run->cancel && run->cancel->load()) g_cancellable_cancel(run->cancellable);
    if (!run->progress || !*run->progress) return;
    const int part = flatpak_transaction_progress_get_progress(p);
    (*run->progress)((run->index * 100 + std::clamp(part, 0, 100)) / std::max(1, run->count), run->verb);
}

void newOperation(FlatpakTransaction *, FlatpakTransactionOperation *op, FlatpakTransactionProgress *p, gpointer data) {
    auto *run = static_cast<Run *>(data);
    const auto type = flatpak_transaction_operation_get_operation_type(op);
    const QString ref = QString::fromUtf8(flatpak_transaction_operation_get_ref(op));
    const bool app = ref.startsWith("app/");
    run->verb = type == FLATPAK_TRANSACTION_OPERATION_UNINSTALL ? (app ? "Suppression" : "Suppression des bibliothèques")
              : type == FLATPAK_TRANSACTION_OPERATION_UPDATE ? (app ? "Mise à jour de " + shortName(ref.toUtf8()) : "Mise à jour des bibliothèques")
              : app ? QString("Installation") : QString("Installation des bibliothèques");
    flatpak_transaction_progress_set_update_frequency(p, 300);
    g_signal_connect(p, "changed", G_CALLBACK(changed), data);
}

void operationDone(FlatpakTransaction *, FlatpakTransactionOperation *, const char *, int, gpointer data) {
    ++static_cast<Run *>(data)->index;
}

gboolean ready(FlatpakTransaction *t, gpointer data) {
    GList *ops = flatpak_transaction_get_operations(t);
    static_cast<Run *>(data)->count = std::max(1u, g_list_length(ops));
    g_list_free_full(ops, g_object_unref);
    return TRUE;
}

QString runTransaction(FlatpakInstallation *inst, const std::function<bool(FlatpakTransaction *, GError **)> &fill,
                       const Progress &progress, std::atomic_bool *cancel, bool *nothing = nullptr) {
    GError *e = nullptr;
    GCancellable *cancellable = g_cancellable_new();
    FlatpakTransaction *t = flatpak_transaction_new_for_installation(inst, cancellable, &e);
    if (!t) { g_object_unref(cancellable); return take(e, "Transaction Flatpak impossible."); }
    flatpak_transaction_set_no_interaction(t, TRUE);
    if (!fill(t, &e)) { g_object_unref(t); g_object_unref(cancellable); return take(e); }
    if (nothing) *nothing = flatpak_transaction_is_empty(t);
    if (flatpak_transaction_is_empty(t)) { g_object_unref(t); g_object_unref(cancellable); return {}; }
    Run run{&progress, cancel, cancellable};
    g_signal_connect(t, "ready", G_CALLBACK(ready), &run);
    g_signal_connect(t, "new-operation", G_CALLBACK(newOperation), &run);
    g_signal_connect(t, "operation-done", G_CALLBACK(operationDone), &run);
    const bool ok = flatpak_transaction_run(t, cancellable, &e);
    QString error;
    if (!ok) error = (cancel && cancel->load()) ? QString("Annulé.") : take(e, "Opération Flatpak interrompue.");
    g_clear_error(&e);
    g_object_unref(t);
    g_object_unref(cancellable);
    return error;
}

QString french(const QString &error) {
    if (error.isEmpty() || error == "Annulé.") return error;
    if (error.contains("Could not resolve") || error.contains("Couldn't resolve") || error.contains("Network") || error.contains("Timeout"))
        return "Connexion à Flathub impossible. Vérifiez la connexion à Internet.";
    if (error.contains("No space") || error.contains("ENOSPC")) return "Espace disque insuffisant.";
    if (error.contains("not allowed") || error.contains("Not authorized")) return "Opération refusée par le système (autorisation).";
    return error;
}

QString process(const QStringList &args) {
    QProcess p;
    p.start("flatpak", args);
    if (!p.waitForFinished(120000)) return "Flatpak ne répond pas.";
    if (p.exitStatus() != QProcess::NormalExit || p.exitCode() != 0)
        return QString::fromUtf8(p.readAllStandardError()).trimmed().section('\n', -1);
    return {};
}
} // namespace

QList<Installed> installed(QString *error) {
    QList<Installed> out;
    FlatpakInstallation *inst = open(error);
    if (!inst) return out;
    GError *e = nullptr;
    GPtrArray *refs = flatpak_installation_list_installed_refs_by_kind(inst, FLATPAK_REF_KIND_APP, nullptr, &e);
    if (!refs) { if (error) *error = take(e); g_object_unref(inst); return out; }
    for (guint i = 0; i < refs->len; ++i) {
        auto *ref = FLATPAK_INSTALLED_REF(g_ptr_array_index(refs, i));
        Installed item;
        item.id = QString::fromUtf8(flatpak_ref_get_name(FLATPAK_REF(ref)));
        g_autofree char *full = flatpak_ref_format_ref(FLATPAK_REF(ref));
        item.ref = QString::fromUtf8(full);
        item.name = QString::fromUtf8(flatpak_installed_ref_get_appdata_name(ref));
        item.version = QString::fromUtf8(flatpak_installed_ref_get_appdata_version(ref));
        item.origin = QString::fromUtf8(flatpak_installed_ref_get_origin(ref));
        item.size = qint64(flatpak_installed_ref_get_installed_size(ref));
        if (item.id.endsWith(".Debug") || item.id.endsWith(".Locale")) continue;
        out << item;
    }
    g_ptr_array_unref(refs);
    g_object_unref(inst);
    return out;
}

QList<Update> updates(QString *error) {
    QList<Update> out;
    FlatpakInstallation *inst = open(error);
    if (!inst) return out;
    GError *e = nullptr;
    GPtrArray *refs = flatpak_installation_list_installed_refs_for_update(inst, nullptr, &e);
    if (!refs) { if (error) *error = french(take(e)); g_object_unref(inst); return out; }
    QStringList wanted;
    for (guint i = 0; i < refs->len; ++i) {
        auto *ref = FLATPAK_INSTALLED_REF(g_ptr_array_index(refs, i));
        Update u;
        u.id = QString::fromUtf8(flatpak_ref_get_name(FLATPAK_REF(ref)));
        g_autofree char *full = flatpak_ref_format_ref(FLATPAK_REF(ref));
        u.ref = QString::fromUtf8(full);
        u.runtime = flatpak_ref_get_kind(FLATPAK_REF(ref)) == FLATPAK_REF_KIND_RUNTIME;
        u.name = QString::fromUtf8(flatpak_installed_ref_get_appdata_name(ref));
        if (u.name.isEmpty()) u.name = u.id;
        out << u;
    }
    g_ptr_array_unref(refs);
    // Tailles à télécharger : transaction préparée puis abandonnée avant tout téléchargement.
    if (!out.isEmpty()) {
        GCancellable *c = g_cancellable_new();
        FlatpakTransaction *t = flatpak_transaction_new_for_installation(inst, c, nullptr);
        if (t) {
            flatpak_transaction_set_no_interaction(t, TRUE);
            for (const auto &u : out) flatpak_transaction_add_update(t, u.ref.toUtf8().constData(), nullptr, nullptr, nullptr);
            struct Sizes { QHash<QString, qint64> bytes; } sizes;
            g_signal_connect(t, "ready", G_CALLBACK(+[](FlatpakTransaction *tr, gpointer data) -> gboolean {
                GList *ops = flatpak_transaction_get_operations(tr);
                for (GList *l = ops; l; l = l->next) {
                    auto *op = FLATPAK_TRANSACTION_OPERATION(l->data);
                    static_cast<Sizes *>(data)->bytes[QString::fromUtf8(flatpak_transaction_operation_get_ref(op))] =
                        qint64(flatpak_transaction_operation_get_download_size(op));
                }
                g_list_free_full(ops, g_object_unref);
                return FALSE;   // rien n'est téléchargé
            }), &sizes);
            flatpak_transaction_run(t, c, nullptr);
            for (auto &u : out) u.download = sizes.bytes.value(u.ref);
            g_object_unref(t);
        }
        g_object_unref(c);
    }
    g_object_unref(inst);
    return out;
}

QString install(const QString &remote, const QString &ref, const Progress &progress, std::atomic_bool *cancel) {
    QString error;
    FlatpakInstallation *inst = open(&error);
    if (!inst) return error;
    error = runTransaction(inst, [&](FlatpakTransaction *t, GError **e) {
        return flatpak_transaction_add_install(t, remote.toUtf8().constData(), ref.toUtf8().constData(), nullptr, e);
    }, progress, cancel);
    g_object_unref(inst);
    return french(error);
}

QString uninstall(const QString &ref, const Progress &progress, std::atomic_bool *cancel) {
    QString error;
    FlatpakInstallation *inst = open(&error);
    if (!inst) return error;
    error = runTransaction(inst, [&](FlatpakTransaction *t, GError **e) {
        return flatpak_transaction_add_uninstall(t, ref.toUtf8().constData(), e);
    }, progress, cancel);
    if (error.isEmpty()) {
        // Bibliothèques devenues inutiles.
        GPtrArray *unused = flatpak_installation_list_unused_refs(inst, nullptr, nullptr, nullptr);
        if (unused && unused->len) {
            runTransaction(inst, [&](FlatpakTransaction *t, GError **e) {
                for (guint i = 0; i < unused->len; ++i) {
                    g_autofree char *r = flatpak_ref_format_ref(FLATPAK_REF(g_ptr_array_index(unused, i)));
                    if (!flatpak_transaction_add_uninstall(t, r, e)) return false;
                }
                return true;
            }, {}, nullptr);
        }
        if (unused) g_ptr_array_unref(unused);
    }
    g_object_unref(inst);
    return french(error);
}

QString updateAll(const Progress &progress, std::atomic_bool *cancel) {
    QString error;
    FlatpakInstallation *inst = open(&error);
    if (!inst) return error;
    GError *e = nullptr;
    GPtrArray *refs = flatpak_installation_list_installed_refs_for_update(inst, nullptr, &e);
    if (!refs) { error = take(e); g_object_unref(inst); return french(error); }
    error = runTransaction(inst, [&](FlatpakTransaction *t, GError **err) {
        for (guint i = 0; i < refs->len; ++i) {
            g_autofree char *r = flatpak_ref_format_ref(FLATPAK_REF(g_ptr_array_index(refs, i)));
            if (!flatpak_transaction_add_update(t, r, nullptr, nullptr, err)) return false;
        }
        return true;
    }, progress, cancel);
    g_ptr_array_unref(refs);
    g_object_unref(inst);
    return french(error);
}

bool hasRemote(const QString &name, bool *enabled) {
    FlatpakInstallation *inst = open(nullptr);
    if (!inst) return false;
    FlatpakRemote *remote = flatpak_installation_get_remote_by_name(inst, name.toUtf8().constData(), nullptr, nullptr);
    if (enabled) *enabled = remote && !flatpak_remote_get_disabled(remote);
    const bool found = remote;
    if (remote) g_object_unref(remote);
    g_object_unref(inst);
    return found;
}

QString addFlathub() {
    bool enabled = false;
    if (hasRemote("flathub", &enabled))
        return enabled ? QString() : process({"remote-modify", "--system", "--enable", "flathub"});
    const QString error = process({"remote-add", "--system", "--if-not-exists", "flathub", "https://dl.flathub.org/repo/flathub.flatpakrepo"});
    return error.isEmpty() ? QString() : french(error.isEmpty() ? error : "Ajout de Flathub impossible : " + error);
}

QString removeRemote(const QString &name) {
    // Désactivé plutôt que supprimé : les applications déjà installées restent utilisables.
    return process({"remote-modify", "--system", "--disable", name});
}

QString refreshAppstream(const QString &remote) {
    QString error;
    FlatpakInstallation *inst = open(&error);
    if (!inst) return error;
    GError *e = nullptr;
    if (!flatpak_installation_update_appstream_sync(inst, remote.toUtf8().constData(), nullptr, nullptr, nullptr, &e))
        error = french(take(e));
    g_object_unref(inst);
    return error;
}

// ----- Autorisations -----
namespace {
struct Rule { QString key, title, detail, glyph; bool sensitive = false; bool adjustable = true; };

std::optional<Rule> rule(const QString &group, QString item) {
    if (group == "shared" && item == "network") return Rule{"shared:network", "Réseau", "Internet et réseau local", "network"};
    if (group == "sockets") {
        if (item == "pulseaudio") return Rule{"sockets:pulseaudio", "Son et micro", "Lecture du son et enregistrement", "sound"};
        if (item == "cups") return Rule{"sockets:cups", "Imprimantes", "Impression", "doc"};
        if (item == "ssh-auth") return Rule{"sockets:ssh-auth", "Clés SSH", "Connexion à des serveurs", "terminal"};
        return std::nullopt;
    }
    if (group == "devices") {
        if (item == "all") return Rule{"devices:all", "Périphériques", "Caméra, manettes, clés de sécurité…", "usb"};
        return std::nullopt;
    }
    if (group == "features" && item == "bluetooth") return Rule{"features:bluetooth", "Bluetooth", "Appareils sans fil", "network"};
    if (group != "filesystems") return std::nullopt;
    const bool readOnly = item.endsWith(":ro");
    item = item.section(':', 0, 0);
    const QString access = readOnly ? "Lecture seule" : "Lecture et écriture";
    static const QHash<QString, QPair<QString, QString>> known{
        {"host", {"Tous les fichiers de l'ordinateur", "doc"}}, {"host-os", {"Fichiers du système", "drive"}},
        {"host-etc", {"Réglages du système", "drive"}}, {"home", {"Dossier personnel entier", "home"}},
        {"xdg-download", {"Dossier Téléchargements", "download"}}, {"xdg-videos", {"Dossier Vidéos", "video"}},
        {"xdg-pictures", {"Dossier Images", "image"}}, {"xdg-music", {"Dossier Musique", "music"}},
        {"xdg-documents", {"Dossier Documents", "doc"}}, {"xdg-desktop", {"Bureau", "desktop"}},
        {"/media", {"Clés et disques branchés", "usb"}}, {"/run/media", {"Clés et disques branchés", "usb"}}};
    if (item.startsWith("xdg-run/") || item.startsWith("xdg-config/") || item.startsWith("xdg-data/") || item.startsWith("xdg-cache/")
        || item.startsWith("/tmp") || item.startsWith("~/.") || item.contains("/.")) return std::nullopt;
    const auto it = known.constFind(item);
    Rule r{"filesystems:" + item, it != known.cend() ? it->first : item, access, it != known.cend() ? it->second : "folder"};
    r.sensitive = item == "host" || item == "host-os" || item == "home" || item == "host-etc";
    return r;
}

QStringList list(GKeyFile *file, const char *group, const char *key) {
    QStringList out;
    gsize n = 0;
    g_auto(GStrv) values = g_key_file_get_string_list(file, group, key, &n, nullptr);
    for (gsize i = 0; values && i < n; ++i) if (*values[i]) out << QString::fromUtf8(values[i]);
    return out;
}
} // namespace

QVariantList describe(const QByteArray &metadata, const QByteArray &overrides) {
    GKeyFile *base = g_key_file_new();
    GKeyFile *user = g_key_file_new();
    g_key_file_load_from_data(base, metadata.constData(), metadata.size(), G_KEY_FILE_NONE, nullptr);
    if (!overrides.isEmpty()) g_key_file_load_from_data(user, overrides.constData(), overrides.size(), G_KEY_FILE_NONE, nullptr);
    QVariantList out;
    QStringList seen;
    bool anyFiles = false;
    const QStringList sockets = list(base, "Context", "sockets");
    for (const char *group : {"shared", "sockets", "devices", "features", "filesystems"}) {
        QMap<QString, bool> state;   // élément → accordé
        for (const auto &item : list(base, "Context", group)) state[item] = true;
        for (const auto &item : list(user, "Context", group)) {
            if (item.startsWith('!')) {
                const QString name = item.mid(1);
                bool matched = false;
                for (auto it = state.begin(); it != state.end(); ++it)
                    if (it.key().section(':', 0, 0) == name) { it.value() = false; matched = true; }
                if (!matched) state[name] = false;
            } else state[item] = true;
        }
        for (auto it = state.cbegin(); it != state.cend(); ++it) {
            const auto r = rule(group, it.key());
            if (!r || seen.contains(r->key)) continue;
            seen << r->key;
            if (QString(group) == "filesystems") anyFiles = anyFiles || it.value();
            out << QVariantMap{{"key", r->key}, {"title", r->title}, {"detail", r->detail}, {"glyph", r->glyph},
                               {"granted", it.value()}, {"adjustable", r->adjustable}, {"sensitive", r->sensitive && it.value()}};
        }
    }
    // Affichage X11 sans Wayland : l'application est moins isolée (information).
    if (sockets.contains("x11") && !sockets.contains("wayland"))
        out << QVariantMap{{"key", "sockets:x11"}, {"title", "Affichage X11"}, {"detail", "Moins isolée des autres fenêtres"},
                           {"glyph", "screen"}, {"granted", true}, {"adjustable", false}, {"sensitive", true}};
    if (!anyFiles)
        out.prepend(QVariantMap{{"key", "files:none"}, {"title", "Vos fichiers"}, {"detail", "Seulement ceux que vous ouvrez avec elle"},
                                {"glyph", "folder"}, {"granted", true}, {"adjustable", false}, {"sensitive", false}});
    g_key_file_free(base);
    g_key_file_free(user);
    return out;
}

QVariantList permissions(const QString &remote, const QString &ref, bool isInstalled, QString *error) {
    FlatpakInstallation *inst = open(error);
    if (!inst) return {};
    GError *e = nullptr;
    GBytes *bytes = nullptr;
    const QString id = ref.section('/', 1, 1);
    if (isInstalled) {
        const QStringList parts = ref.split('/');
        FlatpakInstalledRef *installedRef = flatpak_installation_get_installed_ref(
            inst, FLATPAK_REF_KIND_APP, parts.value(1).toUtf8().constData(), parts.value(2).toUtf8().constData(),
            parts.value(3).toUtf8().constData(), nullptr, &e);
        if (installedRef) { bytes = flatpak_installed_ref_load_metadata(installedRef, nullptr, &e); g_object_unref(installedRef); }
    } else {
        if (FlatpakRef *parsed = flatpak_ref_parse(ref.toUtf8().constData(), &e)) {
            bytes = flatpak_installation_fetch_remote_metadata_sync(inst, remote.toUtf8().constData(), parsed, nullptr, &e);
            g_object_unref(parsed);
        }
    }
    g_object_unref(inst);
    if (!bytes) { if (error) *error = french(take(e, "Autorisations inconnues.")); return {}; }
    gsize size = 0;
    const char *data = static_cast<const char *>(g_bytes_get_data(bytes, &size));
    const QByteArray metadata(data, qsizetype(size));
    g_bytes_unref(bytes);
    QFile user(QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + "/flatpak/overrides/" + id);
    QByteArray overrides;
    if (user.open(QIODevice::ReadOnly)) overrides = user.readAll();
    return describe(metadata, overrides);
}

// Retirer : exception « !élément » dans ~/.local/share/flatpak/overrides/<app>.
// Rétablir : on efface l'exception, l'application retrouve exactement ce qu'elle demandait
// (un « --filesystem=chemin » écrit à la place donnerait la lecture-écriture à un accès en lecture seule).
QString setPermission(const QString &appId, const QString &key, bool granted) {
    const QString group = key.section(':', 0, 0), item = key.section(':', 1);
    static const QHash<QString, QString> revoke{{"shared", "--unshare="}, {"sockets", "--nosocket="},
                                                {"devices", "--nodevice="}, {"features", "--disallow="},
                                                {"filesystems", "--nofilesystem="}};
    if (!revoke.contains(group) || item.isEmpty()) return "Réglage non modifiable.";
    if (!granted) return process({"override", "--user", revoke.value(group) + item, appId});

    const QString path = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + "/flatpak/overrides/" + appId;
    if (!QFileInfo::exists(path)) return {};
    GKeyFile *file = g_key_file_new();
    GError *error = nullptr;
    QString result;
    if (!g_key_file_load_from_file(file, QFile::encodeName(path).constData(), G_KEY_FILE_KEEP_COMMENTS, &error)) {
        result = QString::fromUtf8(error->message);
        g_error_free(error);
        g_key_file_free(file);
        return result;
    }
    const QByteArray name = group.toUtf8();
    const auto base = [](QString entry) {
        if (entry.startsWith('!')) entry.remove(0, 1);
        for (const char *mode : {":ro", ":rw", ":create"})
            if (entry.endsWith(QLatin1String(mode))) entry.chop(int(strlen(mode)));
        return entry;
    };
    gsize count = 0;
    if (gchar **values = g_key_file_get_string_list(file, "Context", name.constData(), &count, nullptr)) {
        QList<QByteArray> kept;
        for (gsize i = 0; i < count; ++i)
            if (base(QString::fromUtf8(values[i])) != base(item)) kept << QByteArray(values[i]);
        g_strfreev(values);
        if (kept.isEmpty()) g_key_file_remove_key(file, "Context", name.constData(), nullptr);
        else {
            std::vector<const gchar *> list;
            for (const auto &k : kept) list.push_back(k.constData());
            g_key_file_set_string_list(file, "Context", name.constData(), list.data(), list.size());
        }
        if (!g_key_file_save_to_file(file, QFile::encodeName(path).constData(), &error)) {
            result = QString::fromUtf8(error->message);
            g_error_free(error);
        }
    }
    g_key_file_free(file);
    return result;
}
}
